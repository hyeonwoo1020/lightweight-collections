/**
 * @file
 * @brief Checks the intrusive list against an array of node pointers.
 *
 * The test applies each operation to both the list and the array. The array
 * tracks order by index, so a broken link cannot change the expected order.
 * An assertion failure aborts the test and CTest reports the failing check.
 */
#include <lwc/dlinkedlist.h>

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
static void check_list(struct lwc_dlinkedlist* list, struct lwc_dlinkedlist_node** expected, size_t count) {
	size_t i;

	assert(lwc_dlinkedlist_get_count(list) == count);
	assert(lwc_dlinkedlist_get_first(list) == (count == 0 ? NULL : expected[0]));
	assert(lwc_dlinkedlist_get_last(list) == (count == 0 ? NULL : expected[count - 1]));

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
	struct lwc_dlinkedlist list;
	struct lwc_dlinkedlist_node nodes[CAPACITY] = {0};
	struct lwc_dlinkedlist_node* expected[CAPACITY];
	struct lwc_dlinkedlist_node* node;
	size_t count = 0;
	size_t i;
	size_t index;
	int step;
	int op;

	lwc_dlinkedlist_init(&list);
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
		/*
		 * Choose among append, prepend, remove first, remove last and
		 * remove by address. Restrict the choice to insertions when empty
		 * and removals when all nodes are in use.
		 */
		op = rand() % 5;

		if(count == 0)
			op = rand() % 2;

		if(count == CAPACITY)
			op = 2 + rand() % 3;

		if(op == 0) {
			/* The first free slot is already at the new tail position. */
			lwc_dlinkedlist_add_last(&list, expected[count]);
			count++;
		} else if(op == 1) {
			/*
			 * Save the free pointer before shifting the active range.
			 * Copy from right to left to avoid overwriting unread entries.
			 */
			node = expected[count];
			lwc_dlinkedlist_add_first(&list, node);
			for(i = count; i > 0; i--) {
				expected[i] = expected[i - 1];
			}

			expected[0] = node;
			count++;
		} else {
			if(op == 2) {
				index = 0;
				node = lwc_dlinkedlist_remove_first(&list);
			} else if(op == 3) {
				index = count - 1;
				node = lwc_dlinkedlist_remove_last(&list);
			} else {
				/* Any active node is valid here, including either endpoint. */
				index = (size_t)rand() % count;
				node = expected[index];
				lwc_dlinkedlist_remove(&list, node);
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
