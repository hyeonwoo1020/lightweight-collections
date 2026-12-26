#include <lwc/rbtree.h>

#include <stdio.h>

struct item {
	unsigned int key;
	struct lwc_rbtree_node node;
};

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>

int main(void) {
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

	return 0;
}
