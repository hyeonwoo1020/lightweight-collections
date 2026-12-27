/**
 * @file
 * @brief Checks red-black insertion shapes, colors and key order.
 */
#include "tree_shape.h"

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

static bool is_red(const struct shape_node* node) {
	return node != NULL && node->red;
}

static bool has_red_pair(const struct shape_node* node) {
	return is_red(node) && (is_red(node->left) || is_red(node->right));
}

/* Repair a red pair at its black grandparent while unwinding the search path. */
static struct shape_node* insert_shape(struct shape_node* root, struct shape_node* leaf) {
	bool left_pair;

	if(root == NULL)
		return leaf;

	if(leaf->key < root->key)
		root->left = insert_shape(root->left, leaf);
	else
		root->right = insert_shape(root->right, leaf);

	left_pair = has_red_pair(root->left);
	if(!left_pair && !has_red_pair(root->right))
		return root;

	root->red = true;
	if(is_red(root->left) && is_red(root->right)) {
		root->left->red = false;
		root->right->red = false;
		return root;
	}

	if(left_pair) {
		if(is_red(root->left->right))
			root->left = rotate_left(root->left);

		root = rotate_right(root);
	} else {
		if(is_red(root->right->left))
			root->right = rotate_right(root->right);

		root = rotate_left(root);
	}

	root->red = false;
	return root;
}

/* A validated removal supplies the starting shape and colors for the next insertions. */
static struct shape_node* copy_shape(struct lwc_rbtree_node* node, struct shape_node* nodes) {
	struct shape_node* copy;
	int key;

	if(node == NULL)
		return NULL;

	key = item_tree_from_node(node)->key;
	assert(key >= 0 && key < CAPACITY);
	copy = &nodes[key];
	copy->key = key;
	copy->red = node->red;
	copy->left = copy_shape(node->left, nodes);
	copy->right = copy_shape(node->right, nodes);
	return copy;
}

/* Compare colors, exact node addresses and missing children against the model. */
static void check_shape(const struct lwc_rbtree_node* node, const struct shape_node* expected,
		const struct item* items) {
	if(expected == NULL) {
		assert(node == NULL);
		return;
	}

	assert(node == &items[expected->key].node);
	assert(node->red == expected->red);
	check_shape(node->left, expected->left, items);
	check_shape(node->right, expected->right, items);
}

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
			nodes[key] = (struct shape_node){ .key = key, .red = true };
			root = insert_shape(root, &nodes[key]);
			root->red = false;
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
			expected[key] = NULL;
		}

		check_tree(&tree, expected);
		if(expected[key] == NULL)
			root = copy_shape(tree.tree.root, nodes);
	}

	return 0;
}
