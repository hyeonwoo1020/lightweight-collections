/**
 * @file
 * @brief Fixed-capacity ring buffer of pointers.
 *
 * @note A push into a full buffer replaces the oldest entry and returns it.
 * @note The caller owns the circular array and the items. Keep the array
 *       available for the lifetime of the buffer and each item alive until
 *       its last entry is removed. Duplicate pointers are allowed.
 * @note Each operation takes O(1) time. Traversing the buffer takes O(n).
 */
#ifndef LWC_RINGBUFFER_H
#define LWC_RINGBUFFER_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief A ring buffer backed by a caller-owned pointer array. */
struct lwc_ringbuffer {
	void** items; /**< Array of item pointers. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
	size_t head; /**< Index of the oldest entry when nonempty. */
};

/** @brief Iterator from the oldest entry to the newest. */
struct lwc_ringbuffer_iter {
	const struct lwc_ringbuffer* self; /**< Ring buffer being traversed. */
	size_t next; /**< Offset from the head of the buffer. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty buffer.
 * @param[out] self Ring buffer to initialize.
 * @param[in] items Storage for capacity item pointers.
 * @param[in] capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the buffer.
 */
bool lwc_ringbuffer_init(struct lwc_ringbuffer* self, void** items, size_t capacity);

/**
 * @brief Empties the buffer.
 * @param[in,out] self Ring buffer to clear.
 * @note Leaves the array untouched. Unused slots may contain stale pointers.
 */
void lwc_ringbuffer_clear(struct lwc_ringbuffer* self);

/**
 * @brief Appends an item to the buffer.
 * @param[in,out] self Ring buffer to update.
 * @param[in] item Pointer to store.
 * @return The overwritten pointer if the buffer was full, otherwise NULL.
 * @note A NULL item leaves the buffer unchanged and returns NULL.
 * @note The caller owns the returned item. Other entries may still point to it.
 */
void* lwc_ringbuffer_push(struct lwc_ringbuffer* self, void* item);

/**
 * @brief Removes and returns the oldest entry.
 * @param[in,out] self Ring buffer to update.
 * @return The removed pointer or NULL if the buffer is empty.
 */
void* lwc_ringbuffer_pop(struct lwc_ringbuffer* self);

/**
 * @brief Gets the oldest entry without removing it.
 * @param[in] self Ring buffer to inspect.
 * @return The first pointer or NULL if the buffer is empty.
 */
void* lwc_ringbuffer_get_first(const struct lwc_ringbuffer* self);

/**
 * @brief Gets the newest entry without removing it.
 * @param[in] self Ring buffer to inspect.
 * @return The last pointer or NULL if the buffer is empty.
 */
void* lwc_ringbuffer_get_last(const struct lwc_ringbuffer* self);

/**
 * @brief Gets an entry by its position in the buffer.
 * @param[in] self Ring buffer to inspect.
 * @param[in] index Zero-based offset from the oldest entry.
 * @return The stored pointer or NULL if index is at least the entry count.
 */
void* lwc_ringbuffer_get_at(const struct lwc_ringbuffer* self, size_t index);

/**
 * @brief Gets the capacity of the buffer.
 * @param[in] self Ring buffer to inspect.
 * @return The number of usable slots.
 */
size_t lwc_ringbuffer_get_capacity(const struct lwc_ringbuffer* self);

/**
 * @brief Counts the entries in the buffer.
 * @param[in] self Ring buffer to inspect.
 * @return The number of occupied slots.
 */
size_t lwc_ringbuffer_get_count(const struct lwc_ringbuffer* self);

/**
 * @brief Checks whether the buffer is empty.
 * @param[in] self Ring buffer to inspect.
 * @return true if the buffer has no entries, false otherwise.
 */
bool lwc_ringbuffer_is_empty(const struct lwc_ringbuffer* self);

/**
 * @brief Checks whether the buffer is full.
 * @param[in] self Ring buffer to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
bool lwc_ringbuffer_is_full(const struct lwc_ringbuffer* self);

/**
 * @brief Initializes an iterator from the oldest entry to the newest.
 * @param[in] self Ring buffer to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_ringbuffer_get_iter(const struct lwc_ringbuffer* self, struct lwc_ringbuffer_iter* iter);

/**
 * @brief Returns the next entry and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_ringbuffer_get_iter().
 * @return The next pointer or NULL when exhausted.
 * @note Any change to the buffer invalidates its iterators.
 */
void* lwc_ringbuffer_iter_next(struct lwc_ringbuffer_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed ring buffer for lwc/template.h.
 * @param buffer_type Name of the buffer type and prefix for its functions.
 * @param item_type Type of the items in the buffer.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per buffer type.
 * @code{.c}
 * #include <lwc/ringbuffer.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass a caller-owned array of @c void* slots to event_buffer_init.
 *       Use the generated functions to store and retrieve item pointers.
 *       Items need no embedded node. LWC_FOREACH visits entries in pop order.
 */
#define LWC_RINGBUFFER(buffer_type, item_type) \
	("lwc/tmpl/ringbuffer.h", buffer_type, item_type, (), ())

#endif /* LWC_RINGBUFFER_H */
