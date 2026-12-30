/**
 * @file
 * @brief Compares singly linked list updates with an array of node pointers.
 */
#include <lwc/forwardlist.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

struct item {
	struct lwc_forwardlist_node node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(item_list, struct item, node)
#include <lwc/template.h>

/* Check the endpoints and every link without following a potentially cyclic list. */
static void check_list(const item_list* list, struct item** expected, size_t count) {
	size_t i;

	assert(item_list_get_count(list) == count);
	if(count == 0) {
		assert(item_list_is_empty(list));
	} else {
		assert(!item_list_is_empty(list));
	}

	assert(item_list_get_first(list) == (count == 0 ? NULL : expected[0]));
	assert(item_list_get_last(list) == (count == 0 ? NULL : expected[count - 1]));

	for(i = 0; i < count; i++) {
		assert(item_list_get_next(expected[i]) == (i + 1 == count ? NULL : expected[i + 1]));
	}
}

/* Mix insertions and removals, reusing detached nodes throughout the run. */
int main(void) {
	enum { CAPACITY = 16 };
	enum { ADD_FIRST, ADD_LAST, INSERT_AFTER };
	enum { REMOVE_FIRST, REMOVE_AFTER, REMOVE };
	item_list list;
	struct item nodes[CAPACITY] = {0};
	struct item* expected[CAPACITY];
	struct item* node;
	size_t count = 0;
	size_t i;
	size_t index;
	int step;
	int op;

	/* The first count entries are in list order. The rest are free nodes. */
	for(i = 0; i < CAPACITY; i++) {
		expected[i] = &nodes[i];
	}

	item_list_init(&list);
	check_list(&list, expected, count);
	srand(42);
	for(step = 0; step < 10000; step++) {
		if(count < CAPACITY && (count == 0 || rand() % 2 == 0)) {
			op = rand() % (count == 0 ? 2 : 3);
			node = expected[count];
			if(op == ADD_FIRST) {
				index = 0;
				item_list_add_first(&list, node);
			} else if(op == ADD_LAST) {
				index = count;
				item_list_add_last(&list, node);
			} else {
				index = 1 + (size_t)rand() % count;
				item_list_insert_after(&list, expected[index - 1], node);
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
				node = item_list_remove_first(&list);
			} else if(op == REMOVE_AFTER) {
				index = 1 + (size_t)rand() % count;
				node = item_list_remove_after(&list, expected[index - 1]);
			} else {
				index = (size_t)rand() % count;
				node = expected[index];
				item_list_remove(&list, node);
			}

			/* Removing after the tail leaves the entire array unchanged. */
			if(index == count) {
				assert(node == NULL);
			} else {
				assert(node == expected[index]);
				assert(node->node.next == NULL);

				count--;
				for(i = index; i < count; i++) {
					expected[i] = expected[i + 1];
				}

				expected[count] = node;
			}
		}

		check_list(&list, expected, count);
	}

	return 0;
}
