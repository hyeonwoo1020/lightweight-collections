/**
 * @file
 * @brief Fixed-capacity FIFO queue.
 *
 * @note The caller owns the array. Each slot holds a copy of the supplied value.
 *       Pointer values may be NULL. The caller manages the pointed-to objects.
 * @note Element lookups copy the stored value without removing it.
 *       Iteration returns slot addresses that may hold different values
 *       after a change.
 * @pre Use output variables separate from the array.
 * @note Each operation takes O(1) time. Traversing the queue takes O(n).
 */
#ifndef LWC_QUEUE_H
#define LWC_QUEUE_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Zero-initializes a queue.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_QUEUE_TMPL_INITIALIZER { NULL, 0, 0, 0 }

/**
 * @brief Configures a typed FIFO queue for lwc/template.h.
 * @param queue_type Name of the queue type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per queue type.
 * @code{.c}
 * #include <lwc/queue.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_QUEUE(event_queue, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of struct event values to event_queue_init.
 *       LWC_FOREACH visits entries in pop order.
 */
#define LWC_QUEUE(queue_type, item_type) \
	("lwc/tmpl/queue.h", queue_type, item_type, (), ())

#endif /* LWC_QUEUE_H */
