/**
 * @file
 * @brief Fixed-capacity array list of pointers.
 *
 * @note The caller owns the array and the items. Keep the array
 *       available for the lifetime of the list and each item alive until
 *       its last entry is removed. Duplicate pointers are allowed.
 * @note Entries occupy slots 0 through count - 1. Inserting or removing
 *       an entry in order shifts the following pointers in O(n) time.
 *       Traversal takes O(n). All other operations take O(1).
 */
#ifndef LWC_ARRAYLIST_H
#define LWC_ARRAYLIST_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief An array list backed by a caller-owned array. */
struct lwc_arraylist {
	void** items; /**< Array of item pointers. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
};

/** @brief Iterator from the first entry to the last. */
struct lwc_arraylist_iter {
	const struct lwc_arraylist* self; /**< List being traversed. */
	size_t next; /**< Index of the next entry. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty list.
 * @param[out] self List to initialize.
 * @param[in] items Storage for capacity item pointers.
 * @param[in] capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the list.
 */
bool lwc_arraylist_init(struct lwc_arraylist* self, void** items, size_t capacity);

/**
 * @brief Empties the list.
 * @param[in,out] self List to clear.
 * @note Leaves the array untouched. Unused slots may contain stale pointers.
 */
void lwc_arraylist_clear(struct lwc_arraylist* self);

/**
 * @brief Prepends an item to the list.
 * @param[in,out] self List to update.
 * @param[in] item Pointer to store.
 * @return true on success, false if item is NULL or the list is full.
 * @note Failure leaves the list and its entries unchanged.
 */
bool lwc_arraylist_add_first(struct lwc_arraylist* self, void* item);

/**
 * @brief Appends an item to the list.
 * @param[in,out] self List to update.
 * @param[in] item Pointer to store.
 * @return true on success, false if item is NULL or the list is full.
 * @note Failure leaves the list and its entries unchanged.
 */
bool lwc_arraylist_add_last(struct lwc_arraylist* self, void* item);

/**
 * @brief Inserts an item at a position in the list.
 * @param[in,out] self List to update.
 * @param[in] index Zero-based insertion position. Use count to append.
 * @param[in] item Pointer to store.
 * @return true on success, false if item is NULL, the list is full or index exceeds count.
 * @note Shifts subsequent pointers one slot to the right. Failure preserves the list.
 */
bool lwc_arraylist_insert_at(struct lwc_arraylist* self, size_t index, void* item);

/**
 * @brief Removes and returns the first entry.
 * @param[in,out] self List to update.
 * @return The removed pointer or NULL if the list is empty.
 */
void* lwc_arraylist_remove_first(struct lwc_arraylist* self);

/**
 * @brief Removes and returns the last entry.
 * @param[in,out] self List to update.
 * @return The removed pointer or NULL if the list is empty.
 */
void* lwc_arraylist_remove_last(struct lwc_arraylist* self);

/**
 * @brief Removes an entry and preserves the order of the remaining entries.
 * @param[in,out] self List to update.
 * @param[in] index Zero-based position to remove.
 * @return The removed pointer or NULL if index is at least the entry count.
 * @note Shifts subsequent pointers one slot to the left.
 */
void* lwc_arraylist_remove_at(struct lwc_arraylist* self, size_t index);

/**
 * @brief Removes an entry by filling its slot with the last entry.
 * @param[in,out] self List to update.
 * @param[in] index Zero-based position to remove.
 * @return The removed pointer or NULL if index is at least the entry count.
 * @note Takes O(1) time and may change the order of the remaining entries.
 */
void* lwc_arraylist_swap_remove_at(struct lwc_arraylist* self, size_t index);

/**
 * @brief Gets the first entry without removing it.
 * @param[in] self List to inspect.
 * @return The first pointer or NULL if the list is empty.
 */
void* lwc_arraylist_get_first(const struct lwc_arraylist* self);

/**
 * @brief Gets the last entry without removing it.
 * @param[in] self List to inspect.
 * @return The last pointer or NULL if the list is empty.
 */
void* lwc_arraylist_get_last(const struct lwc_arraylist* self);

/**
 * @brief Gets an entry by its position in the list.
 * @param[in] self List to inspect.
 * @param[in] index Zero-based offset from the front.
 * @return The stored pointer or NULL if index is at least the entry count.
 */
void* lwc_arraylist_get_at(const struct lwc_arraylist* self, size_t index);

/**
 * @brief Replaces an entry at a position in the list.
 * @param[in,out] self List to update.
 * @param[in] index Zero-based position to replace.
 * @param[in] item Pointer to store.
 * @return true on success, false if item is NULL or index is at least the entry count.
 * @note The count stays the same. Failure preserves the list.
 */
bool lwc_arraylist_set_at(struct lwc_arraylist* self, size_t index, void* item);

/**
 * @brief Gets the capacity of the list.
 * @param[in] self List to inspect.
 * @return The number of usable slots.
 */
size_t lwc_arraylist_get_capacity(const struct lwc_arraylist* self);

/**
 * @brief Counts the entries in the list.
 * @param[in] self List to inspect.
 * @return The number of occupied slots.
 */
size_t lwc_arraylist_get_count(const struct lwc_arraylist* self);

/**
 * @brief Checks whether the list is empty.
 * @param[in] self List to inspect.
 * @return true if the list has no entries, false otherwise.
 */
bool lwc_arraylist_is_empty(const struct lwc_arraylist* self);

/**
 * @brief Checks whether the list is full.
 * @param[in] self List to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
bool lwc_arraylist_is_full(const struct lwc_arraylist* self);

/**
 * @brief Initializes an iterator in index order.
 * @param[in] self List to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_arraylist_get_iter(const struct lwc_arraylist* self, struct lwc_arraylist_iter* iter);

/**
 * @brief Returns the next entry and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_arraylist_get_iter().
 * @return The next pointer or NULL when exhausted.
 * @note Any change to the list invalidates its iterators.
 */
void* lwc_arraylist_iter_next(struct lwc_arraylist_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed array list for lwc/template.h.
 * @param list_type Name of the list type and prefix for its functions.
 * @param item_type Type of the items in the list.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per list type.
 * @code{.c}
 * #include <lwc/arraylist.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_ARRAYLIST(event_list, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass a caller-owned array of @c void* slots to event_list_init.
 *       Use the generated functions to store and retrieve item pointers.
 *       Items need no embedded node. LWC_FOREACH visits entries in index order.
 */
#define LWC_ARRAYLIST(list_type, item_type) \
	("lwc/tmpl/arraylist.h", list_type, item_type, (), ())

#endif /* LWC_ARRAYLIST_H */
