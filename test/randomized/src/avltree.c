/**
 * @file
 * @brief Checks AVL insertion shapes, balance factors and key order.
 */
#include "tree_shape.h"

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

/* Recompute heights in the model without using the implementation's balance factors. */
static int shape_height(const struct shape_node* node) {
	int left;
	int right;

	if(node == NULL)
		return 0;

	left = shape_height(node->left);
	right = shape_height(node->right);
	return 1 + (left > right ? left : right);
}

/* Insert by key and rebalance on the way back up the recursive search path. */
static struct shape_node* insert_shape(struct shape_node* root, struct shape_node* leaf) {
	int balance;

	if(root == NULL)
		return leaf;

	if(leaf->key < root->key)
		root->left = insert_shape(root->left, leaf);
	else
		root->right = insert_shape(root->right, leaf);

	balance = shape_height(root->right) - shape_height(root->left);
	if(balance < -1) {
		if(leaf->key > root->left->key)
			root->left = rotate_left(root->left);

		return rotate_right(root);
	}

	if(balance > 1) {
		if(leaf->key < root->right->key)
			root->right = rotate_right(root->right);

		return rotate_left(root);
	}

	return root;
}

/* A validated removal supplies the starting shape for the next run of insertions. */
static struct shape_node* copy_shape(struct lwc_avltree_node* node, struct shape_node* nodes) {
	struct shape_node* copy;
	int key;

	if(node == NULL)
		return NULL;

	key = item_tree_from_node(node)->key;
	assert(key >= 0 && key < CAPACITY);
	copy = &nodes[key];
	copy->key = key;
	copy->left = copy_shape(node->left, nodes);
	copy->right = copy_shape(node->right, nodes);
	return copy;
}

/* Match every expected address and missing child before checking heights. */
static void check_shape(const struct lwc_avltree_node* node, const struct shape_node* expected,
		const struct item* items) {
	if(expected == NULL) {
		assert(node == NULL);
		return;
	}

	assert(node == &items[expected->key].node);
	check_shape(node->left, expected->left, items);
	check_shape(node->right, expected->right, items);
}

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
	struct shape_node nodes[CAPACITY] = {0};
	struct shape_node* root = NULL;
	int key;
	int step;
	bool inserted;

	item_tree_init(&tree);
	check_tree(&tree, expected);

	srand(42);
	for(step = 0; step < 10000; step++) {
		key = rand() % CAPACITY;
		if(expected[key] == NULL) {
			nodes[key] = (struct shape_node){ .key = key };
			root = insert_shape(root, &nodes[key]);
			items[key].key = key;
			inserted = item_tree_insert(&tree, &items[key]);
			assert(inserted);
			expected[key] = &items[key];
			check_shape(tree.tree.root, root, items);
		} else {
			item_tree_remove(&tree, &items[key]);
			assert(items[key].node.parent == NULL);
			assert(items[key].node.left == NULL);
			assert(items[key].node.right == NULL);
			assert(items[key].node.balance == 0);
			expected[key] = NULL;
		}

		check_tree(&tree, expected);
		if(expected[key] == NULL)
			root = copy_shape(tree.tree.root, nodes);
	}

	return 0;
}
