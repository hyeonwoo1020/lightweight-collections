/**
 * @file
 * @brief Generates a typed intrusive AVL tree for lwc/template.h.
 */
#include "lwc/avltree.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#elif !LWC_TMPL_IS_TUPLE(LWC_TMPL_ORDER_OPS)
#if LWC_TMPL_CAN_TRACE_KEY
#define LWC_TMPL_COLLECTION LWC_AVLTREE
#include "../internal/key_error.h"
#undef LWC_TMPL_COLLECTION
#else
#error "LWC_AVLTREE requires an ordered key. Use a built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM."
#endif
#else

typedef struct LWC_TYPE {
	struct lwc_avltree tree;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_avltree_iter iter;
} LWC_NAME(_iter);

#include "../internal/key_begin.h"

#define LWC_TMPL_NODE_TYPE struct lwc_avltree_node
#define LWC_TMPL_TREE_INSERT lwc_avltree_insert
#include "../internal/from_node.h"
#include "../internal/algorithm.h"
#undef LWC_TMPL_TREE_INSERT
#undef LWC_TMPL_NODE_TYPE

#include "../internal/key_end.h"

static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	lwc_avltree_init(&lwc_self->tree);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_avltree_clear(&lwc_self->tree);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_avltree_remove(&lwc_self->tree, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_avltree_get_first(&lwc_self->tree));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_avltree_get_last(&lwc_self->tree));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_next)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_avltree_get_next(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_avltree_get_prev(&lwc_item->LWC_NODE_MEMBER));
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_avltree_get_count(&lwc_self->tree);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_avltree_is_empty(&lwc_self->tree);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_avltree_get_iter(&lwc_self->tree, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_avltree_iter_next(&lwc_iter->iter));
}

#endif
