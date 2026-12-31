/**
 * @file
 * @brief Array list with fixed or automatically growing storage.
 *
 * @note The caller supplies the array for LWC_ARRAYLIST.
 *       Each slot holds a copy of the supplied value.
 *       Pointer values may be NULL. The caller manages the pointed-to objects.
 * @note Element lookups copy the stored value without removing it.
 *       Iteration returns slot addresses that may hold different values
 *       after a change.
 * @pre Use output variables separate from the array.
 * @note Entries occupy slots 0 through count - 1. Inserting or removing
 *       an entry in order shifts the following entries in O(n) time.
 *       Traversal and growth take O(n) time. Other operations take O(1).
 */
#ifndef LWC_ARRAYLIST_H
#define LWC_ARRAYLIST_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Zero-initializes an array list.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_ARRAYLIST_INITIALIZER { NULL, 0, 0 }

/**
 * @brief Configures a typed array list for lwc/template.h.
 * @param list_type Name of the list type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per list type.
 * @code{.c}
 * #include <lwc/arraylist.h>
 *
 * #define LWC_TEMPLATE LWC_ARRAYLIST(int_list, int)
 * #include <lwc/template.h>
 * @endcode
 *
 * @par Generated API
 * @code{.c}
 * bool int_list_init(int_list* self, int* items, size_t capacity);
 * void int_list_clear(int_list* self);
 *
 * bool int_list_add_first(int_list* self, int item);
 * bool int_list_add_last(int_list* self, int item);
 * bool int_list_insert_at(int_list* self, size_t index, int item);
 *
 * bool int_list_remove_first(int_list* self, int* out);
 * bool int_list_remove_last(int_list* self, int* out);
 * bool int_list_remove_at(int_list* self, size_t index, int* out);
 * bool int_list_swap_remove_at(int_list* self, size_t index, int* out);
 *
 * bool int_list_get_first(const int_list* self, int* out);
 * bool int_list_get_last(const int_list* self, int* out);
 * bool int_list_get_at(const int_list* self, size_t index, int* out);
 * bool int_list_set_at(int_list* self, size_t index, int item);
 *
 * size_t int_list_get_count(const int_list* self);
 * size_t int_list_get_capacity(const int_list* self);
 * bool int_list_is_empty(const int_list* self);
 * bool int_list_is_full(const int_list* self);
 *
 * void int_list_get_iter(const int_list* self, int_list_iter* iter);
 * int* int_list_iter_next(int_list_iter* iter);
 * @endcode
 *
 * @note LWC_FOREACH visits entries in index order.
 */
#define LWC_ARRAYLIST(list_type, item_type) \
	("lwc/arraylist.h", list_type, item_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures an array list that owns its array.
 * @param list_type Name of the list type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 *
 * @par Dynamic variant
 * For the LWC_ARRAYLIST example above, this variant replaces init and adds fini.
 * @code{.c}
 * bool int_list_init(int_list* self, size_t capacity);
 * void int_list_fini(int_list* self);
 * @endcode
 *
 * @note Use init(self, capacity) for the initial allocation and fini(self) to release it.
 *       Insertion doubles a full array or returns false on overflow or allocation failure.
 *       Growth invalidates iterators and slot addresses. Removal and clear keep the capacity.
 */
#define LWC_ARRAYLIST_DYNAMIC(list_type, item_type) \
	("lwc/arraylist.h", list_type, item_type, (), (), 1)
#endif

#endif /* LWC_ARRAYLIST_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#include "internal/debug.h"

#include <string.h>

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
#include "internal/dynamic.h"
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

#endif /* LWC_TMPL_GENERATE */
