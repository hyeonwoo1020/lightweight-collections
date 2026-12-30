#include <lwc/arraylist.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(int_list, int)
#include <lwc/template.h>

static void examples_int(void) {
	int_list list;
	int items[3];
	int removed;
	int value;

	int_list_init(&list, items, 3);
	int_list_add_last(&list, 10);
	int_list_add_last(&list, 30);
	int_list_insert_at(&list, 1, 20);

	/* Removing 20 shifts 30 into the same slot. */
	if(!int_list_remove_at(&list, 1, &removed))
		return;

	printf("Removed %d\n", removed);
	if(int_list_get_at(&list, 1, &value))
		printf("Now at index 1: %d\n", value);
}

struct item {
	int value;
};

#define LWC_TEMPLATE LWC_ARRAYLIST(item_list, struct item*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	item_list list;
	struct item* items[4];
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item four = { .value = 4 };
	struct item* removed;
	struct item* item;
	struct item** slot;

	item_list_init(&list, items, 4);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &three);
	item_list_add_last(&list, &four);
	item_list_insert_at(&list, 1, &two);

	/* Removing 2 shifts the remaining entries left to give [1, 3, 4]. */
	if(!item_list_remove_at(&list, 1, &removed))
		return;

	if(item_list_get_at(&list, 1, &item) && item != NULL)
		printf("after remove_at: %d\n", item->value);

	item_list_insert_at(&list, 1, removed);

	/* Removing 2 by swapping in the last entry gives [1, 4, 3]. */
	item_list_swap_remove_at(&list, 1, NULL);
	if(item_list_get_at(&list, 1, &item) && item != NULL)
		printf("after swap_remove_at: %d\n", item->value);

	LWC_FOREACH(item_list, &list, slot) {
		printf("%d\n", (*slot)->value);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
