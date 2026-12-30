#include "../include/lwc/internal/rbtree.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_rbtree, lwc_rbtree_node)

#define BST_TREE struct lwc_rbtree
#define BST(suffix) lwc_rbtree_##suffix
#include "lwc_binary_tree.h"
#undef BST
#undef BST_TREE

/* Missing children represent black leaves. */
static bool is_red(const struct lwc_rbtree_node* node) {
	return node != NULL && node->red;
}

static void fix_insert(struct lwc_rbtree* self, struct lwc_rbtree_node* node) {
	struct lwc_rbtree_node* parent;
	struct lwc_rbtree_node* grandparent;
	struct lwc_rbtree_node* uncle;
	bool left;

	while(is_red(node->parent)) {
		parent = node->parent;
		grandparent = parent->parent;
		left = parent == grandparent->left;
		uncle = left ? grandparent->right : grandparent->left;

		/* A red uncle lets us move the color conflict up two levels. */
		if(is_red(uncle)) {
			parent->red = false;
			uncle->red = false;
			grandparent->red = true;
			node = grandparent;
			continue;
		}

		/* Straighten an inner child before promoting the middle key. */
		if(node == (left ? parent->right : parent->left)) {
			lwc_rbtree_rotate_up(self, node);
			parent = node;
		}

		parent->red = false;
		grandparent->red = true;
		lwc_rbtree_rotate_up(self, parent);
		break;
	}

	self->root->red = false;
}

/* The paths through node are short one black node. If node is NULL, its
 * parent still identifies the missing link because the sibling must exist. */
static void fix_remove(struct lwc_rbtree* self, struct lwc_rbtree_node* node,
		struct lwc_rbtree_node* parent) {
	struct lwc_rbtree_node* sibling;
	struct lwc_rbtree_node* near_child;
	struct lwc_rbtree_node* far_child;
	bool left;

	while(node != self->root && !is_red(node)) {
		left = node == parent->left;
		sibling = left ? parent->right : parent->left;

		/* A red sibling has black children. Make one the new sibling. */
		if(is_red(sibling)) {
			sibling->red = false;
			parent->red = true;
			lwc_rbtree_rotate_up(self, sibling);
			sibling = left ? parent->right : parent->left;
		}

		near_child = left ? sibling->left : sibling->right;
		far_child = left ? sibling->right : sibling->left;
		if(!is_red(far_child)) {
			/* With two black children, pass the deficit to the parent. */
			if(!is_red(near_child)) {
				sibling->red = true;
				node = parent;
				parent = node->parent;
				continue;
			}

			/* Put the red child in position for the final rotation. */
			lwc_rbtree_rotate_up(self, near_child);
			far_child = sibling;
			sibling = near_child;
		}

		sibling->red = parent->red;
		parent->red = false;
		far_child->red = false;
		lwc_rbtree_rotate_up(self, sibling);
		return;
	}

	if(node != NULL)
		node->red = false;
}

void lwc_rbtree_insert(struct lwc_rbtree* self, struct lwc_rbtree_node* parent,
		struct lwc_rbtree_node** link, struct lwc_rbtree_node* node) {
	lwc_rbtree_link_node(self, parent, link, node);
	node->red = true;
	fix_insert(self, node);
}

void lwc_rbtree_remove(struct lwc_rbtree* self, struct lwc_rbtree_node* node) {
	struct lwc_rbtree_removal removed = lwc_rbtree_unlink_node(self, node);
	bool removed_red = node->red;

	if(removed.successor != NULL) {
		removed_red = removed.successor->red;
		removed.successor->red = node->red;
	}

	node->red = false;

	if(!removed_red)
		fix_remove(self, removed.child, removed.parent);
}
