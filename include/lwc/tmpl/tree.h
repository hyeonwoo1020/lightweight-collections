/**
 * @file
 * @brief Generates a typed intrusive N-ary tree for lwc/template.h.
 */
#include "lwc/tree.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef struct LWC_TYPE {
	struct lwc_tree tree;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_tree_iter iter;
} LWC_NAME(_iter);

static inline LWC_ITEM_TYPE* LWC_NAME(_from_node)(struct lwc_tree_node* lwc_node) {
	void* lwc_item;

	if(lwc_node == NULL)
		return NULL;

	lwc_item = (char*)lwc_node - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER);
	return (LWC_ITEM_TYPE*)lwc_item;
}

static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	lwc_tree_init(&lwc_self->tree);
}

static inline void LWC_NAME(_init_node)(LWC_ITEM_TYPE* lwc_item) {
	lwc_tree_init_node(&lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_tree_clear(&lwc_self->tree);
}

static inline bool LWC_NAME(_set_root)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_set_root(&lwc_self->tree, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_root)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_tree_get_root(&lwc_self->tree));
}

static inline bool LWC_NAME(_add_first_child)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_parent, LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_add_first_child(&lwc_self->tree,
			&lwc_parent->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_add_last_child)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_parent, LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_add_last_child(&lwc_self->tree,
			&lwc_parent->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_insert_before)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_insert_before(&lwc_self->tree,
			&lwc_position->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_insert_after)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_insert_after(&lwc_self->tree,
			&lwc_position->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_detach)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_tree_detach(&lwc_self->tree, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_parent)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_tree_get_parent(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first_child)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_tree_get_first_child(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last_child)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_tree_get_last_child(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev_sibling)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_tree_get_prev_sibling(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_next_sibling)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_tree_get_next_sibling(&lwc_item->LWC_NODE_MEMBER));
}

static inline size_t LWC_NAME(_get_depth)(const LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_get_depth(&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_is_leaf)(const LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_is_leaf(&lwc_item->LWC_NODE_MEMBER);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_tree_get_count(&lwc_self->tree);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_tree_is_empty(&lwc_self->tree);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_tree_get_iter(&lwc_self->tree, &lwc_iter->iter);
}

static inline void LWC_NAME(_get_postorder_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_tree_get_postorder_iter(&lwc_self->tree, &lwc_iter->iter);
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
