/**
 * @file
 * @brief Ring buffer with fixed or explicitly resizable storage.
 *
 * @note Both push and push_force return true if there was room and false
 *       if the buffer was full. On a full buffer, push leaves all entries
 *       unchanged and push_force replaces the oldest entry.
 * @note The caller supplies the array for LWC_RINGBUFFER.
 *       Each slot holds a copy of the supplied value.
 *       Pointer values may be NULL. The caller manages the pointed-to objects.
 * @note Element lookups copy the stored value without removing it.
 *       Iteration returns slot addresses that may hold different values
 *       after a change.
 * @pre Use output variables separate from the array.
 * @note Traversal and resizing take O(n) time. Other operations take O(1).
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
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per buffer type.
 * @code{.c}
 * #include <lwc/ringbuffer.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of struct event values to event_buffer_init.
 *       LWC_FOREACH visits entries in pop order.
 */
#define LWC_RINGBUFFER(buffer_type, item_type) \
	("lwc/tmpl/ringbuffer.h", buffer_type, item_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a ring buffer that owns its array.
 * @param buffer_type Name of the buffer type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, capacity) to allocate the array, resize(self, capacity)
 *       to change its capacity explicitly and fini(self) to release it.
 *       Insertion never grows the array. The caller owns any pointed-to objects.
 */
#define LWC_RINGBUFFER_DYNAMIC(buffer_type, item_type) \
	("lwc/tmpl/ringbuffer.h", buffer_type, item_type, (), (), 1)
#endif

#endif /* LWC_RINGBUFFER_H */
