/**
 * @file
 * @brief Generates a typed double-ended queue for lwc/template.h.
 */
#include "lwc/deque.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef struct LWC_TYPE {
	struct lwc_deque deque;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_deque_iter iter;
} LWC_NAME(_iter);

static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, void** lwc_items, size_t lwc_capacity) {
	return lwc_deque_init(&lwc_self->deque, lwc_items, lwc_capacity);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_deque_clear(&lwc_self->deque);
}

static inline bool LWC_NAME(_push_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return lwc_deque_push_first(&lwc_self->deque, (void*)lwc_item);
}

static inline bool LWC_NAME(_push_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return lwc_deque_push_last(&lwc_self->deque, (void*)lwc_item);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_pop_first)(LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_deque_pop_first(&lwc_self->deque);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_pop_last)(LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_deque_pop_last(&lwc_self->deque);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_deque_get_first(&lwc_self->deque);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_deque_get_last(&lwc_self->deque);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_at)(const LWC_TYPE* lwc_self, size_t lwc_index) {
	return (LWC_ITEM_TYPE*)lwc_deque_get_at(&lwc_self->deque, lwc_index);
}

static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_deque_get_capacity(&lwc_self->deque);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_deque_get_count(&lwc_self->deque);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_deque_is_empty(&lwc_self->deque);
}

static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_deque_is_full(&lwc_self->deque);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_deque_get_iter(&lwc_self->deque, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return (LWC_ITEM_TYPE*)lwc_deque_iter_next(&lwc_iter->iter);
}

#endif
