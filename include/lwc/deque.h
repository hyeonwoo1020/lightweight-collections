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

/**
 * @brief Zero-initializes a deque.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_DEQUE_TMPL_INITIALIZER { NULL, 0, 0, 0 }

/**
 * @brief Configures a typed double-ended queue for lwc/template.h.
 * @param deque_type Name of the deque type and prefix for its functions.
 * @param item_type Type of the items in the deque. Use @c void for generic object pointers.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per deque type.
 * @code{.c}
 * #include <lwc/deque.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_DEQUE(event_deque, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of struct event pointers to event_deque_init.
 *       Items need no embedded node. LWC_FOREACH visits entries from front to back.
 */
#define LWC_DEQUE(deque_type, item_type) \
	("lwc/tmpl/deque.h", deque_type, item_type, (), ())

#endif /* LWC_DEQUE_H */
