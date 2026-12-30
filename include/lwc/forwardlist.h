/**
 * @file
 * @brief Intrusive singly linked list operations.
 *
 * @note The caller owns the nodes and must keep them alive while linked.
 *       Removal resets the removed node's next pointer without freeing it.
 * @note A const list still provides mutable node pointers. Use list operations
 *       to change the links of a node while it belongs to a list.
 */
#ifndef LWC_FORWARDLIST_H
#define LWC_FORWARDLIST_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief A node embedded in an item to link it into a singly linked list.
 * @note Use a separate node for each list the item belongs to at the same time.
 */
struct lwc_forwardlist_node {
	struct lwc_forwardlist_node* next; /**< Next node, or NULL at the tail. */
};

/** @brief Zero-initializes a typed singly linked list. */
#define LWC_FORWARDLIST_TMPL_INITIALIZER { NULL, NULL, 0 }

/**
 * @brief Configures a typed singly linked list for lwc/template.h.
 * @param list_type Name of the list type and prefix for its functions.
 * @param item_type Complete type of the items in the list.
 * @param node_member Name of the embedded struct lwc_forwardlist_node.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per list type.
 * @code{.c}
 * #include <lwc/forwardlist.h>
 *
 * struct item {
 *     int value;
 *     struct lwc_forwardlist_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_FORWARDLIST(item_list, struct item, node)
 * #include <lwc/template.h>
 * @endcode
 * @note The generated functions use item pointers in place of node pointers.
 *       item_list_from_node converts a live item's embedded node to its item
 *       and returns NULL for a NULL node.
 * @note Insert only unlinked items. The position for insert_after or
 *       remove_after must belong to this list. remove_after returns NULL
 *       at the tail. remove scans for the item and ignores missing items.
 * @note clear resets the list without modifying the old links.
 * @note LWC_FOREACH saves the next item before visiting the current one.
 *       You may remove the current item while its successor stays linked and alive.
 */
#define LWC_FORWARDLIST(list_type, item_type, node_member) \
	("lwc/tmpl/forwardlist.h", list_type, item_type, node_member, (), 0)

#endif /* LWC_FORWARDLIST_H */
