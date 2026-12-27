/**
 * @file
 * @brief Fixed-capacity FIFO queue of pointers.
 *
 * @note The caller owns the circular array and the items. Keep the array
 *       available for the lifetime of the queue and each item alive until
 *       its last entry is removed. Duplicate pointers are allowed.
 * @note Each operation takes O(1) time. Traversing the queue takes O(n).
 */
#ifndef LWC_QUEUE_H
#define LWC_QUEUE_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief A FIFO queue backed by a caller-owned circular array. */
struct lwc_queue {
	void** items; /**< Array of item pointers. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
	size_t head; /**< Index of the oldest entry when nonempty. */
};

/** @brief Iterator from the oldest entry to the newest. */
struct lwc_queue_iter {
	const struct lwc_queue* self; /**< Queue being traversed. */
	size_t next; /**< Offset from the head of the queue. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty queue.
 * @param[out] self Queue to initialize.
 * @param[in] items Storage for capacity item pointers.
 * @param[in] capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the queue.
 */
bool lwc_queue_init(struct lwc_queue* self, void** items, size_t capacity);

/**
 * @brief Empties the queue.
 * @param[in,out] self Queue to clear.
 * @note Leaves the array untouched. Unused slots may contain stale pointers.
 */
void lwc_queue_clear(struct lwc_queue* self);

/**
 * @brief Appends an item to the queue.
 * @param[in,out] self Queue to update.
 * @param[in] item Pointer to store.
 * @return true on success, false if item is NULL or the queue is full.
 * @note Failure leaves the queue and its entries unchanged.
 */
bool lwc_queue_push(struct lwc_queue* self, void* item);

/**
 * @brief Removes and returns the oldest entry.
 * @param[in,out] self Queue to update.
 * @return The removed pointer or NULL if the queue is empty.
 */
void* lwc_queue_pop(struct lwc_queue* self);

/**
 * @brief Gets the oldest entry without removing it.
 * @param[in] self Queue to inspect.
 * @return The first pointer or NULL if the queue is empty.
 */
void* lwc_queue_get_first(const struct lwc_queue* self);

/**
 * @brief Gets the newest entry without removing it.
 * @param[in] self Queue to inspect.
 * @return The last pointer or NULL if the queue is empty.
 */
void* lwc_queue_get_last(const struct lwc_queue* self);

/**
 * @brief Gets the capacity of the queue.
 * @param[in] self Queue to inspect.
 * @return The number of usable slots.
 */
size_t lwc_queue_get_capacity(const struct lwc_queue* self);

/**
 * @brief Counts the entries in the queue.
 * @param[in] self Queue to inspect.
 * @return The number of occupied slots.
 */
size_t lwc_queue_get_count(const struct lwc_queue* self);

/**
 * @brief Checks whether the queue is empty.
 * @param[in] self Queue to inspect.
 * @return true if the queue has no entries, false otherwise.
 */
bool lwc_queue_is_empty(const struct lwc_queue* self);

/**
 * @brief Checks whether the queue is full.
 * @param[in] self Queue to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
bool lwc_queue_is_full(const struct lwc_queue* self);

/**
 * @brief Initializes an iterator in FIFO order.
 * @param[in] self Queue to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_queue_get_iter(const struct lwc_queue* self, struct lwc_queue_iter* iter);

/**
 * @brief Returns the next entry and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_queue_get_iter().
 * @return The next pointer or NULL when exhausted.
 * @note Any change to the queue invalidates its iterators.
 */
void* lwc_queue_iter_next(struct lwc_queue_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed FIFO queue for lwc/template.h.
 * @param queue_type Name of the queue type and prefix for its functions.
 * @param item_type Type of the items in the queue.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per queue type.
 * @code{.c}
 * #include <lwc/queue.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_QUEUE(event_queue, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass a caller-owned array of @c void* slots to event_queue_init.
 *       Use the generated functions to store and retrieve item pointers.
 *       Items need no embedded node. LWC_FOREACH visits entries in pop order.
 */
#define LWC_QUEUE(queue_type, item_type) \
	("lwc/tmpl/queue.h", queue_type, item_type, (), ())

#endif /* LWC_QUEUE_H */
