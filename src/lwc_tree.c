#include "../include/lwc/internal/tree.h"

#include "../include/lwc/internal/debug.h"

/* A missing neighbor marks the corresponding end of the parent's child list. */
bool lwc_tree_link_child(struct lwc_tree_node* root, struct lwc_tree_node* parent,
		struct lwc_tree_node* prev, struct lwc_tree_node* next, struct lwc_tree_node* node) {
	if(parent == NULL)
		return false;

	if(node == root)
		return false;

	LWC_DEBUG_ASSERT(node != NULL);
	if(node->parent != NULL)
		return false;

	node->parent = parent;
	node->prev_sibling = prev;
	node->next_sibling = next;

	if(prev == NULL) {
		parent->first_child = node;
	} else {
		prev->next_sibling = node;
	}

	if(next == NULL) {
		parent->last_child = node;
	} else {
		next->prev_sibling = node;
	}

	return true;
}

void lwc_tree_detach(struct lwc_tree_node** root, struct lwc_tree_node* node) {
	struct lwc_tree_node* parent;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(*root, node));

	parent = node->parent;
	if(parent == NULL) {
		*root = NULL;
		return;
	}

	if(node->prev_sibling == NULL) {
		parent->first_child = node->next_sibling;
	} else {
		node->prev_sibling->next_sibling = node->next_sibling;
	}

	if(node->next_sibling == NULL) {
		parent->last_child = node->prev_sibling;
	} else {
		node->next_sibling->prev_sibling = node->prev_sibling;
	}

	node->parent = NULL;
	node->prev_sibling = NULL;
	node->next_sibling = NULL;
}

size_t lwc_tree_get_depth(const struct lwc_tree_node* node) {
	size_t depth = 0;

	while(node->parent != NULL) {
		node = node->parent;
		depth++;
	}

	return depth;
}

static struct lwc_tree_node* first_leaf(struct lwc_tree_node* node) {
	while(node->first_child != NULL) {
		node = node->first_child;
	}

	return node;
}

void lwc_tree_get_subtree_iter(struct lwc_tree_node* root, enum lwc_tree_order order,
		struct lwc_tree_iter* iter) {
	iter->root = root;
	iter->order = order;
	iter->next = root;
	if(order == LWC_TREE_POSTORDER && root != NULL)
		iter->next = first_leaf(root);
}

static struct lwc_tree_node* next_preorder(struct lwc_tree_node* node, const struct lwc_tree_node* root) {
	if(node->first_child != NULL)
		return node->first_child;

	/* Climb only as far as the requested subtree root. */
	while(node != root) {
		if(node->next_sibling != NULL) {
			return node->next_sibling;
		}

		node = node->parent;
	}

	return NULL;
}

static struct lwc_tree_node* next_postorder(struct lwc_tree_node* node, const struct lwc_tree_node* root) {
	if(node == root)
		return NULL;

	if(node->next_sibling != NULL)
		return first_leaf(node->next_sibling);

	return node->parent;
}

struct lwc_tree_node* lwc_tree_iter_next(struct lwc_tree_iter* iter) {
	struct lwc_tree_node* node = iter->next;

	if(node == NULL)
		return NULL;

	if(iter->order == LWC_TREE_POSTORDER) {
		iter->next = next_postorder(node, iter->root);
	} else {
		iter->next = next_preorder(node, iter->root);
	}

	return node;
}

size_t lwc_tree_get_count(struct lwc_tree_node* root) {
	struct lwc_tree_node* node;
	size_t count = 0;

	for(node = root; node != NULL; node = next_preorder(node, root)) {
		count++;
	}

	return count;
}

#ifdef LWC_ENABLE_DEBUG_CHECKS
bool lwc_tree_contains_node(struct lwc_tree_node* root, const struct lwc_tree_node* node) {
	struct lwc_tree_node* current;

	for(current = root; current != NULL; current = next_preorder(current, root)) {
		if(current == node) {
			return true;
		}
	}

	return false;
}
#endif
