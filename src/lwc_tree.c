#include "lwc/tree.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_tree)

void lwc_tree_init(struct lwc_tree* self) {
	self->root = NULL;
}

void lwc_tree_init_node(struct lwc_tree_node* node) {
	node->parent = NULL;
	node->first_child = NULL;
	node->last_child = NULL;
	node->prev_sibling = NULL;
	node->next_sibling = NULL;
}

void lwc_tree_clear(struct lwc_tree* self) {
	self->root = NULL;
}

bool lwc_tree_set_root(struct lwc_tree* self, struct lwc_tree_node* node) {
	if(self->root != NULL)
		return false;

	LWC_DEBUG_ASSERT(node != NULL);
	if(node->parent != NULL)
		return false;

	self->root = node;
	return true;
}

struct lwc_tree_node* lwc_tree_get_root(const struct lwc_tree* self) {
	return self->root;
}

/* A missing neighbor marks the corresponding end of the parent's child list. */
static bool link_child(struct lwc_tree* self, struct lwc_tree_node* parent,
		struct lwc_tree_node* prev, struct lwc_tree_node* next, struct lwc_tree_node* node) {
	if(parent == NULL)
		return false;

	if(node == self->root)
		return false;

	LWC_DEBUG_ASSERT(node != NULL);
	if(node->parent != NULL)
		return false;

	node->parent = parent;
	node->prev_sibling = prev;
	node->next_sibling = next;

	if(prev == NULL)
		parent->first_child = node;
	else
		prev->next_sibling = node;

	if(next == NULL)
		parent->last_child = node;
	else
		next->prev_sibling = node;

	return true;
}

bool lwc_tree_add_first_child(struct lwc_tree* self, struct lwc_tree_node* parent, struct lwc_tree_node* node) {
	LWC_DEBUG_ASSERT(lwc_tree_contains_node(self, parent));
	return link_child(self, parent, NULL, parent->first_child, node);
}

bool lwc_tree_add_last_child(struct lwc_tree* self, struct lwc_tree_node* parent, struct lwc_tree_node* node) {
	LWC_DEBUG_ASSERT(lwc_tree_contains_node(self, parent));
	return link_child(self, parent, parent->last_child, NULL, node);
}

bool lwc_tree_insert_before(struct lwc_tree* self, struct lwc_tree_node* position, struct lwc_tree_node* node) {
	LWC_DEBUG_ASSERT(lwc_tree_contains_node(self, position));
	return link_child(self, position->parent, position->prev_sibling, position, node);
}

bool lwc_tree_insert_after(struct lwc_tree* self, struct lwc_tree_node* position, struct lwc_tree_node* node) {
	LWC_DEBUG_ASSERT(lwc_tree_contains_node(self, position));
	return link_child(self, position->parent, position, position->next_sibling, node);
}

void lwc_tree_detach(struct lwc_tree* self, struct lwc_tree_node* node) {
	struct lwc_tree_node* parent;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(self, node));

	parent = node->parent;
	if(parent == NULL) {
		self->root = NULL;
		return;
	}

	if(node->prev_sibling == NULL)
		parent->first_child = node->next_sibling;
	else
		node->prev_sibling->next_sibling = node->next_sibling;

	if(node->next_sibling == NULL)
		parent->last_child = node->prev_sibling;
	else
		node->next_sibling->prev_sibling = node->prev_sibling;

	node->parent = NULL;
	node->prev_sibling = NULL;
	node->next_sibling = NULL;
}

struct lwc_tree_node* lwc_tree_get_parent(const struct lwc_tree_node* node) {
	return node->parent;
}

struct lwc_tree_node* lwc_tree_get_first_child(const struct lwc_tree_node* node) {
	return node->first_child;
}

struct lwc_tree_node* lwc_tree_get_last_child(const struct lwc_tree_node* node) {
	return node->last_child;
}

struct lwc_tree_node* lwc_tree_get_prev_sibling(const struct lwc_tree_node* node) {
	return node->prev_sibling;
}

struct lwc_tree_node* lwc_tree_get_next_sibling(const struct lwc_tree_node* node) {
	return node->next_sibling;
}

size_t lwc_tree_get_depth(const struct lwc_tree_node* node) {
	size_t depth = 0;

	while(node->parent != NULL) {
		node = node->parent;
		depth++;
	}

	return depth;
}

bool lwc_tree_is_leaf(const struct lwc_tree_node* node) {
	return node->first_child == NULL;
}

size_t lwc_tree_get_count(const struct lwc_tree* self) {
	struct lwc_tree_node* node;
	size_t count = 0;

	LWC_FOREACH(lwc_tree, self, node) {
		count++;
	}

	return count;
}

bool lwc_tree_is_empty(const struct lwc_tree* self) {
	return self->root == NULL;
}

static struct lwc_tree_node* first_leaf(struct lwc_tree_node* node) {
	while(node->first_child != NULL) {
		node = node->first_child;
	}

	return node;
}

void lwc_tree_get_iter(const struct lwc_tree* self, struct lwc_tree_iter* iter) {
	lwc_tree_get_subtree_iter(self->root, LWC_TREE_PREORDER, iter);
}

void lwc_tree_get_postorder_iter(const struct lwc_tree* self, struct lwc_tree_iter* iter) {
	lwc_tree_get_subtree_iter(self->root, LWC_TREE_POSTORDER, iter);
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
		if(node->next_sibling != NULL)
			return node->next_sibling;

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

	if(iter->order == LWC_TREE_POSTORDER)
		iter->next = next_postorder(node, iter->root);
	else
		iter->next = next_preorder(node, iter->root);

	return node;
}
