/**
 * @file
 * @brief Generates a typed array list for lwc/template.h.
 */
#include "lwc/arraylist.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef struct LWC_TYPE {
	struct lwc_arraylist list;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_arraylist_iter iter;
} LWC_NAME(_iter);

static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, void** lwc_items, size_t lwc_capacity) {
	return lwc_arraylist_init(&lwc_self->list, lwc_items, lwc_capacity);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_arraylist_clear(&lwc_self->list);
}

static inline bool LWC_NAME(_insert_at)(LWC_TYPE* lwc_self,
		size_t lwc_index, LWC_ITEM_TYPE* lwc_item) {
	return lwc_arraylist_insert_at(&lwc_self->list, lwc_index, (void*)lwc_item);
}

static inline bool LWC_NAME(_add_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return lwc_arraylist_add_first(&lwc_self->list, (void*)lwc_item);
}

static inline bool LWC_NAME(_add_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return lwc_arraylist_add_last(&lwc_self->list, (void*)lwc_item);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_at)(LWC_TYPE* lwc_self, size_t lwc_index) {
	return (LWC_ITEM_TYPE*)lwc_arraylist_remove_at(&lwc_self->list, lwc_index);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_first)(LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_arraylist_remove_first(&lwc_self->list);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_last)(LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_arraylist_remove_last(&lwc_self->list);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_swap_remove_at)(LWC_TYPE* lwc_self, size_t lwc_index) {
	return (LWC_ITEM_TYPE*)lwc_arraylist_swap_remove_at(&lwc_self->list, lwc_index);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_arraylist_get_first(&lwc_self->list);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_arraylist_get_last(&lwc_self->list);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_at)(const LWC_TYPE* lwc_self, size_t lwc_index) {
	return (LWC_ITEM_TYPE*)lwc_arraylist_get_at(&lwc_self->list, lwc_index);
}

static inline bool LWC_NAME(_set_at)(LWC_TYPE* lwc_self,
		size_t lwc_index, LWC_ITEM_TYPE* lwc_item) {
	return lwc_arraylist_set_at(&lwc_self->list, lwc_index, (void*)lwc_item);
}

static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_arraylist_get_capacity(&lwc_self->list);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_arraylist_get_count(&lwc_self->list);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_arraylist_is_empty(&lwc_self->list);
}

static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_arraylist_is_full(&lwc_self->list);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_arraylist_get_iter(&lwc_self->list, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return (LWC_ITEM_TYPE*)lwc_arraylist_iter_next(&lwc_iter->iter);
}

#endif
