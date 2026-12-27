/**
 * @file
 * @brief Fixed-capacity double-ended queue of pointers.
 *
 * @note The caller owns the circular array and the items. Keep the array
 *       available for the lifetime of the deque and each item alive until
 *       its last entry is removed. Duplicate pointers are allowed.
 * @note Each operation takes O(1) time. Traversing the deque takes O(n).
 */
#ifndef LWC_DEQUE_H
#define LWC_DEQUE_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief A double-ended queue backed by a caller-owned circular array. */
struct lwc_deque {
	void** items; /**< Array of item pointers. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
	size_t head; /**< Index of the first entry when nonempty. */
};

/** @brief Iterator from the first entry to the last. */
struct lwc_deque_iter {
	const struct lwc_deque* self; /**< Deque being traversed. */
	size_t next; /**< Offset from the head of the deque. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty deque.
 * @param[out] self Deque to initialize.
 * @param[in] items Storage for capacity item pointers.
 * @param[in] capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the deque.
 */
bool lwc_deque_init(struct lwc_deque* self, void** items, size_t capacity);

/**
 * @brief Empties the deque.
 * @param[in,out] self Deque to clear.
 * @note Leaves the array untouched. Unused slots may contain stale pointers.
 */
void lwc_deque_clear(struct lwc_deque* self);

/**
 * @brief Prepends an item to the deque.
 * @param[in,out] self Deque to update.
 * @param[in] item Pointer to store.
 * @return true on success, false if item is NULL or the deque is full.
 * @note Failure leaves the deque and its entries unchanged.
 */
bool lwc_deque_push_first(struct lwc_deque* self, void* item);

/**
 * @brief Appends an item to the deque.
 * @param[in,out] self Deque to update.
 * @param[in] item Pointer to store.
 * @return true on success, false if item is NULL or the deque is full.
 * @note Failure leaves the deque and its entries unchanged.
 */
bool lwc_deque_push_last(struct lwc_deque* self, void* item);

/**
 * @brief Removes and returns the first entry.
 * @param[in,out] self Deque to update.
 * @return The removed pointer or NULL if the deque is empty.
 */
void* lwc_deque_pop_first(struct lwc_deque* self);

/**
 * @brief Removes and returns the last entry.
 * @param[in,out] self Deque to update.
 * @return The removed pointer or NULL if the deque is empty.
 */
void* lwc_deque_pop_last(struct lwc_deque* self);

/**
 * @brief Gets the first entry without removing it.
 * @param[in] self Deque to inspect.
 * @return The first pointer or NULL if the deque is empty.
 */
void* lwc_deque_get_first(const struct lwc_deque* self);

/**
 * @brief Gets the last entry without removing it.
 * @param[in] self Deque to inspect.
 * @return The last pointer or NULL if the deque is empty.
 */
void* lwc_deque_get_last(const struct lwc_deque* self);

/**
 * @brief Gets an entry by its position in the deque.
 * @param[in] self Deque to inspect.
 * @param[in] index Zero-based offset from the front.
 * @return The stored pointer or NULL if index is at least the entry count.
 */
void* lwc_deque_get_at(const struct lwc_deque* self, size_t index);

/**
 * @brief Gets the capacity of the deque.
 * @param[in] self Deque to inspect.
 * @return The number of usable slots.
 */
size_t lwc_deque_get_capacity(const struct lwc_deque* self);

/**
 * @brief Counts the entries in the deque.
 * @param[in] self Deque to inspect.
 * @return The number of occupied slots.
 */
size_t lwc_deque_get_count(const struct lwc_deque* self);

/**
 * @brief Checks whether the deque is empty.
 * @param[in] self Deque to inspect.
 * @return true if the deque has no entries, false otherwise.
 */
bool lwc_deque_is_empty(const struct lwc_deque* self);

/**
 * @brief Checks whether the deque is full.
 * @param[in] self Deque to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
bool lwc_deque_is_full(const struct lwc_deque* self);

/**
 * @brief Initializes an iterator from front to back.
 * @param[in] self Deque to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_deque_get_iter(const struct lwc_deque* self, struct lwc_deque_iter* iter);

/**
 * @brief Returns the next entry and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_deque_get_iter().
 * @return The next pointer or NULL when exhausted.
 * @note Any change to the deque invalidates its iterators.
 */
void* lwc_deque_iter_next(struct lwc_deque_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed double-ended queue for lwc/template.h.
 * @param deque_type Name of the deque type and prefix for its functions.
 * @param item_type Type of the items in the deque.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per deque type.
 * @code{.c}
 * #include <lwc/deque.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_DEQUE(event_deque, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass a caller-owned array of @c void* slots to event_deque_init.
 *       Use the generated functions to store and retrieve item pointers.
 *       Items need no embedded node. LWC_FOREACH visits entries from front to back.
 */
#define LWC_DEQUE(deque_type, item_type) \
	("lwc/tmpl/deque.h", deque_type, item_type, (), ())

#endif /* LWC_DEQUE_H */
