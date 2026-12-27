/**
 * @file
 * @brief Generates a typed LIFO stack for lwc/template.h.
 */
#include "lwc/stack.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef struct LWC_TYPE {
	LWC_ITEM_TYPE** items;
	size_t capacity;
	size_t count;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	const LWC_TYPE* self;
	size_t next;
} LWC_NAME(_iter);

static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE** lwc_items, size_t lwc_capacity) {
	if(lwc_items == NULL)
		return false;

	if(lwc_capacity == 0)
		return false;

	lwc_self->items = lwc_items;
	lwc_self->capacity = lwc_capacity;
	lwc_self->count = 0;
	return true;
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_self->count = 0;
}

static inline bool LWC_NAME(_push)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	if(lwc_item == NULL)
		return false;

	if(lwc_self->count == lwc_self->capacity)
		return false;

	lwc_self->items[lwc_self->count] = lwc_item;
	lwc_self->count++;
	return true;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_pop)(LWC_TYPE* lwc_self) {
	LWC_ITEM_TYPE* lwc_item;

	if(lwc_self->count == 0)
		return NULL;

	lwc_self->count--;
	lwc_item = lwc_self->items[lwc_self->count];
	lwc_self->items[lwc_self->count] = NULL;
	return lwc_item;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_top)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0 ? NULL : lwc_self->items[lwc_self->count - 1];
}

static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->count;
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0;
}

static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == lwc_self->capacity;
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_iter->self = lwc_self;
	lwc_iter->next = lwc_self->count;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	if(lwc_iter->next == 0)
		return NULL;

	return lwc_iter->self->items[--lwc_iter->next];
}

#endif
