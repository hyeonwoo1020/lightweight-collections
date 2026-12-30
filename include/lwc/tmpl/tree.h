/**
 * @file
 * @brief Generates a typed intrusive N-ary tree for lwc/template.h.
 * @note Uses the shared conversion from an embedded node to its item.
 * @see common/from_node.h
 */
#include "../internal/tree.h"
#include "../internal/debug.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef struct LWC_TYPE {
	struct lwc_tree_node* root;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_tree_iter iter;
} LWC_NAME(_iter);

#define LWC_TMPL_NODE_TYPE struct lwc_tree_node
#include "common/from_node.h"
#undef LWC_TMPL_NODE_TYPE

static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	lwc_self->root = NULL;
}

static inline void LWC_NAME(_init_node)(LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_item->LWC_NODE_MEMBER;

	lwc_node->parent = NULL;
	lwc_node->first_child = NULL;
	lwc_node->last_child = NULL;
	lwc_node->prev_sibling = NULL;
	lwc_node->next_sibling = NULL;
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	LWC_NAME(_init)(lwc_self);
}

static inline bool LWC_NAME(_set_root)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	if(lwc_self->root != NULL)
		return false;

	LWC_DEBUG_ASSERT(lwc_item != NULL);
	if(lwc_item->LWC_NODE_MEMBER.parent != NULL)
		return false;

	lwc_self->root = &lwc_item->LWC_NODE_MEMBER;
	return true;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_root)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_self->root);
}

static inline bool LWC_NAME(_add_first_child)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_parent, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_parent->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(lwc_self->root, lwc_node));
	return lwc_tree_link_child(lwc_self->root, lwc_node, NULL, lwc_node->first_child,
			&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_add_last_child)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_parent, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_parent->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(lwc_self->root, lwc_node));
	return lwc_tree_link_child(lwc_self->root, lwc_node, lwc_node->last_child, NULL,
			&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_insert_before)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_position->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(lwc_self->root, lwc_node));
	return lwc_tree_link_child(lwc_self->root, lwc_node->parent, lwc_node->prev_sibling, lwc_node,
			&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_insert_after)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_position->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(lwc_self->root, lwc_node));
	return lwc_tree_link_child(lwc_self->root, lwc_node->parent, lwc_node, lwc_node->next_sibling,
			&lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_detach)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_tree_detach(&lwc_self->root, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_parent)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.parent);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first_child)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.first_child);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last_child)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.last_child);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev_sibling)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.prev_sibling);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_next_sibling)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.next_sibling);
}

static inline size_t LWC_NAME(_get_depth)(const LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_get_depth(&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_is_leaf)(const LWC_ITEM_TYPE* lwc_item) {
	return lwc_item->LWC_NODE_MEMBER.first_child == NULL;
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_tree_get_count(lwc_self->root);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->root == NULL;
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_tree_get_subtree_iter(lwc_self->root, LWC_TREE_PREORDER, &lwc_iter->iter);
}

static inline void LWC_NAME(_get_postorder_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_tree_get_subtree_iter(lwc_self->root, LWC_TREE_POSTORDER, &lwc_iter->iter);
}

static inline void LWC_NAME(_get_subtree_iter)(LWC_ITEM_TYPE* lwc_root, enum lwc_tree_order lwc_order,
		LWC_NAME(_iter)* lwc_iter) {
	lwc_tree_get_subtree_iter(lwc_root == NULL ? NULL : &lwc_root->LWC_NODE_MEMBER,
			lwc_order, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_tree_iter_next(&lwc_iter->iter));
}

#endif
