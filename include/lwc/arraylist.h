/**
 * @file
 * @brief Fixed-capacity array list of pointers.
 *
 * @note The caller owns the array and the items. Keep the array
 *       available for the lifetime of the list and each item alive until
 *       its last entry is removed. Duplicate pointers are allowed.
 * @note Entries occupy slots 0 through count - 1. Inserting or removing
 *       an entry in order shifts the following pointers in O(n) time.
 *       Traversal takes O(n). All other operations take O(1).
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
 * @param item_type Type of the items in the list. Use @c void for generic object pointers.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per list type.
 * @code{.c}
 * #include <lwc/arraylist.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_ARRAYLIST(event_list, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of struct event pointers to event_list_init.
 *       Items need no embedded node. LWC_FOREACH visits entries in index order.
 */
#define LWC_ARRAYLIST(list_type, item_type) \
	("lwc/tmpl/arraylist.h", list_type, item_type, (), ())

#endif /* LWC_ARRAYLIST_H */
