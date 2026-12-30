#include <lwc/avltree.h>

#include <stdio.h>

struct item {
	unsigned int key;
	struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>

static void example_ascending(void) {
	item_tree tree;
	struct item one = { .key = 1 };
	struct item two = { .key = 2 };
	struct item four = { .key = 4 };
	struct item* item;

	item_tree_init(&tree);
	item_tree_insert(&tree, &one);
	item_tree_insert(&tree, &two);
	item_tree_insert(&tree, &four);

	/* Key 3 is absent. Find its neighbors in [1, 2, 4]. */
	item = item_tree_find_less_equal(&tree, 3);
	if(item != NULL)
		printf("Ascending find_less_equal(3) returned %u\n", item->key);

	item = item_tree_find_greater(&tree, 3);
	if(item != NULL)
		printf("Ascending find_greater(3) returned %u\n", item->key);
}

#define LWC_TEMPLATE LWC_AVLTREE(descending_item_tree, struct item, node, LWC_KEY_UINT_DESC(key))
#include <lwc/template.h>

static void example_descending(void) {
	descending_item_tree tree;
	struct item one = { .key = 1 };
	struct item two = { .key = 2 };
	struct item four = { .key = 4 };
	struct item* item;

	descending_item_tree_init(&tree);
	descending_item_tree_insert(&tree, &one);
	descending_item_tree_insert(&tree, &two);
	descending_item_tree_insert(&tree, &four);

	/* In [4, 2, 1], the first key at or below 3 is 2. */
	item = descending_item_tree_find_greater_equal(&tree, 3);
	if(item != NULL)
		printf("Descending find_greater_equal(3) returned %u\n", item->key);

	printf("Descending order:");
	LWC_FOREACH(descending_item_tree, &tree, item) {
		printf(" %u", item->key);
	}

	printf("\n");
}

int main(void) {
	example_ascending();
	example_descending();

	return 0;
}
