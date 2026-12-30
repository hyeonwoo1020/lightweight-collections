/**
 * @file
 * @brief Generates a typed LIFO stack for lwc/template.h.
 * @note Dynamic stacks use the shared array storage operations.
 * @see common/dynamic.h
 */
#include "lwc/stack.h"
#include "../internal/debug.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

/** @brief A LIFO stack backed by an array. */
typedef struct LWC_TYPE {
	LWC_ITEM_TYPE* items; /**< Entries from bottom to top in the first count slots. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
} LWC_TYPE;

/** @brief Iterator from the top of the stack to the bottom. */
typedef struct LWC_NAME(_iter) {
	const LWC_TYPE* self; /**< Stack being traversed. */
	size_t next; /**< Number of entries left to visit. */
} LWC_NAME(_iter);

#if LWC_DYNAMIC
#include "common/dynamic.h"
#else
/**
 * @brief Initializes an empty stack.
 * @param[out] lwc_self Stack to initialize.
 * @param[in] lwc_items Storage for capacity entries.
 * @param[in] lwc_capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the stack.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_items, size_t lwc_capacity) {
	if(lwc_items == NULL)
		return false;

	if(lwc_capacity == 0)
		return false;

	lwc_self->items = lwc_items;
	lwc_self->capacity = lwc_capacity;
	lwc_self->count = 0;
	return true;
}
#endif

/**
 * @brief Empties the stack.
 * @param[in,out] lwc_self Stack to clear.
 * @note Leaves the array untouched. Unused slots may contain stale values.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_self->count = 0;
}

/**
 * @brief Pushes an item onto the stack.
 * @param[in,out] lwc_self Stack to update.
 * @param[in] lwc_item Value to store.
 * @return true on success, false if the stack is full and cannot grow.
 * @note Failure leaves the stack and its entries unchanged.
 */
static inline bool LWC_NAME(_push)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_item) {
#if LWC_DYNAMIC
	if(!LWC_NAME(_ensure_space)(lwc_self))
		return false;
#else
	if(lwc_self->count == lwc_self->capacity)
		return false;
#endif

	lwc_self->items[lwc_self->count] = lwc_item;
	lwc_self->count++;
	return true;
}

/**
 * @brief Removes the top entry.
 * @param[in,out] lwc_self Stack to update.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the stack is empty.
 * @note Failure leaves the stack and output unchanged.
 */
static inline bool LWC_NAME(_pop)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	lwc_self->count--;
	if(lwc_out != NULL)
		*lwc_out = lwc_self->items[lwc_self->count];

	return true;
}

/**
 * @brief Gets the top entry without removing it.
 * @param[in] lwc_self Stack to inspect.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the stack is empty or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_get_top)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_out == NULL)
		return false;

	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	*lwc_out = lwc_self->items[lwc_self->count - 1];
	return true;
}

/**
 * @brief Gets the capacity of the stack.
 * @param[in] lwc_self Stack to inspect.
 * @return The number of usable slots.
 */
static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}

/**
 * @brief Counts the entries in the stack.
 * @param[in] lwc_self Stack to inspect.
 * @return The number of occupied slots.
 */
static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->count;
}

/**
 * @brief Checks whether the stack is empty.
 * @param[in] lwc_self Stack to inspect.
 * @return true if the stack has no entries, false otherwise.
 */
static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0;
}

/**
 * @brief Checks whether the stack is full.
 * @param[in] lwc_self Stack to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == lwc_self->capacity;
}

/**
 * @brief Initializes an iterator in LIFO order.
 * @param[in] lwc_self Stack to traverse.
 * @param[out] lwc_iter Iterator to initialize.
 */
static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_iter->self = lwc_self;
	lwc_iter->next = lwc_self->count;
}

/**
 * @brief Returns the next entry and advances the iterator.
 * @param[in,out] lwc_iter Iterator initialized by the generated get_iter function.
 * @return The next slot address or NULL when exhausted.
 * @note You may write through the returned slot and continue iterating.
 *       Successful pushes and pops invalidate all iterators, as does clear.
 */
static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	if(lwc_iter->next == 0)
		return NULL;

	return &lwc_iter->self->items[--lwc_iter->next];
}

#endif
