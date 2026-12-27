/**
 * @file
 * @brief Generates a typed ring buffer for lwc/template.h.
 */
#include "lwc/ringbuffer.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef struct LWC_TYPE {
	struct lwc_ringbuffer buffer;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_ringbuffer_iter iter;
} LWC_NAME(_iter);

static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, void** lwc_items, size_t lwc_capacity) {
	return lwc_ringbuffer_init(&lwc_self->buffer, lwc_items, lwc_capacity);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_ringbuffer_clear(&lwc_self->buffer);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_push)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return (LWC_ITEM_TYPE*)lwc_ringbuffer_push(&lwc_self->buffer, (void*)lwc_item);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_pop)(LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_ringbuffer_pop(&lwc_self->buffer);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_ringbuffer_get_first(&lwc_self->buffer);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_ringbuffer_get_last(&lwc_self->buffer);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_at)(const LWC_TYPE* lwc_self, size_t lwc_index) {
	return (LWC_ITEM_TYPE*)lwc_ringbuffer_get_at(&lwc_self->buffer, lwc_index);
}

static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_ringbuffer_get_capacity(&lwc_self->buffer);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_ringbuffer_get_count(&lwc_self->buffer);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_ringbuffer_is_empty(&lwc_self->buffer);
}

static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_ringbuffer_is_full(&lwc_self->buffer);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_ringbuffer_get_iter(&lwc_self->buffer, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return (LWC_ITEM_TYPE*)lwc_ringbuffer_iter_next(&lwc_iter->iter);
}

#endif
