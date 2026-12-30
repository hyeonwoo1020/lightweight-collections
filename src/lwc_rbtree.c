#include "lwc/rbtree.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_rbtree)

/* Missing children represent black leaves. */
static bool is_red(const struct lwc_rbtree_node* node) {
	return node != NULL && node->red;
}

static struct lwc_rbtree_node* first_node(struct lwc_rbtree_node* node) {
	while(node->left != NULL) {
		node = node->left;
	}

	return node;
}

static struct lwc_rbtree_node* last_node(struct lwc_rbtree_node* node) {
	while(node->right != NULL) {
		node = node->right;
	}

	return node;
}

/* Replace the incoming link and leave both sets of child links to the caller. */
static void replace_node(struct lwc_rbtree* self, struct lwc_rbtree_node* node,
		struct lwc_rbtree_node* replacement) {
	struct lwc_rbtree_node* parent = node->parent;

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
static void rotate_up(struct lwc_rbtree* self, struct lwc_rbtree_node* node) {
	struct lwc_rbtree_node* parent = node->parent;
	struct lwc_rbtree_node* middle;

	replace_node(self, parent, node);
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
		if((node == parent->left) != left) {
			rotate_up(self, node);
			parent = node;
		}

		parent->red = false;
		grandparent->red = true;
		rotate_up(self, parent);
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
			rotate_up(self, sibling);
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
			rotate_up(self, near_child);
			far_child = sibling;
			sibling = near_child;
		}

		sibling->red = parent->red;
		parent->red = false;
		far_child->red = false;
		rotate_up(self, sibling);
		return;
	}

	if(node != NULL)
		node->red = false;
}

void lwc_rbtree_init(struct lwc_rbtree* self) {
	self->root = NULL;
	self->count = 0;
}

void lwc_rbtree_clear(struct lwc_rbtree* self) {
	lwc_rbtree_init(self);
}

void lwc_rbtree_insert(struct lwc_rbtree* self, struct lwc_rbtree_node* parent,
		struct lwc_rbtree_node** link, struct lwc_rbtree_node* node) {
	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!lwc_rbtree_contains_node(self, node));
#ifdef LWC_ENABLE_DEBUG_CHECKS
	if(parent == NULL) {
		LWC_DEBUG_ASSERT(link == &self->root);
	} else {
		LWC_DEBUG_ASSERT(lwc_rbtree_contains_node(self, parent));
		LWC_DEBUG_ASSERT(link == &parent->left || link == &parent->right);
	}

	LWC_DEBUG_ASSERT(*link == NULL);
#endif

	node->parent = parent;
	node->left = NULL;
	node->right = NULL;
	node->red = true;
	*link = node;
	self->count++;
	fix_insert(self, node);
}

void lwc_rbtree_remove(struct lwc_rbtree* self, struct lwc_rbtree_node* node) {
	struct lwc_rbtree_node* parent;
	struct lwc_rbtree_node* child;
	struct lwc_rbtree_node* successor;
	bool removed_red;

	LWC_DEBUG_ASSERT(lwc_rbtree_contains_node(self, node));

	if(node->left == NULL || node->right == NULL) {
		parent = node->parent;
		child = node->left != NULL ? node->left : node->right;
		removed_red = node->red;
		replace_node(self, node, child);
	} else {
		/* Move the successor itself. Its former position may need repair. */
		successor = first_node(node->right);
		child = successor->right;
		removed_red = successor->red;
		if(successor->parent == node) {
			parent = successor;
		} else {
			parent = successor->parent;
			replace_node(self, successor, child);
			successor->right = node->right;
			successor->right->parent = successor;
		}

		replace_node(self, node, successor);
		successor->left = node->left;
		successor->left->parent = successor;
		successor->red = node->red;
	}

	node->parent = NULL;
	node->left = NULL;
	node->right = NULL;
	node->red = false;
	self->count--;

	if(!removed_red)
		fix_remove(self, child, parent);
}

struct lwc_rbtree_node* lwc_rbtree_get_first(const struct lwc_rbtree* self) {
	return self->root == NULL ? NULL : first_node(self->root);
}

struct lwc_rbtree_node* lwc_rbtree_get_last(const struct lwc_rbtree* self) {
	return self->root == NULL ? NULL : last_node(self->root);
}

struct lwc_rbtree_node* lwc_rbtree_get_next(const struct lwc_rbtree_node* node) {
	struct lwc_rbtree_node* parent = node->parent;

	if(node->right != NULL)
		return first_node(node->right);

	while(parent != NULL && node == parent->right) {
		node = parent;
		parent = node->parent;
	}

	return parent;
}

struct lwc_rbtree_node* lwc_rbtree_get_prev(const struct lwc_rbtree_node* node) {
	struct lwc_rbtree_node* parent = node->parent;

	if(node->left != NULL)
		return last_node(node->left);

	while(parent != NULL && node == parent->left) {
		node = parent;
		parent = node->parent;
	}

	return parent;
}

size_t lwc_rbtree_get_count(const struct lwc_rbtree* self) {
	return self->count;
}

bool lwc_rbtree_is_empty(const struct lwc_rbtree* self) {
	return self->count == 0;
}

void lwc_rbtree_get_iter(const struct lwc_rbtree* self, struct lwc_rbtree_iter* iter) {
	iter->next = lwc_rbtree_get_first(self);
}

struct lwc_rbtree_node* lwc_rbtree_iter_next(struct lwc_rbtree_iter* iter) {
	struct lwc_rbtree_node* node = iter->next;

	if(node != NULL)
		iter->next = lwc_rbtree_get_next(node);

	return node;
}
