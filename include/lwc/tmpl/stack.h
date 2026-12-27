/**
 * @file
 * @brief Generates a typed LIFO stack for lwc/template.h.
 */
#include "lwc/stack.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef struct LWC_TYPE {
	struct lwc_stack stack;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_stack_iter iter;
} LWC_NAME(_iter);

static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, void** lwc_items, size_t lwc_capacity) {
	return lwc_stack_init(&lwc_self->stack, lwc_items, lwc_capacity);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_stack_clear(&lwc_self->stack);
}

static inline bool LWC_NAME(_push)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	return lwc_stack_push(&lwc_self->stack, (void*)lwc_item);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_pop)(LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_stack_pop(&lwc_self->stack);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_top)(const LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_stack_get_top(&lwc_self->stack);
}

static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_stack_get_capacity(&lwc_self->stack);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_stack_get_count(&lwc_self->stack);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_stack_is_empty(&lwc_self->stack);
}

static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_stack_is_full(&lwc_self->stack);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_stack_get_iter(&lwc_self->stack, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return (LWC_ITEM_TYPE*)lwc_stack_iter_next(&lwc_iter->iter);
}

#endif
