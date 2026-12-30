/**
 * @file
 * @brief Generates a typed intrusive binary heap for lwc/template.h.
 * @note Uses shared helpers for node conversion and dynamic growth of the node pointer array.
 * @see common/from_node.h, common/dynamic.h
 */
#include "lwc/heap.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#elif !LWC_TMPL_IS_TUPLE(LWC_TMPL_ORDER_OPS)
#if LWC_TMPL_CAN_TRACE_KEY
#define LWC_TMPL_COLLECTION LWC_HEAP
#include "../internal/key_error.h"
#undef LWC_TMPL_COLLECTION
#elif LWC_DYNAMIC
#error "LWC_HEAP_DYNAMIC requires an ordered key. Use a built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM."
#else
#error "LWC_HEAP requires an ordered key. Use a built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM."
#endif
#else

typedef struct LWC_TYPE {
	struct lwc_heap heap;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_heap_iter iter;
} LWC_NAME(_iter);

#include "../internal/key_begin.h"

#define LWC_TMPL_NODE_TYPE struct lwc_heap_node
#include "common/from_node.h"
#undef LWC_TMPL_NODE_TYPE

static inline int LWC_NAME(_compare_nodes)(const struct lwc_heap_node* lwc_a,
		const struct lwc_heap_node* lwc_b) {
	const void* lwc_left = LWC_TMPL_ITEM_ADDRESS((const char*)lwc_a);
	const void* lwc_right = LWC_TMPL_ITEM_ADDRESS((const char*)lwc_b);
	const LWC_NAME(_key_type)* lwc_key_a = &((const LWC_ITEM_TYPE*)lwc_left)->LWC_KEY_MEMBER;
	const LWC_NAME(_key_type)* lwc_key_b = &((const LWC_ITEM_TYPE*)lwc_right)->LWC_KEY_MEMBER;

	return LWC_COMPARE_FN(*lwc_key_a, *lwc_key_b);
}

#if LWC_DYNAMIC
#define LWC_TMPL_HEAP
#include "common/dynamic.h"
#undef LWC_TMPL_HEAP
#else
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self,
		struct lwc_heap_node** lwc_nodes, size_t lwc_capacity) {
	return lwc_heap_init(&lwc_self->heap, lwc_nodes, lwc_capacity);
}
#endif

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_heap_clear(&lwc_self->heap);
}

static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
#if LWC_DYNAMIC
	if(!LWC_NAME(_ensure_space)(lwc_self))
		return false;

#endif
	return lwc_heap_insert(&lwc_self->heap, &lwc_item->LWC_NODE_MEMBER, LWC_NAME(_compare_nodes));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_top)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_heap_get_top(&lwc_self->heap));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_pop)(LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_heap_pop(&lwc_self->heap, LWC_NAME(_compare_nodes)));
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_heap_remove(&lwc_self->heap, &lwc_item->LWC_NODE_MEMBER, LWC_NAME(_compare_nodes));
}

static inline void LWC_NAME(_update)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_heap_update(&lwc_self->heap, &lwc_item->LWC_NODE_MEMBER, LWC_NAME(_compare_nodes));
}

static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_heap_get_capacity(&lwc_self->heap);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_heap_get_count(&lwc_self->heap);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_heap_is_empty(&lwc_self->heap);
}

static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_heap_is_full(&lwc_self->heap);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_heap_get_iter(&lwc_self->heap, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_heap_iter_next(&lwc_iter->iter));
}

#include "../internal/key_end.h"

#endif
