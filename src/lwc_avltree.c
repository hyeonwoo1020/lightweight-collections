#include "lwc/avltree.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_avltree)

static struct lwc_avltree_node* avl_first_node(struct lwc_avltree_node* node) {
	while(node->left != NULL) {
		node = node->left;
	}

	return node;
}

static struct lwc_avltree_node* avl_last_node(struct lwc_avltree_node* node) {
	while(node->right != NULL) {
		node = node->right;
	}

	return node;
}

/* Replace the incoming link and leave both sets of child links to the caller. */
static void avl_replace_node(struct lwc_avltree* self, struct lwc_avltree_node* node,
		struct lwc_avltree_node* replacement) {
	struct lwc_avltree_node* parent = node->parent;

	if(parent == NULL) {
		self->root = replacement;
	} else if(parent->left == node) {
		parent->left = replacement;
	} else {
		parent->right = replacement;
	}

	if(replacement != NULL)
		replacement->parent = parent;
}

/* Promote a child over its parent, transferring the middle subtree. */
static void avl_rotate_up(struct lwc_avltree* self, struct lwc_avltree_node* node) {
	struct lwc_avltree_node* parent = node->parent;
	struct lwc_avltree_node* middle;

	avl_replace_node(self, parent, node);
	if(parent->left == node) {
		middle = node->right;
		parent->left = middle;
		node->right = parent;
	} else {
		middle = node->left;
		parent->right = middle;
		node->left = parent;
	}

	if(middle != NULL)
		middle->parent = parent;

	parent->parent = node;
}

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
		avl_rotate_up(self, pivot);
		avl_rotate_up(self, pivot);
		node->balance = pivot->balance == side ? opposite : 0;
		child->balance = pivot->balance == opposite ? side : 0;
		pivot->balance = 0;
		return pivot;
	}

	avl_rotate_up(self, child);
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

void lwc_avltree_init(struct lwc_avltree* self) {
	self->root = NULL;
	self->count = 0;
}

void lwc_avltree_clear(struct lwc_avltree* self) {
	lwc_avltree_init(self);
}

void lwc_avltree_insert(struct lwc_avltree* self, struct lwc_avltree_node* parent,
		struct lwc_avltree_node** link, struct lwc_avltree_node* node) {
	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!lwc_avltree_contains_node(self, node));
#ifdef LWC_ENABLE_DEBUG_CHECKS
	if(parent == NULL) {
		LWC_DEBUG_ASSERT(link == &self->root);
	} else {
		LWC_DEBUG_ASSERT(lwc_avltree_contains_node(self, parent));
		LWC_DEBUG_ASSERT(link == &parent->left || link == &parent->right);
	}

	LWC_DEBUG_ASSERT(*link == NULL);
#endif

	node->parent = parent;
	node->left = NULL;
	node->right = NULL;
	node->balance = 0;
	*link = node;
	self->count++;

	/* Propagate a height increase only until it is absorbed or repaired. */
	while(parent != NULL) {
		if(node == parent->left)
			parent->balance--;
		else
			parent->balance++;

		if(parent->balance == 0)
			break;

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
		if(left_shrank)
			parent->balance++;
		else
			parent->balance--;

		if(parent->balance < -1 || parent->balance > 1)
			parent = avl_rebalance(self, parent);

		if(parent->balance != 0)
			break;

		node = parent;
		parent = node->parent;
		left_shrank = parent != NULL && node == parent->left;
	}
}

void lwc_avltree_remove(struct lwc_avltree* self, struct lwc_avltree_node* node) {
	struct lwc_avltree_node* parent;
	struct lwc_avltree_node* successor;
	bool left_shrank;

	LWC_DEBUG_ASSERT(lwc_avltree_contains_node(self, node));

	if(node->left == NULL || node->right == NULL) {
		parent = node->parent;
		left_shrank = parent != NULL && node == parent->left;
		avl_replace_node(self, node, node->left != NULL ? node->left : node->right);
	} else {
		/* Transplant the successor so saved iterators still point to the
		 * same item. Repair starts where the successor used to be. */
		successor = avl_first_node(node->right);
		if(successor->parent == node) {
			parent = successor;
			left_shrank = false;
		} else {
			parent = successor->parent;
			left_shrank = true;
			avl_replace_node(self, successor, successor->right);
			successor->right = node->right;
			successor->right->parent = successor;
		}

		avl_replace_node(self, node, successor);
		successor->left = node->left;
		successor->left->parent = successor;
		successor->balance = node->balance;
	}

	node->parent = NULL;
	node->left = NULL;
	node->right = NULL;
	node->balance = 0;
	self->count--;
	avl_fix_remove(self, parent, left_shrank);
}

struct lwc_avltree_node* lwc_avltree_get_first(const struct lwc_avltree* self) {
	return self->root == NULL ? NULL : avl_first_node(self->root);
}

struct lwc_avltree_node* lwc_avltree_get_last(const struct lwc_avltree* self) {
	return self->root == NULL ? NULL : avl_last_node(self->root);
}

struct lwc_avltree_node* lwc_avltree_get_next(const struct lwc_avltree_node* node) {
	struct lwc_avltree_node* parent = node->parent;

	if(node->right != NULL)
		return avl_first_node(node->right);

	while(parent != NULL && node == parent->right) {
		node = parent;
		parent = node->parent;
	}

	return parent;
}

struct lwc_avltree_node* lwc_avltree_get_prev(const struct lwc_avltree_node* node) {
	struct lwc_avltree_node* parent = node->parent;

	if(node->left != NULL)
		return avl_last_node(node->left);

	while(parent != NULL && node == parent->left) {
		node = parent;
		parent = node->parent;
	}

	return parent;
}

size_t lwc_avltree_get_count(const struct lwc_avltree* self) {
	return self->count;
}

bool lwc_avltree_is_empty(const struct lwc_avltree* self) {
	return self->count == 0;
}

void lwc_avltree_get_iter(const struct lwc_avltree* self, struct lwc_avltree_iter* iter) {
	iter->next = lwc_avltree_get_first(self);
}

struct lwc_avltree_node* lwc_avltree_iter_next(struct lwc_avltree_iter* iter) {
	struct lwc_avltree_node* node = iter->next;

	if(node != NULL)
		iter->next = lwc_avltree_get_next(node);

	return node;
}
