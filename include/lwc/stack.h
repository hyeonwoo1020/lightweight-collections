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

/**
 * @brief Zero-initializes a stack.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_STACK_TMPL_INITIALIZER { NULL, 0, 0 }

/**
 * @brief Configures a typed LIFO stack for lwc/template.h.
 * @param stack_type Name of the stack type and prefix for its functions.
 * @param item_type Type of the items in the stack. Use @c void for generic object pointers.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per stack type.
 * @code{.c}
 * #include <lwc/stack.h>
 *
 * struct edit { int line; };
 *
 * #define LWC_TEMPLATE LWC_STACK(undo_stack, struct edit)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of struct edit pointers to undo_stack_init.
 *       Items need no embedded node. LWC_FOREACH visits entries in pop order.
 */
#define LWC_STACK(stack_type, item_type) \
	("lwc/tmpl/stack.h", stack_type, item_type, (), ())

#endif /* LWC_STACK_H */
