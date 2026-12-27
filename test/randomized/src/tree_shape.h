#ifndef TEST_RANDOMIZED_TREE_SHAPE_H
#define TEST_RANDOMIZED_TREE_SHAPE_H

#include <stdbool.h>

/* The insertion models store only downward links. The red-black model also tracks color. */
struct shape_node {
	int key;
	struct shape_node* left;
	struct shape_node* right;
	bool red;
};

/* A(L, B(M, R)) becomes B(A(L, M), R). */
static inline struct shape_node* rotate_left(struct shape_node* root) {
	struct shape_node* pivot = root->right;

	root->right = pivot->left;
	pivot->left = root;
	return pivot;
}

/* B(A(L, M), R) becomes A(L, B(M, R)). */
static inline struct shape_node* rotate_right(struct shape_node* root) {
	struct shape_node* pivot = root->left;

	root->left = pivot->right;
	pivot->right = root;
	return pivot;
}

#endif
