/**
 * @file
 * @brief Checks tree invariants and key order after each random update.
 */
#include <lwc/rbtree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

enum { CAPACITY = 128 };

struct item {
	int key;
	struct lwc_rbtree_node node;
};

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, node, LWC_KEY_INT(key))
#include <lwc/template.h>

/* Check both parent links and the red and black height rules at every node. */
static size_t check_subtree(const struct lwc_rbtree_node* node, const struct lwc_rbtree_node* parent) {
	size_t left_height;
	size_t right_height;

	if(node == NULL)
		return 0;

	assert(node->parent == parent);
	if(node->red) {
		assert(parent != NULL);
		assert(!parent->red);
	}

	left_height = check_subtree(node->left, node);
	right_height = check_subtree(node->right, node);
	assert(left_height == right_height);
	return left_height + (node->red ? 0u : 1u);
}

/* Each array slot holds the expected item for that key, or NULL when absent.
 * Scan in both directions to check the nearest matches for every query. */
static void check_tree(const item_tree* tree, struct item* const* expected) {
	struct item* prev = NULL;
	struct item* next = NULL;
	struct item* item;
	size_t count = 0;
	int key;

	check_subtree(tree->tree.root, NULL);
	for(key = 0; key < CAPACITY; key++) {
		assert(item_tree_find_less(tree, key) == prev);
		if(expected[key] != NULL)
			prev = expected[key];

		assert(item_tree_find_less_equal(tree, key) == prev);
	}

	item = item_tree_get_last(tree);
	for(key = CAPACITY - 1; key >= 0; key--) {
		assert(item_tree_find(tree, key) == expected[key]);
		assert(item_tree_find_greater(tree, key) == next);
		if(expected[key] != NULL) {
			assert(item == expected[key]);
			assert(item_tree_get_next(item) == next);
			next = item;
			item = item_tree_get_prev(item);
			count++;
		}

		assert(item_tree_find_greater_equal(tree, key) == next);
	}

	assert(item == NULL);
	assert(item_tree_get_first(tree) == next);
	assert(item_tree_get_count(tree) == count);
	assert(item_tree_is_empty(tree) == (count == 0));
}

/* Toggle one key per step and verify that removal detaches the requested node. */
int main(void) {
	item_tree tree;
	struct item items[CAPACITY] = {0};
	struct item* expected[CAPACITY] = {0};
	int key;
	int step;
	bool inserted;

	item_tree_init(&tree);
	check_tree(&tree, expected);

	srand(42);
	for(step = 0; step < 10000; step++) {
		key = rand() % CAPACITY;
		if(expected[key] == NULL) {
			items[key].key = key;
			inserted = item_tree_insert(&tree, &items[key]);
			assert(inserted);
			expected[key] = &items[key];
		} else {
			item_tree_remove(&tree, &items[key]);
			assert(items[key].node.parent == NULL);
			assert(items[key].node.left == NULL);
			assert(items[key].node.right == NULL);
			expected[key] = NULL;
		}

		check_tree(&tree, expected);
	}

	return 0;
}
