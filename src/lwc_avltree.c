#include "../include/lwc/internal/avltree.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_avltree, lwc_avltree_node)

#define BST_TREE struct lwc_avltree
#define BST(suffix) lwc_avltree_##suffix
#include "lwc_binary_tree.h"
#undef BST
#undef BST_TREE

/* The node is two levels heavier on one side. Return the new subtree root. */
static struct lwc_avltree_node* avl_rebalance(struct lwc_avltree* self,
		struct lwc_avltree_node* node) {
	bool right_heavy = node->balance > 0;
	signed char side = right_heavy ? 1 : -1;
	signed char opposite = (signed char)(-side);
	struct lwc_avltree_node* child = right_heavy ? node->right : node->left;
	struct lwc_avltree_node* pivot;

	/* An inner grandchild becomes the root in a double rotation. Its
	 * previous balance tells which of the two outer nodes loses height. */
	if(child->balance == opposite) {
		pivot = right_heavy ? child->left : child->right;
		lwc_avltree_rotate_up(self, pivot);
		lwc_avltree_rotate_up(self, pivot);
		node->balance = pivot->balance == side ? opposite : 0;
		child->balance = pivot->balance == opposite ? side : 0;
		pivot->balance = 0;
		return pivot;
	}

	lwc_avltree_rotate_up(self, child);
	if(child->balance == 0) {
		/* Only deletion can leave a balanced heavy child. This rotation
		 * preserves the subtree height, so propagation stops here. */
		node->balance = side;
		child->balance = opposite;
	} else {
		node->balance = 0;
		child->balance = 0;
	}

	return child;
}

void lwc_avltree_insert(struct lwc_avltree* self, struct lwc_avltree_node* parent,
		struct lwc_avltree_node** link, struct lwc_avltree_node* node) {
	lwc_avltree_link_node(self, parent, link, node);
	node->balance = 0;

	/* Propagate a height increase only until it is absorbed or repaired. */
	while(parent != NULL) {
		if(node == parent->left) {
			parent->balance--;
		} else {
			parent->balance++;
		}

		if(parent->balance == 0) {
			break;
		}

		if(parent->balance < -1 || parent->balance > 1) {
			avl_rebalance(self, parent);
			break;
		}

		node = parent;
		parent = node->parent;
	}
}

/* A deletion can shorten several subtrees in succession, even after rotation. */
static void avl_fix_remove(struct lwc_avltree* self, struct lwc_avltree_node* parent,
		bool left_shrank) {
	struct lwc_avltree_node* node;

	while(parent != NULL) {
		if(left_shrank) {
			parent->balance++;
		} else {
			parent->balance--;
		}

		if(parent->balance < -1 || parent->balance > 1) {
			parent = avl_rebalance(self, parent);
		}

		if(parent->balance != 0) {
			break;
		}

		node = parent;
		parent = node->parent;
		left_shrank = parent != NULL && node == parent->left;
	}
}

void lwc_avltree_remove(struct lwc_avltree* self, struct lwc_avltree_node* node) {
	struct lwc_avltree_removal removed = lwc_avltree_unlink_node(self, node);

	if(removed.successor != NULL)
		removed.successor->balance = node->balance;

	node->balance = 0;
	avl_fix_remove(self, removed.parent, removed.left);
}
