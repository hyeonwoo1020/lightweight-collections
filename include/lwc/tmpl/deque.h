/**
 * @file
 * @brief Generates a typed double-ended queue for lwc/template.h.
 */
#include "lwc/deque.h"
#include "../internal/circular.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

/** @brief A double-ended queue backed by a circular array. */
typedef struct LWC_TYPE {
	LWC_ITEM_TYPE* items; /**< Array of entries. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
	size_t head; /**< Index of the first entry when nonempty. */
} LWC_TYPE;

/** @brief Iterator from the first entry to the last. */
typedef struct LWC_NAME(_iter) {
	const LWC_TYPE* self; /**< Deque being traversed. */
	size_t next; /**< Offset from the head of the deque. */
} LWC_NAME(_iter);

static inline size_t LWC_NAME(_slot)(const LWC_TYPE* lwc_self, size_t lwc_offset) {
	return lwc_circular_slot(lwc_self->head, lwc_self->capacity, lwc_offset);
}

#if LWC_DYNAMIC
#define LWC_TMPL_CIRCULAR
#include "../internal/dynamic.h"
#undef LWC_TMPL_CIRCULAR
#else
/**
 * @brief Initializes an empty deque.
 * @param[out] lwc_self Deque to initialize.
 * @param[in] lwc_items Storage for capacity entries.
 * @param[in] lwc_capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the deque.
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
 * @brief Empties the deque.
 * @param[in,out] lwc_self Deque to clear.
 * @note Leaves the array untouched. Unused slots may contain stale values.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_self->count = 0;
	lwc_self->head = 0;
}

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
 * @brief Appends an item to the deque.
 * @param[in,out] lwc_self Deque to update.
 * @param[in] lwc_item Value to store.
 * @return true on success, false if the deque is full and cannot grow.
 * @note Failure leaves the deque and its entries unchanged.
 */
static inline bool LWC_NAME(_push_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_item) {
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
 * @brief Removes the first entry.
 * @param[in,out] lwc_self Deque to update.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the deque is empty.
 * @note Failure leaves the deque and output unchanged.
 */
static inline bool LWC_NAME(_pop_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_self->count == 0)
		return false;

	if(lwc_out != NULL)
		*lwc_out = lwc_self->items[lwc_self->head];

	lwc_self->head = LWC_NAME(_slot)(lwc_self, 1);
	lwc_self->count--;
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

	lwc_self->count--;
	if(lwc_out != NULL)
		*lwc_out = lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_self->count)];

	return true;
}

/**
 * @brief Gets the first entry without removing it.
 * @param[in] lwc_self Deque to inspect.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the deque is empty or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_get_first)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_out == NULL)
		return false;

	if(lwc_self->count == 0)
		return false;

	*lwc_out = lwc_self->items[lwc_self->head];
	return true;
}

/**
 * @brief Gets the last entry without removing it.
 * @param[in] lwc_self Deque to inspect.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the deque is empty or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_get_last)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_out == NULL)
		return false;

	if(lwc_self->count == 0)
		return false;

	*lwc_out = lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_self->count - 1)];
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

	*lwc_out = lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_index)];
	return true;
}

/**
 * @brief Gets the capacity of the deque.
 * @param[in] lwc_self Deque to inspect.
 * @return The number of usable slots.
 */
static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}

/**
 * @brief Counts the entries in the deque.
 * @param[in] lwc_self Deque to inspect.
 * @return The number of occupied slots.
 */
static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->count;
}

/**
 * @brief Checks whether the deque is empty.
 * @param[in] lwc_self Deque to inspect.
 * @return true if the deque has no entries, false otherwise.
 */
static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0;
}

/**
 * @brief Checks whether the deque is full.
 * @param[in] lwc_self Deque to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == lwc_self->capacity;
}

/**
 * @brief Initializes an iterator from front to back.
 * @param[in] lwc_self Deque to traverse.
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
 * @note Any change to the deque invalidates its iterators.
 */
static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	const LWC_TYPE* lwc_self = lwc_iter->self;

	if(lwc_iter->next == lwc_self->count)
		return NULL;

	return &lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_iter->next++)];
}

#endif
