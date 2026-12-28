/**
 * @file
 * @brief Double-ended queue with fixed or explicitly resizable storage.
 *
 * @note The caller supplies the array for LWC_DEQUE.
 *       Each slot holds a copy of the supplied value.
 *       Pointer values may be NULL. The caller manages the pointed-to objects.
 * @note Element lookups copy the stored value without removing it.
 *       Iteration returns slot addresses that may hold different values
 *       after a change.
 * @pre Use output variables separate from the array.
 * @note Traversal and resizing take O(n) time. Other operations take O(1).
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
#define LWC_DEQUE_TMPL_INITIALIZER { NULL, 0, 0, 0 }

/**
 * @brief Configures a typed double-ended queue for lwc/template.h.
 * @param deque_type Name of the deque type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per deque type.
 * @code{.c}
 * #include <lwc/deque.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_DEQUE(event_deque, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of struct event values to event_deque_init.
 *       LWC_FOREACH visits entries from front to back.
 */
#define LWC_DEQUE(deque_type, item_type) \
	("lwc/tmpl/deque.h", deque_type, item_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a double-ended queue that owns its array.
 * @param deque_type Name of the deque type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, capacity) to allocate the array, resize(self, capacity)
 *       to change its capacity explicitly and fini(self) to release it.
 *       Insertion never grows the array. The caller owns any pointed-to objects.
 */
#define LWC_DEQUE_DYNAMIC(deque_type, item_type) \
	("lwc/tmpl/deque.h", deque_type, item_type, (), (), 1)
#endif

#endif /* LWC_DEQUE_H */
