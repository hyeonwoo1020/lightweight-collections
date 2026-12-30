#ifndef LWC_INTERNAL_CIRCULAR_H
#define LWC_INTERNAL_CIRCULAR_H

#include "../../internal/debug.h"

#include <stdbool.h>
#include <stddef.h>

/* For head < capacity and offset <= capacity, wrap without overflowing head + offset. */
static inline size_t lwc_circular_slot(size_t head, size_t capacity, size_t offset) {
	size_t remaining = capacity - head;

	if(offset >= remaining)
		return offset - remaining;

	return head + offset;
}

static inline size_t lwc_circular_prev(size_t head, size_t capacity) {
	return head == 0 ? capacity - 1 : head - 1;
}

#endif /* LWC_INTERNAL_CIRCULAR_H */

/* Outside the guard so each queue or deque generates its own type and functions. */
#if defined(LWC_TMPL_PUSH_BACK) && defined(LWC_TMPL_POP_FRONT)

/** @brief A circular array backing a queue or deque. */
typedef struct LWC_TYPE {
	LWC_ITEM_TYPE* items; /**< Array of entries. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
	size_t head; /**< Index of the first entry when nonempty. */
} LWC_TYPE;

/** @brief Iterator from the first entry to the last. */
typedef struct LWC_NAME(_iter) {
	const LWC_TYPE* self; /**< Collection being traversed. */
	size_t next; /**< Offset from the head of the collection. */
} LWC_NAME(_iter);

static inline size_t LWC_NAME(_slot)(const LWC_TYPE* lwc_self, size_t lwc_offset) {
	return lwc_circular_slot(lwc_self->head, lwc_self->capacity, lwc_offset);
}

#if LWC_DYNAMIC
#define LWC_TMPL_CIRCULAR
#include "dynamic.h"
#undef LWC_TMPL_CIRCULAR
#else
/**
 * @brief Initializes an empty collection.
 * @param[out] lwc_self Collection to initialize.
 * @param[in] lwc_items Storage for capacity entries.
 * @param[in] lwc_capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the collection.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_items, size_t lwc_capacity) {
	if(lwc_items == NULL)
		return false;

	if(lwc_capacity == 0)
		return false;

	lwc_self->items = lwc_items;
	lwc_self->capacity = lwc_capacity;
	lwc_self->count = 0;
	lwc_self->head = 0;
	return true;
}
#endif

/**
 * @brief Empties the collection.
 * @param[in,out] lwc_self Collection to clear.
 * @note Leaves the array untouched. Unused slots may contain stale values.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_self->count = 0;
	lwc_self->head = 0;
}

/**
 * @brief Appends an item at the back.
 * @param[in,out] lwc_self Collection to update.
 * @param[in] lwc_item Value to store.
 * @return true on success, false if the collection is full and cannot grow.
 * @note Failure leaves the collection and its entries unchanged.
 */
static inline bool LWC_TMPL_PUSH_BACK(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_item) {
#if LWC_DYNAMIC
	if(!LWC_NAME(_ensure_space)(lwc_self))
		return false;
#else
	if(lwc_self->count == lwc_self->capacity)
		return false;
#endif

	lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_self->count)] = lwc_item;
	lwc_self->count++;
	return true;
}

/**
 * @brief Removes the entry at the front.
 * @param[in,out] lwc_self Collection to update.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the collection is empty.
 * @note Failure leaves the collection and output unchanged.
 */
static inline bool LWC_TMPL_POP_FRONT(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	if(lwc_out != NULL)
		*lwc_out = lwc_self->items[lwc_self->head];

	lwc_self->head = LWC_NAME(_slot)(lwc_self, 1);
	lwc_self->count--;
	return true;
}

/**
 * @brief Gets the first entry without removing it.
 * @param[in] lwc_self Collection to inspect.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the collection is empty or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_get_first)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_out == NULL)
		return false;

	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	*lwc_out = lwc_self->items[lwc_self->head];
	return true;
}

/**
 * @brief Gets the last entry without removing it.
 * @param[in] lwc_self Collection to inspect.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the collection is empty or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_get_last)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_out == NULL)
		return false;

	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	*lwc_out = lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_self->count - 1)];
	return true;
}

/**
 * @brief Gets the capacity of the collection.
 * @param[in] lwc_self Collection to inspect.
 * @return The number of usable slots.
 */
static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}

/**
 * @brief Counts the entries in the collection.
 * @param[in] lwc_self Collection to inspect.
 * @return The number of occupied slots.
 */
static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->count;
}

/**
 * @brief Checks whether the collection is empty.
 * @param[in] lwc_self Collection to inspect.
 * @return true if the collection has no entries, false otherwise.
 */
static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0;
}

/**
 * @brief Checks whether the collection is full.
 * @param[in] lwc_self Collection to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == lwc_self->capacity;
}

/**
 * @brief Initializes an iterator from front to back.
 * @param[in] lwc_self Collection to traverse.
 * @param[out] lwc_iter Iterator to initialize.
 */
static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_iter->self = lwc_self;
	lwc_iter->next = 0;
}

/**
 * @brief Returns the next entry and advances the iterator.
 * @param[in,out] lwc_iter Iterator initialized by the generated get_iter function.
 * @return The next slot address or NULL when exhausted.
 * @note You may write through the returned slot and continue iterating.
 *       Insertion, removal and clear invalidate all iterators.
 */
static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	const LWC_TYPE* lwc_self = lwc_iter->self;

	if(lwc_iter->next == lwc_self->count)
		return NULL;

	return &lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_iter->next++)];
}

#endif
