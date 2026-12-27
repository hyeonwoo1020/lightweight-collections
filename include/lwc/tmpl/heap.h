/**
 * @file
 * @brief Generates a typed intrusive binary heap for lwc/template.h.
 */
#include "lwc/heap.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#define LWC_TMPL_KEY_TYPE(type, member, hash_fn, match_fn, match_value, compare_fn) type
#define LWC_TMPL_KEY_MEMBER(type, member, hash_fn, match_fn, match_value, compare_fn) member
#define LWC_TMPL_COMPARE_FN(type, member, hash_fn, match_fn, match_value, compare_fn) compare_fn

#define LWC_KEY_TYPE LWC_TMPL_APPLY(LWC_TMPL_KEY_TYPE, LWC_OPTIONS)
#define LWC_KEY_MEMBER LWC_TMPL_APPLY(LWC_TMPL_KEY_MEMBER, LWC_OPTIONS)
#define LWC_COMPARE_FN LWC_TMPL_APPLY(LWC_TMPL_COMPARE_FN, LWC_OPTIONS)

typedef struct LWC_TYPE {
	struct lwc_heap heap;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_heap_iter iter;
} LWC_NAME(_iter);

typedef LWC_KEY_TYPE LWC_NAME(_key_type);

static inline LWC_ITEM_TYPE* LWC_NAME(_from_node)(struct lwc_heap_node* lwc_node) {
	void* lwc_item;

	if(lwc_node == NULL)
		return NULL;

	lwc_item = (char*)lwc_node - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER);
	return (LWC_ITEM_TYPE*)lwc_item;
}

static inline int LWC_NAME(_compare_nodes)(const struct lwc_heap_node* lwc_a,
		const struct lwc_heap_node* lwc_b) {
	const void* lwc_left = (const char*)lwc_a - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER);
	const void* lwc_right = (const char*)lwc_b - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER);
	const LWC_NAME(_key_type)* lwc_key_a = &((const LWC_ITEM_TYPE*)lwc_left)->LWC_KEY_MEMBER;
	const LWC_NAME(_key_type)* lwc_key_b = &((const LWC_ITEM_TYPE*)lwc_right)->LWC_KEY_MEMBER;

	return LWC_COMPARE_FN(*lwc_key_a, *lwc_key_b);
}

static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self,
		struct lwc_heap_node** lwc_nodes, size_t lwc_capacity) {
	return lwc_heap_init(&lwc_self->heap, lwc_nodes, lwc_capacity);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_heap_clear(&lwc_self->heap);
}

static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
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

#undef LWC_COMPARE_FN
#undef LWC_KEY_MEMBER
#undef LWC_KEY_TYPE
#undef LWC_TMPL_COMPARE_FN
#undef LWC_TMPL_KEY_MEMBER
#undef LWC_TMPL_KEY_TYPE

#endif
