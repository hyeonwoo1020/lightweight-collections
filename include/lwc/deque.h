/**
 * @file
 * @brief Double-ended queue with fixed or automatically growing storage.
 *
 * @note The caller supplies the array for LWC_DEQUE.
 *       Each slot holds a copy of the supplied value.
 *       Pointer values may be NULL. The caller manages the pointed-to objects.
 * @note Element lookups copy the stored value without removing it.
 *       Iteration returns slot addresses that may hold different values
 *       after a change.
 * @pre Use output variables separate from the array.
 * @note Traversal and growth take O(n) time. Other operations take O(1).
 */
#ifndef LWC_DEQUE_H
#define LWC_DEQUE_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Zero-initializes a deque.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_DEQUE_INITIALIZER { NULL, 0, 0, 0 }

/**
 * @brief Configures a typed double-ended queue for lwc/template.h.
 * @param deque_type Name of the deque type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per deque type.
 * @code{.c}
 * #include <lwc/deque.h>
 *
 * #define LWC_TEMPLATE LWC_DEQUE(int_deque, int)
 * #include <lwc/template.h>
 * @endcode
 *
 * @par Generated API
 * @code{.c}
 * bool int_deque_init(int_deque* self, int* items, size_t capacity);
 * void int_deque_clear(int_deque* self);
 *
 * bool int_deque_push_first(int_deque* self, int item);
 * bool int_deque_push_last(int_deque* self, int item);
 * bool int_deque_pop_first(int_deque* self, int* out);
 * bool int_deque_pop_last(int_deque* self, int* out);
 *
 * bool int_deque_get_first(const int_deque* self, int* out);
 * bool int_deque_get_last(const int_deque* self, int* out);
 * bool int_deque_get_at(const int_deque* self, size_t index, int* out);
 *
 * size_t int_deque_get_count(const int_deque* self);
 * size_t int_deque_get_capacity(const int_deque* self);
 * bool int_deque_is_empty(const int_deque* self);
 * bool int_deque_is_full(const int_deque* self);
 *
 * void int_deque_get_iter(const int_deque* self, int_deque_iter* iter);
 * int* int_deque_iter_next(int_deque_iter* iter);
 * @endcode
 *
 * @note LWC_FOREACH visits entries from front to back.
 */
#define LWC_DEQUE(deque_type, item_type) \
	("lwc/deque.h", deque_type, item_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a double-ended queue that owns its array.
 * @param deque_type Name of the deque type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 *
 * @par Dynamic variant
 * For the LWC_DEQUE example above, this variant replaces init and adds fini.
 * @code{.c}
 * bool int_deque_init(int_deque* self, size_t capacity);
 * void int_deque_fini(int_deque* self);
 * @endcode
 *
 * @note Use init(self, capacity) for the initial allocation and fini(self) to release it.
 *       Insertion doubles a full array or returns false on overflow or allocation failure.
 *       Growth invalidates iterators and slot addresses. Removal and clear keep the capacity.
 */
#define LWC_DEQUE_DYNAMIC(deque_type, item_type) \
	("lwc/deque.h", deque_type, item_type, (), (), 1)
#endif

#endif /* LWC_DEQUE_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#define LWC_TMPL_PUSH_BACK LWC_NAME(_push_last)
#define LWC_TMPL_POP_FRONT LWC_NAME(_pop_first)
#include "internal/circular.h"
#undef LWC_TMPL_POP_FRONT
#undef LWC_TMPL_PUSH_BACK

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
 * @brief Removes the last entry.
 * @param[in,out] lwc_self Deque to update.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the deque is empty.
 * @note Failure leaves the deque and output unchanged.
 */
static inline bool LWC_NAME(_pop_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_out) {
	if(lwc_self->count == 0)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	lwc_self->count--;
	if(lwc_out != NULL)
		*lwc_out = lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_self->count)];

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

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->items, lwc_self->capacity, lwc_out);
	*lwc_out = lwc_self->items[LWC_NAME(_slot)(lwc_self, lwc_index)];
	return true;
}

#endif /* LWC_TMPL_GENERATE */
