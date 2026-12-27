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
	struct item ten = { .key = 10 };
	struct item twenty = { .key = 20 };
	struct item thirty = { .key = 30 };
	struct item forty = { .key = 40 };
	struct item* item;
	struct item* end;

	item_tree_init(&tree);
	item_tree_insert(&tree, &thirty);
	item_tree_insert(&tree, &ten);
	item_tree_insert(&tree, &forty);
	item_tree_insert(&tree, &twenty);

	/* Visit the closed interval [15, 30] in ascending key order. */
	item = item_tree_find_greater_equal(&tree, 15);
	end = item_tree_find_greater(&tree, 30);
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
	descending_item_tree descending_tree;
	struct item ten = { .key = 10 };
	struct item twenty = { .key = 20 };
	struct item thirty = { .key = 30 };
	struct item forty = { .key = 40 };
	struct item* item;
	struct item* end;

	descending_item_tree_init(&descending_tree);
	descending_item_tree_insert(&descending_tree, &thirty);
	descending_item_tree_insert(&descending_tree, &ten);
	descending_item_tree_insert(&descending_tree, &forty);
	descending_item_tree_insert(&descending_tree, &twenty);

	/* In descending order, [15, 30] starts at 30 and ends before the first key below 15. */
	item = descending_item_tree_find_greater_equal(&descending_tree, 30);
	end = descending_item_tree_find_greater(&descending_tree, 15);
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
