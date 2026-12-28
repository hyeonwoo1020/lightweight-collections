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

/**
 * @brief Zero-initializes a ring buffer.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_RINGBUFFER_TMPL_INITIALIZER { NULL, 0, 0, 0 }

/**
 * @brief Configures a typed ring buffer for lwc/template.h.
 * @param buffer_type Name of the buffer type and prefix for its functions.
 * @param item_type Type of the items in the buffer. Use @c void for generic object pointers.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per buffer type.
 * @code{.c}
 * #include <lwc/ringbuffer.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of struct event pointers to event_buffer_init.
 *       Items need no embedded node. LWC_FOREACH visits entries in pop order.
 */
#define LWC_RINGBUFFER(buffer_type, item_type) \
	("lwc/tmpl/ringbuffer.h", buffer_type, item_type, (), ())

#endif /* LWC_RINGBUFFER_H */
