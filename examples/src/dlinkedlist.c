#include <lwc/dlinkedlist.h>

#include <stdio.h>

struct item {
	int value;
	struct lwc_dlinkedlist_node node;
};

#define LWC_TEMPLATE LWC_DLINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>

static void example_add_last(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);
	item_list_add_last(&list, &three);

	printf("add_last:");
	LWC_FOREACH(item_list, &list, item) {
		printf(" %d", item->value);
	}

	printf("\n");
}

static void example_add_first(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;

	item_list_init(&list);
	item_list_add_first(&list, &one);
	item_list_add_first(&list, &two);
	item_list_add_first(&list, &three);

	printf("add_first:");
	LWC_FOREACH(item_list, &list, item) {
		printf(" %d", item->value);
	}

	printf("\n");
}

static void example_insert(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &two);
	item_list_insert_before(&list, &two, &one);
	item_list_insert_after(&list, &two, &three);

	printf("After inserting before and after 2:");
	LWC_FOREACH(item_list, &list, item) {
		printf(" %d", item->value);
	}

	printf("\n");
}

static void example_remove(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* first;
	struct item* last;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);
	item_list_add_last(&list, &three);

	item_list_remove(&list, &two);
	first = item_list_remove_first(&list);
	last = item_list_remove_last(&list);

	if(first != NULL)
		printf("Removed first: %d\n", first->value);

	if(last != NULL)
		printf("Removed last: %d\n", last->value);

	printf("Remaining count: %zu\n", item_list_get_count(&list));
}

static void example_traversal(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);
	item_list_add_last(&list, &three);

	printf("Head to tail:");
	item = item_list_get_first(&list);
	while(item != NULL) {
		printf(" %d", item->value);
		item = item_list_get_next(item);
	}

	printf("\nTail to head:");
	item = item_list_get_last(&list);
	while(item != NULL) {
		printf(" %d", item->value);
		item = item_list_get_prev(item);
	}

	printf("\nForeach:");
	LWC_FOREACH(item_list, &list, item) {
		printf(" %d", item->value);
	}

	printf("\n");
}

static void example_remove_during_iteration(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;
	item_list_iter iter;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);
	item_list_add_last(&list, &three);

	/* The iterator saves the next item before returning the current one. */
	item_list_get_iter(&list, &iter);
	while((item = item_list_iter_next(&iter)) != NULL) {
		if(item->value == 2)
			item_list_remove(&list, item);
	}

	printf("After removing 2 during iteration:");
	LWC_FOREACH(item_list, &list, item) {
		printf(" %d", item->value);
	}

	printf("\n");
}

static void example_clear(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);
	printf("Count before clear: %zu\n", item_list_get_count(&list));

	/* Clearing the list leaves the embedded nodes untouched. */
	item_list_clear(&list);

	printf("Count after clear: %zu\n", item_list_get_count(&list));
	printf("Empty after clear: %s\n", item_list_is_empty(&list) ? "yes" : "no");
}

int main(void) {
	example_add_last();
	example_add_first();
	example_insert();
	example_remove();
	example_traversal();
	example_remove_during_iteration();
	example_clear();

	return 0;
}
