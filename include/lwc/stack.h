/**
 * @file
 * @brief Fixed-capacity LIFO stack of pointers.
 *
 * @note The caller owns the array and the items. Keep the array
 *       available for the lifetime of the stack and each item alive until
 *       its last entry is removed. Duplicate pointers are allowed.
 * @note Each operation takes O(1) time. Traversing the stack takes O(n).
 */
#ifndef LWC_STACK_H
#define LWC_STACK_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief A LIFO stack backed by a caller-owned array. */
struct lwc_stack {
	void** items; /**< Entries from bottom to top in the first count slots. */
	size_t capacity; /**< Number of slots in the array. */
	size_t count; /**< Number of occupied slots. */
};

/** @brief Iterator from the top of the stack to the bottom. */
struct lwc_stack_iter {
	const struct lwc_stack* self; /**< Stack being traversed. */
	size_t next; /**< Number of entries left to visit. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty stack.
 * @param[out] self Stack to initialize.
 * @param[in] items Storage for capacity item pointers.
 * @param[in] capacity Number of usable slots.
 * @return true on success, false if items is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. Failure preserves the stack.
 */
bool lwc_stack_init(struct lwc_stack* self, void** items, size_t capacity);

/**
 * @brief Empties the stack.
 * @param[in,out] self Stack to clear.
 * @note Leaves the array untouched. Unused slots may contain stale pointers.
 */
void lwc_stack_clear(struct lwc_stack* self);

/**
 * @brief Pushes an item onto the stack.
 * @param[in,out] self Stack to update.
 * @param[in] item Pointer to store.
 * @return true on success, false if item is NULL or the stack is full.
 * @note Failure leaves the stack and its entries unchanged.
 */
bool lwc_stack_push(struct lwc_stack* self, void* item);

/**
 * @brief Removes and returns the top entry.
 * @param[in,out] self Stack to update.
 * @return The removed pointer or NULL if the stack is empty.
 */
void* lwc_stack_pop(struct lwc_stack* self);

/**
 * @brief Gets the top entry without removing it.
 * @param[in] self Stack to inspect.
 * @return The top pointer or NULL if the stack is empty.
 */
void* lwc_stack_get_top(const struct lwc_stack* self);

/**
 * @brief Gets the capacity of the stack.
 * @param[in] self Stack to inspect.
 * @return The number of usable slots.
 */
size_t lwc_stack_get_capacity(const struct lwc_stack* self);

/**
 * @brief Counts the entries in the stack.
 * @param[in] self Stack to inspect.
 * @return The number of occupied slots.
 */
size_t lwc_stack_get_count(const struct lwc_stack* self);

/**
 * @brief Checks whether the stack is empty.
 * @param[in] self Stack to inspect.
 * @return true if the stack has no entries, false otherwise.
 */
bool lwc_stack_is_empty(const struct lwc_stack* self);

/**
 * @brief Checks whether the stack is full.
 * @param[in] self Stack to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
bool lwc_stack_is_full(const struct lwc_stack* self);

/**
 * @brief Initializes an iterator in LIFO order.
 * @param[in] self Stack to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_stack_get_iter(const struct lwc_stack* self, struct lwc_stack_iter* iter);

/**
 * @brief Returns the next entry and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_stack_get_iter().
 * @return The next pointer or NULL when exhausted.
 * @note Any change to the stack invalidates its iterators.
 */
void* lwc_stack_iter_next(struct lwc_stack_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed LIFO stack for lwc/template.h.
 * @param stack_type Name of the stack type and prefix for its functions.
 * @param item_type Type of the items in the stack.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per stack type.
 * @code{.c}
 * #include <lwc/stack.h>
 *
 * struct edit { int line; };
 *
 * #define LWC_TEMPLATE LWC_STACK(undo_stack, struct edit)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass a caller-owned array of @c void* slots to undo_stack_init.
 *       Use the generated functions to store and retrieve item pointers.
 *       Items need no embedded node. LWC_FOREACH visits entries in pop order.
 */
#define LWC_STACK(stack_type, item_type) \
	("lwc/tmpl/stack.h", stack_type, item_type, (), ())

#endif /* LWC_STACK_H */
