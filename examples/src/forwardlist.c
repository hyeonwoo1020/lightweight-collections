#include <lwc/forwardlist.h>

#include <stdio.h>

struct item {
	int value;
	struct lwc_forwardlist_node node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(item_list, struct item, node)
#include <lwc/template.h>

int main(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item four = { .value = 4 };
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);
	item_list_add_last(&list, &four);

	/* Remove 2 from [1, 2, 4], then insert 3 after 1 to get [1, 3, 4]. */
	item = item_list_remove_after(&list, &one);
	if(item != NULL)
		printf("Removed %d\n", item->value);

	item_list_insert_after(&list, &one, &three);

	while((item = item_list_remove_first(&list)) != NULL) {
		printf("%d\n", item->value);
	}

	return 0;
}
