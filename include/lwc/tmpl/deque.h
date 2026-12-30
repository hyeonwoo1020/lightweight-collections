/**
 * @file
 * @brief Generates a typed double-ended queue for lwc/template.h.
 * @note Shares the circular array implementation with the queue.
 * @see common/circular.h
 */
#include "lwc/deque.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#define LWC_TMPL_PUSH_BACK LWC_NAME(_push_last)
#define LWC_TMPL_POP_FRONT LWC_NAME(_pop_first)
#include "common/circular.h"
#undef LWC_TMPL_POP_FRONT
#undef LWC_TMPL_PUSH_BACK

/**
 * @brief Prepends an item to the deque.
 * @param[in,out] lwc_self Deque to update.
 * @param[in] lwc_item Value to store.
 * @return true on success, false if the deque is full and cannot grow.
 * @note Failure leaves the deque and its entries unchanged.
 */
static inline bool LWC_NAME(_push_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_item) {
#if LWC_DYNAMIC
	if(!LWC_NAME(_ensure_space)(lwc_self))
		return false;
#else
	if(lwc_self->count == lwc_self->capacity)
		return false;
#endif

	lwc_self->head = lwc_circular_prev(lwc_self->head, lwc_self->capacity);
	lwc_self->items[lwc_self->head] = lwc_item;
	lwc_self->count++;
	return true;
}

/**
 * @brief Removes the last entry.
 * @param[in,out] lwc_self Deque to update.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the deque is empty.
 * @note Failure leaves the deque and output unchanged.
 */
static inline bool LWC_NAME(_pop_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	lwc_self->count--;
	if(lwc_out != NULL)
		*lwc_out = lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_self->count)];

	return true;
}

/**
 * @brief Gets an entry by its position in the deque.
 * @param[in] lwc_self Deque to inspect.
 * @param[in] lwc_index Zero-based offset from the front.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the index is out of range or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_get_at)(const LWC_TYPE* lwc_self, size_t lwc_index,
		LWC_ITEM_TYPE* lwc_out) {
	if(lwc_out == NULL)
		return false;

	if(lwc_index >= lwc_self->count)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	*lwc_out = lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_index)];
	return true;
}

#endif
