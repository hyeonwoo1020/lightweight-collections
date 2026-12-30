/**
 * @file
 * @brief Generates a typed array list for lwc/template.h.
 * @note Dynamic array lists use the shared array storage operations.
 * @see common/dynamic.h
 */
#include "lwc/arraylist.h"
#include "../internal/debug.h"

#include <string.h>

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

/** @brief A list of entries stored in consecutive slots. */
typedef struct LWC_TYPE {
	LWC_ITEM_TYPE* items; /**< Array of entries. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
} LWC_TYPE;

/** @brief Iterator from the first entry to the last. */
typedef struct LWC_NAME(_iter) {
	const LWC_TYPE* self; /**< List being traversed. */
	size_t next; /**< Index of the next entry. */
} LWC_NAME(_iter);

#if LWC_DYNAMIC
#include "common/dynamic.h"
#else
/**
 * @brief Initializes an empty list.
 * @param[out] lwc_self List to initialize.
 * @param[in] lwc_items Storage for capacity entries.
 * @param[in] lwc_capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the list.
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
 * @brief Empties the list.
 * @param[in,out] lwc_self List to clear.
 * @note Leaves the array untouched. Unused slots may contain stale values.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_self->count = 0;
}

/**
 * @brief Inserts an item at a position in the list.
 * @param[in,out] lwc_self List to update.
 * @param[in] lwc_index Zero-based insertion position. Use count to append.
 * @param[in] lwc_item Value to store.
 * @return true on success, false for an invalid index or insufficient storage.
 * @note Shifts subsequent entries one slot to the right. Failure preserves the list.
 */
static inline bool LWC_NAME(_insert_at)(LWC_TYPE* lwc_self,
		size_t lwc_index, LWC_ITEM_TYPE lwc_item) {
	if(lwc_index > lwc_self->count)
		return false;

#if LWC_DYNAMIC
	if(!LWC_NAME(_ensure_space)(lwc_self))
		return false;
#else
	if(lwc_self->count == lwc_self->capacity)
		return false;
#endif

	if(lwc_index < lwc_self->count) {
		memmove(&lwc_self->items[lwc_index + 1], &lwc_self->items[lwc_index],
				(lwc_self->count - lwc_index) * sizeof(*lwc_self->items));
	}

	lwc_self->items[lwc_index] = lwc_item;
	lwc_self->count++;
	return true;
}

/**
 * @brief Prepends an item to the list.
 * @param[in,out] lwc_self List to update.
 * @param[in] lwc_item Value to store.
 * @return true on success, false if the list is full and cannot grow.
 * @note Failure leaves the list and its entries unchanged.
 */
static inline bool LWC_NAME(_add_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_item) {
	return LWC_NAME(_insert_at)(lwc_self, 0, lwc_item);
}

/**
 * @brief Appends an item to the list.
 * @param[in,out] lwc_self List to update.
 * @param[in] lwc_item Value to store.
 * @return true on success, false if the list is full and cannot grow.
 * @note Failure leaves the list and its entries unchanged.
 */
static inline bool LWC_NAME(_add_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_item) {
	return LWC_NAME(_insert_at)(lwc_self, lwc_self->count, lwc_item);
}

/**
 * @brief Removes an entry and preserves the order of the remaining entries.
 * @param[in,out] lwc_self List to update.
 * @param[in] lwc_index Zero-based position to remove.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the index is out of range.
 * @note Failure leaves the list and output unchanged.
 * @note Shifts subsequent entries one slot to the left.
 */
static inline bool LWC_NAME(_remove_at)(LWC_TYPE* lwc_self, size_t lwc_index,
		LWC_ITEM_TYPE* lwc_out) {
	if(lwc_index >= lwc_self->count)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	if(lwc_out != NULL)
		*lwc_out = lwc_self->items[lwc_index];

	lwc_self->count--;
	if(lwc_index < lwc_self->count) {
		memmove(&lwc_self->items[lwc_index], &lwc_self->items[lwc_index + 1],
				(lwc_self->count - lwc_index) * sizeof(*lwc_self->items));
	}

	return true;
}

/**
 * @brief Removes the first entry.
 * @param[in,out] lwc_self List to update.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the list is empty.
 * @note Failure leaves the list and output unchanged.
 */
static inline bool LWC_NAME(_remove_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	return LWC_NAME(_remove_at)(lwc_self, 0, lwc_out);
}

/**
 * @brief Removes the last entry.
 * @param[in,out] lwc_self List to update.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the list is empty.
 * @note Failure leaves the list and output unchanged.
 */
static inline bool LWC_NAME(_remove_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_self->count == 0)
		return false;

	return LWC_NAME(_remove_at)(lwc_self, lwc_self->count - 1, lwc_out);
}

/**
 * @brief Removes an entry by filling its slot with the last entry.
 * @param[in,out] lwc_self List to update.
 * @param[in] lwc_index Zero-based position to remove.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the index is out of range.
 * @note Failure leaves the list and output unchanged.
 * @note Takes O(1) time and may change the order of the remaining entries.
 */
static inline bool LWC_NAME(_swap_remove_at)(LWC_TYPE* lwc_self, size_t lwc_index,
		LWC_ITEM_TYPE* lwc_out) {
	if(lwc_index >= lwc_self->count)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	if(lwc_out != NULL)
		*lwc_out = lwc_self->items[lwc_index];

	lwc_self->count--;
	if(lwc_index < lwc_self->count)
		lwc_self->items[lwc_index] = lwc_self->items[lwc_self->count];

	return true;
}

/**
 * @brief Gets the first entry without removing it.
 * @param[in] lwc_self List to inspect.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the list is empty or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_get_first)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_out == NULL)
		return false;

	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	*lwc_out = lwc_self->items[0];
	return true;
}

/**
 * @brief Gets the last entry without removing it.
 * @param[in] lwc_self List to inspect.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the list is empty or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_get_last)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_out == NULL)
		return false;

	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	*lwc_out = lwc_self->items[lwc_self->count - 1];
	return true;
}

/**
 * @brief Gets an entry by its position in the list.
 * @param[in] lwc_self List to inspect.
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
	*lwc_out = lwc_self->items[lwc_index];
	return true;
}

/**
 * @brief Replaces an entry at a position in the list.
 * @param[in,out] lwc_self List to update.
 * @param[in] lwc_index Zero-based position to replace.
 * @param[in] lwc_item Value to store.
 * @return true on success, false if index is at least the entry count.
 * @note The count stays the same. Failure preserves the list.
 */
static inline bool LWC_NAME(_set_at)(LWC_TYPE* lwc_self,
		size_t lwc_index, LWC_ITEM_TYPE lwc_item) {
	if(lwc_index >= lwc_self->count)
		return false;

	lwc_self->items[lwc_index] = lwc_item;
	return true;
}

/**
 * @brief Gets the capacity of the list.
 * @param[in] lwc_self List to inspect.
 * @return The number of usable slots.
 */
static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}

/**
 * @brief Counts the entries in the list.
 * @param[in] lwc_self List to inspect.
 * @return The number of occupied slots.
 */
static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->count;
}

/**
 * @brief Checks whether the list is empty.
 * @param[in] lwc_self List to inspect.
 * @return true if the list has no entries, false otherwise.
 */
static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0;
}

/**
 * @brief Checks whether the list is full.
 * @param[in] lwc_self List to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == lwc_self->capacity;
}

/**
 * @brief Initializes an iterator in index order.
 * @param[in] lwc_self List to traverse.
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
 * @note You may write through the returned slot or call set_at and continue
 *       iterating. Insertion, removal and clear invalidate all iterators.
 */
static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	const LWC_TYPE* lwc_self = lwc_iter->self;

	if(lwc_iter->next == lwc_self->count)
		return NULL;

	return &lwc_self->items[lwc_iter->next++];
}

#endif
