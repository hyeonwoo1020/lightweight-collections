/**
 * @file
 * @brief LIFO stack with fixed or automatically growing storage.
 *
 * @note The caller supplies the array for LWC_STACK.
 *       Each slot holds a copy of the supplied value.
 *       Pointer values may be NULL. The caller manages the pointed-to objects.
 * @note Element lookups copy the stored value without removing it.
 *       Iteration returns slot addresses that may hold different values
 *       after a change.
 * @pre Use output variables separate from the array.
 * @note Traversal and growth take O(n) time. Other operations take O(1).
 */
#ifndef LWC_STACK_H
#define LWC_STACK_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Zero-initializes a stack.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_STACK_INITIALIZER { NULL, 0, 0 }

/**
 * @brief Configures a typed LIFO stack for lwc/template.h.
 * @param stack_type Name of the stack type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per stack type.
 * @code{.c}
 * #include <lwc/stack.h>
 *
 * #define LWC_TEMPLATE LWC_STACK(int_stack, int)
 * #include <lwc/template.h>
 * @endcode
 *
 * @par Generated API
 * @code{.c}
 * bool int_stack_init(int_stack* self, int* items, size_t capacity);
 * void int_stack_clear(int_stack* self);
 *
 * bool int_stack_push(int_stack* self, int item);
 * bool int_stack_pop(int_stack* self, int* out);
 * bool int_stack_get_top(const int_stack* self, int* out);
 *
 * size_t int_stack_get_count(const int_stack* self);
 * size_t int_stack_get_capacity(const int_stack* self);
 * bool int_stack_is_empty(const int_stack* self);
 * bool int_stack_is_full(const int_stack* self);
 *
 * void int_stack_get_iter(const int_stack* self, int_stack_iter* iter);
 * int* int_stack_iter_next(int_stack_iter* iter);
 * @endcode
 *
 * @note LWC_FOREACH visits entries in pop order.
 */
#define LWC_STACK(stack_type, item_type) \
	("lwc/stack.h", stack_type, item_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a LIFO stack that owns its array.
 * @param stack_type Name of the stack type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 *
 * @par Dynamic variant
 * For the LWC_STACK example above, this variant replaces init and adds fini.
 * @code{.c}
 * bool int_stack_init(int_stack* self, size_t capacity);
 * void int_stack_fini(int_stack* self);
 * @endcode
 *
 * @note Use init(self, capacity) for the initial allocation and fini(self) to release it.
 *       Insertion doubles a full array or returns false on overflow or allocation failure.
 *       Growth invalidates iterators and slot addresses. Removal and clear keep the capacity.
 */
#define LWC_STACK_DYNAMIC(stack_type, item_type) \
	("lwc/stack.h", stack_type, item_type, (), (), 1)
#endif

#endif /* LWC_STACK_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#include "internal/debug.h"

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
#include "internal/dynamic.h"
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

#endif /* LWC_TMPL_GENERATE */
