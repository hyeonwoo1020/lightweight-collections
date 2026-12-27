/**
 * @file
 * @brief Checks the intrusive list against an array of node pointers.
 *
 * The test applies each operation to both the list and the array. The array
 * tracks order by index, so a broken link cannot change the expected order.
 * An assertion failure aborts the test and CTest reports the failing check.
 */
#include <lwc/linkedlist.h>

/* Keep assertions active even when the build defines NDEBUG. */
#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

/**
 * @brief Checks the list size, endpoints and both links of every active node.
 * @param list List under test.
 * @param expected Array whose first count entries give the expected list order.
 * @param count Number of nodes in the reference array's active range.
 *
 * @note When count is zero, both endpoints must be NULL. The conditional
 *       expressions skip both array accesses, so the first check is safe
 *       before the array has been populated.
 */
static void check_list(struct lwc_linkedlist* list, struct lwc_linkedlist_node** expected, size_t count) {
	size_t i;

	assert(lwc_linkedlist_get_count(list) == count);
	assert(lwc_linkedlist_get_first(list) == (count == 0 ? NULL : expected[0]));
	assert(lwc_linkedlist_get_last(list) == (count == 0 ? NULL : expected[count - 1]));

	/*
	 * Check each node by address. Even if a faulty update creates a cycle,
	 * the loop runs at most count times. The head has no predecessor and
	 * the tail has no successor, so a single node must have two NULL links.
	 */
	for(i = 0; i < count; i++) {
		assert(expected[i]->prev == (i == 0 ? NULL : expected[i - 1]));
		assert(expected[i]->next == (i + 1 == count ? NULL : expected[i + 1]));
	}
}

int main(void) {
	/*
	 * The enum keeps CAPACITY local to main and makes it an integer constant
	 * expression in C99. A local const int would make both arrays variable
	 * length, and C99 forbids the {0} initializer on a variable-length array.
	 */
	enum { CAPACITY = 16 };
	enum { ADD_FIRST, ADD_LAST, INSERT_BEFORE, INSERT_AFTER };
	enum { REMOVE_FIRST, REMOVE_LAST, REMOVE };
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node nodes[CAPACITY] = {0};
	struct lwc_linkedlist_node* expected[CAPACITY];
	struct lwc_linkedlist_node* node;
	size_t count = 0;
	size_t i;
	size_t index;
	int step;
	int op;

	lwc_linkedlist_init(&list);
	check_list(&list, expected, count);

	/*
	 * Each node stays at a fixed address for the entire test. Only the
	 * pointers in expected move. Entries [0, count) are in list order and
	 * entries [count, CAPACITY) are available for insertion. Initially all
	 * nodes are free. This partition prevents inserting a linked node twice.
	 */
	for(i = 0; i < CAPACITY; i++) {
		expected[i] = &nodes[i];
	}

	/* A fixed seed reproduces the same sequence with the same C library. */
	srand(42);
	for(step = 0; step < 10000; step++) {
		if(count < CAPACITY && (count == 0 || rand() % 2 == 0)) {
			/* Only the two endpoint operations work without an existing node. */
			op = rand() % (count == 0 ? 2 : 4);
			node = expected[count];
			if(op == ADD_FIRST) {
				index = 0;
				lwc_linkedlist_add_first(&list, node);
			} else if(op == ADD_LAST) {
				index = count;
				lwc_linkedlist_add_last(&list, node);
			} else if(op == INSERT_BEFORE) {
				index = (size_t)rand() % count;
				lwc_linkedlist_insert_before(&list, expected[index], node);
			} else {
				index = 1 + (size_t)rand() % count;
				lwc_linkedlist_insert_after(&list, expected[index - 1], node);
			}

			for(i = count; i > index; i--) {
				expected[i] = expected[i - 1];
			}

			expected[index] = node;
			count++;
		} else {
			op = rand() % 3;
			if(op == REMOVE_FIRST) {
				index = 0;
				node = lwc_linkedlist_remove_first(&list);
			} else if(op == REMOVE_LAST) {
				index = count - 1;
				node = lwc_linkedlist_remove_last(&list);
			} else {
				/* Any active node is valid here, including either endpoint. */
				index = (size_t)rand() % count;
				node = expected[index];
				lwc_linkedlist_remove(&list, node);
			}

			/*
			 * For endpoint removals, compare the returned pointer with the
			 * old endpoint. The by-address call returns void, so node still
			 * holds the selected pointer. In all cases, verify that removal
			 * cleared both links before the node can be reused.
			 */
			assert(node == expected[index]);
			assert(node->prev == NULL);
			assert(node->next == NULL);

			/*
			 * Close the gap without changing the order of the survivors.
			 * The slot just past the new tail becomes the first free slot.
			 */
			count--;
			for(i = index; i < count; i++) {
				expected[i] = expected[i + 1];
			}

			expected[count] = node;
		}

		/* Catch a bad update before a later operation can hide it. */
		check_list(&list, expected, count);
	}

	return 0;
}
