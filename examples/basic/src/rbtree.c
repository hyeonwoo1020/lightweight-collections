#include <lwc/rbtree.h>

#include <stdio.h>

struct item {
	unsigned int key;
	struct lwc_rbtree_node node;
};

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>

static void example_ascending(void) {
	item_tree tree;
	struct item one = { .key = 1 };
	struct item two = { .key = 2 };
	struct item three = { .key = 3 };
	struct item four = { .key = 4 };
	struct item* item;
	struct item* end;

	item_tree_init(&tree);
	item_tree_insert(&tree, &three);
	item_tree_insert(&tree, &one);
	item_tree_insert(&tree, &four);
	item_tree_insert(&tree, &two);

	/* Visit the closed interval [2, 3] in ascending key order. */
	item = item_tree_find_greater_equal(&tree, 2);
	end = item_tree_find_greater(&tree, 3);
	while(item != end) {
		printf("In range: %u\n", item->key);
		item = item_tree_get_next(item);
	}

	/* The iterator saves the successor before each removal. */
	LWC_FOREACH(item_tree, &tree, item) {
		item_tree_remove(&tree, item);
		printf("Removed key %u\n", item->key);
	}
}

#define LWC_TEMPLATE LWC_RBTREE(descending_item_tree, struct item, node, LWC_KEY_UINT_DESC(key))
#include <lwc/template.h>

static void example_descending(void) {
	descending_item_tree tree;
	struct item one = { .key = 1 };
	struct item two = { .key = 2 };
	struct item three = { .key = 3 };
	struct item four = { .key = 4 };
	struct item* item;
	struct item* end;

	descending_item_tree_init(&tree);
	descending_item_tree_insert(&tree, &three);
	descending_item_tree_insert(&tree, &one);
	descending_item_tree_insert(&tree, &four);
	descending_item_tree_insert(&tree, &two);

	/* In descending order, [2, 3] starts at 3 and ends before the first key below 2. */
	item = descending_item_tree_find_greater_equal(&tree, 3);
	end = descending_item_tree_find_greater(&tree, 2);
	while(item != end) {
		printf("In range (descending): %u\n", item->key);
		item = descending_item_tree_get_next(item);
	}
}

int main(void) {
	example_ascending();
	example_descending();

	return 0;
}
