/**
 * @file
 * @brief Generates a typed array list for lwc/template.h.
 */
#include "lwc/arraylist.h"

#include <string.h>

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

static inline bool LWC_NAME(_insert_at)(LWC_TYPE* lwc_self,
		size_t lwc_index, LWC_ITEM_TYPE* lwc_item) {
	if(lwc_item == NULL)
		return false;

	if(lwc_index > lwc_self->count)
		return false;

	if(lwc_self->count == lwc_self->capacity)
		return false;

	if(lwc_index < lwc_self->count) {
		memmove(&lwc_self->items[lwc_index + 1], &lwc_self->items[lwc_index],
				(lwc_self->count - lwc_index) * sizeof(*lwc_self->items));
	}

	lwc_self->items[lwc_index] = lwc_item;
	lwc_self->count++;
	return true;
}

static inline bool LWC_NAME(_add_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_insert_at)(lwc_self, 0, lwc_item);
}

static inline bool LWC_NAME(_add_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_insert_at)(lwc_self, lwc_self->count, lwc_item);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_at)(LWC_TYPE* lwc_self, size_t lwc_index) {
	LWC_ITEM_TYPE* lwc_item;

	if(lwc_index >= lwc_self->count)
		return NULL;

	lwc_item = lwc_self->items[lwc_index];
	lwc_self->count--;
	if(lwc_index < lwc_self->count) {
		memmove(&lwc_self->items[lwc_index], &lwc_self->items[lwc_index + 1],
				(lwc_self->count - lwc_index) * sizeof(*lwc_self->items));
	}

	lwc_self->items[lwc_self->count] = NULL;
	return lwc_item;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_first)(LWC_TYPE* lwc_self) {
	return LWC_NAME(_remove_at)(lwc_self, 0);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_last)(LWC_TYPE* lwc_self) {
	if(lwc_self->count == 0)
		return NULL;

	return LWC_NAME(_remove_at)(lwc_self, lwc_self->count - 1);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_swap_remove_at)(LWC_TYPE* lwc_self, size_t lwc_index) {
	LWC_ITEM_TYPE* lwc_item;

	if(lwc_index >= lwc_self->count)
		return NULL;

	lwc_item = lwc_self->items[lwc_index];
	lwc_self->count--;
	lwc_self->items[lwc_index] = lwc_self->items[lwc_self->count];
	lwc_self->items[lwc_self->count] = NULL;
	return lwc_item;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0 ? NULL : lwc_self->items[0];
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0 ? NULL : lwc_self->items[lwc_self->count - 1];
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_at)(const LWC_TYPE* lwc_self, size_t lwc_index) {
	return lwc_index >= lwc_self->count ? NULL : lwc_self->items[lwc_index];
}

static inline bool LWC_NAME(_set_at)(LWC_TYPE* lwc_self,
		size_t lwc_index, LWC_ITEM_TYPE* lwc_item) {
	if(lwc_item == NULL)
		return false;

	if(lwc_index >= lwc_self->count)
		return false;

	lwc_self->items[lwc_index] = lwc_item;
	return true;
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
	lwc_iter->next = 0;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	const LWC_TYPE* lwc_self = lwc_iter->self;

	if(lwc_iter->next == lwc_self->count)
		return NULL;

	return lwc_self->items[lwc_iter->next++];
}

#endif
