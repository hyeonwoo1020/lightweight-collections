/**
 * @file
 * @brief Array list with fixed or explicitly resizable storage.
 *
 * @note The caller supplies the array for LWC_ARRAYLIST.
 *       Each slot holds a copy of the supplied value.
 *       Pointer values may be NULL. The caller manages the pointed-to objects.
 * @note Element lookups copy the stored value without removing it.
 *       Iteration returns slot addresses that may hold different values
 *       after a change.
 * @pre Use output variables separate from the array.
 * @note Entries occupy slots 0 through count - 1. Inserting or removing
 *       an entry in order shifts the following entries in O(n) time.
 *       Traversal and resizing take O(n) time. Other operations take O(1).
 */
#ifndef LWC_ARRAYLIST_H
#define LWC_ARRAYLIST_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Zero-initializes an array list.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_ARRAYLIST_TMPL_INITIALIZER { NULL, 0, 0 }

/**
 * @brief Configures a typed array list for lwc/template.h.
 * @param list_type Name of the list type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per list type.
 * @code{.c}
 * #include <lwc/arraylist.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_ARRAYLIST(event_list, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of struct event values to event_list_init.
 *       LWC_FOREACH visits entries in index order.
 */
#define LWC_ARRAYLIST(list_type, item_type) \
	("lwc/tmpl/arraylist.h", list_type, item_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures an array list that owns its array.
 * @param list_type Name of the list type and prefix for its functions.
 * @param item_type Assignable element type, such as @c int or @c void*.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, capacity) to allocate the array, resize(self, capacity)
 *       to change its capacity explicitly and fini(self) to release it.
 *       Insertion never grows the array. The caller owns any pointed-to objects.
 */
#define LWC_ARRAYLIST_DYNAMIC(list_type, item_type) \
	("lwc/tmpl/arraylist.h", list_type, item_type, (), (), 1)
#endif

#endif /* LWC_ARRAYLIST_H */
