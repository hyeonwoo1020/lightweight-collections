/**
 * @file
 * @brief Intrusive doubly linked list operations.
 *
 * @note The caller owns the nodes and must keep them alive while linked.
 *       Removing a node does not free it.
 * @note A const list still provides mutable node pointers. Use list operations
 *       to change the links of a node while it belongs to a list.
 */
#ifndef LWC_LINKEDLIST_H
#define LWC_LINKEDLIST_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief A node embedded in an item to link it into a list.
 *
 * @note Use a separate node for each list the item belongs to at the same time.
 */
struct lwc_linkedlist_node {
	struct lwc_linkedlist_node* prev; /**< Previous node, or NULL at the head. */
	struct lwc_linkedlist_node* next; /**< Next node, or NULL at the tail. */
};

/** @brief Zero-initializes a typed doubly linked list. */
#define LWC_LINKEDLIST_TMPL_INITIALIZER { NULL, NULL, 0 }

/**
 * @brief Configures a typed doubly linked list for lwc/template.h.
 * @param list_type Name of the list type and prefix for its functions.
 * @param item_type Complete type of the items in the list.
 * @param node_member Name of the embedded struct lwc_linkedlist_node.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per list type.
 * @code{.c}
 * #include <lwc/linkedlist.h>
 *
 * struct item {
 *     int value;
 *     struct lwc_linkedlist_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
 * #include <lwc/template.h>
 * @endcode
 * @note The generated functions take and return item pointers. A const list
 *       still provides mutable items. Pass a non-NULL item to item_list_get_next
 *       and item_list_get_prev.
 * @note item_list_from_node accepts the selected node of a live item or NULL
 *       and returns the enclosing item or NULL, respectively.
 * @note Insert only unlinked items. A position passed to insert_before or
 *       insert_after and an item passed to remove must belong to this list.
 *       remove_first and remove_last return NULL if the list is empty.
 * @note Initialize an item_list_iter with item_list_get_iter and call
 *       item_list_iter_next until it returns NULL. You may remove the current
 *       item. Clearing the list invalidates its iterators and leaves nodes intact.
 */
#define LWC_LINKEDLIST(list_type, item_type, node_member) \
	("lwc/tmpl/linkedlist.h", list_type, item_type, node_member, (), 0)

#endif /* LWC_LINKEDLIST_H */
