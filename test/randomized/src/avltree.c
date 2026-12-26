/**
 * @file
 * @brief Checks AVL balance and key order against an array after each update.
 */
#include <lwc/avltree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

enum { CAPACITY = 128 };

struct item {
	int key;
	struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(item_tree, struct item, node, LWC_KEY_INT(key))
#include <lwc/template.h>

/* Derive each height from the links alone, independent of stored balances. */
static int check_height(struct lwc_avltree_node* node, const struct lwc_avltree_node* parent,
		int lower, int upper) {
	int key;
	int left;
	int right;

	if(node == NULL)
		return 0;

	assert(node->parent == parent);
	key = item_tree_from_node(node)->key;
	assert(lower < key && key < upper);

	left = check_height(node->left, node, lower, key);
	right = check_height(node->right, node, key, upper);
	assert(right - left >= -1 && right - left <= 1);
	assert(node->balance == right - left);
	return 1 + (left > right ? left : right);
}

/* A non-NULL array slot identifies the exact item expected at that key. */
static void check_tree(const item_tree* tree, struct item* const* expected) {
	struct item* previous = NULL;
	struct item* next = NULL;
	struct item* item;
	item_tree_iter iter;
	size_t count = 0;
	int key;

	check_height(tree->tree.root, NULL, -1, CAPACITY);
	item_tree_get_iter(tree, &iter);
	for(key = 0; key < CAPACITY; key++) {
		assert(item_tree_find(tree, key) == expected[key]);
		assert(item_tree_find_less(tree, key) == previous);
		if(expected[key] != NULL) {
			item = item_tree_iter_next(&iter);
			assert(item == expected[key]);
			assert(item_tree_get_prev(item) == previous);
			previous = item;
			count++;
		}

		assert(item_tree_find_less_equal(tree, key) == previous);
	}

	item = item_tree_iter_next(&iter);
	assert(item == NULL);
	assert(item_tree_get_last(tree) == previous);
	assert(item_tree_get_count(tree) == count);
	assert(item_tree_is_empty(tree) == (count == 0));

	for(key = CAPACITY - 1; key >= 0; key--) {
		assert(item_tree_find_greater(tree, key) == next);
		if(expected[key] != NULL) {
			assert(item_tree_get_next(expected[key]) == next);
			next = expected[key];
		}

		assert(item_tree_find_greater_equal(tree, key) == next);
	}

	assert(item_tree_get_first(tree) == next);
}

/* Toggle the chosen key and check the tree before any later update can mask a bug. */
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
			assert(items[key].node.balance == 0);
			expected[key] = NULL;
		}

		check_tree(&tree, expected);
	}

	return 0;
}
