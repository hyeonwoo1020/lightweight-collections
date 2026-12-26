#include <lwc/linkedlist.h>

#include <stdio.h>

struct item {
	int value;
	struct lwc_linkedlist_node forward_node;
	struct lwc_linkedlist_node reverse_node;
};

#define LWC_LINKEDLIST_DEFINE (forward_list, struct item, forward_node)
#include <lwc/tmpl/linkedlist.h>

#define LWC_LINKEDLIST_DEFINE (reverse_list, struct item, reverse_node)
#include <lwc/tmpl/linkedlist.h>

struct item_lists {
	forward_list forward;
	reverse_list reverse;
};

static void example_multiple_lists(void) {
	struct item_lists lists;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;

	/* Each list uses a different node in the same three items. */
	forward_list_init(&lists.forward);
	forward_list_add_last(&lists.forward, &one);
	forward_list_add_last(&lists.forward, &two);
	forward_list_add_last(&lists.forward, &three);

	reverse_list_init(&lists.reverse);
	reverse_list_add_first(&lists.reverse, &one);
	reverse_list_add_first(&lists.reverse, &two);
	reverse_list_add_first(&lists.reverse, &three);

	printf("Forward list:");
	LWC_FOREACH(forward_list, &lists.forward, item) {
		printf(" %d", item->value);
	}

	printf("\nReverse list:");
	LWC_FOREACH(reverse_list, &lists.reverse, item) {
		printf(" %d", item->value);
	}

	printf("\n");
}

int main(void) {
	example_multiple_lists();

	return 0;
}
