#include <lwc/tree.h>

#include <stdio.h>

struct item {
	int value;
	struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(item_tree, struct item, node)
#include <lwc/template.h>

int main(void) {
	item_tree tree;
	item_tree_iter iter;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item four = { .value = 4 };
	struct item five = { .value = 5 };
	struct item* item;

	/* Root 1 has children 2 and 3. Their children are 4 and 5, respectively. */
	item_tree_init(&tree);
	if(!item_tree_set_root(&tree, &one))
		return 1;

	if(!item_tree_add_last_child(&tree, &one, &two))
		return 1;

	if(!item_tree_add_last_child(&tree, &two, &four))
		return 1;

	if(!item_tree_insert_after(&tree, &two, &three))
		return 1;

	if(!item_tree_add_last_child(&tree, &three, &five))
		return 1;

	printf("Preorder:");
	LWC_FOREACH(item_tree, &tree, item) {
		printf(" %d", item->value);
	}

	/* Detach each child before its parent. */
	printf("\nPostorder:");
	item_tree_get_postorder_iter(&tree, &iter);
	while((item = item_tree_iter_next(&iter)) != NULL) {
		printf(" %d", item->value);
		item_tree_detach(&tree, item);
	}

	printf("\n");
	return 0;
}
