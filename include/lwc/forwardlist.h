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
#define LWC_FORWARDLIST_INITIALIZER { NULL, NULL, 0 }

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
 *
 * @par Generated API
 * @code{.c}
 * void item_list_init(item_list* self);
 * void item_list_clear(item_list* self);
 *
 * void item_list_add_first(item_list* self, struct item* item);
 * void item_list_add_last(item_list* self, struct item* item);
 * void item_list_insert_after(item_list* self, struct item* position, struct item* item);
 *
 * void item_list_remove(item_list* self, struct item* item);
 * struct item* item_list_remove_first(item_list* self);
 * struct item* item_list_remove_after(item_list* self, struct item* position);
 *
 * struct item* item_list_get_first(const item_list* self);
 * struct item* item_list_get_last(const item_list* self);
 * struct item* item_list_get_next(const struct item* item);
 * struct item* item_list_from_node(struct lwc_forwardlist_node* node);
 *
 * size_t item_list_get_count(const item_list* self);
 * bool item_list_is_empty(const item_list* self);
 *
 * void item_list_get_iter(const item_list* self, item_list_iter* iter);
 * struct item* item_list_iter_next(item_list_iter* iter);
 * @endcode
 *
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
	("lwc/forwardlist.h", list_type, item_type, node_member, (), 0)

#endif /* LWC_FORWARDLIST_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#define LWC_TMPL_NODE_TYPE struct lwc_forwardlist_node
#include "internal/list.h"
#undef LWC_TMPL_NODE_TYPE

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_after)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_position) {
	struct lwc_forwardlist_node* lwc_prev = &lwc_position->LWC_NODE_MEMBER;
	struct lwc_forwardlist_node* lwc_node;

	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, lwc_prev));
	lwc_node = lwc_prev->next;
	if(lwc_node == NULL)
		return NULL;

	LWC_NAME(_unlink)(lwc_self, lwc_prev, lwc_node);
	return LWC_NAME(_from_node)(lwc_node);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_forwardlist_node* lwc_prev = NULL;
	struct lwc_forwardlist_node* lwc_node;

	LWC_DEBUG_ASSERT(lwc_item != NULL);
	for(lwc_node = lwc_self->head; lwc_node != NULL; lwc_node = lwc_node->next) {
		if(lwc_node == &lwc_item->LWC_NODE_MEMBER) {
			LWC_NAME(_unlink)(lwc_self, lwc_prev, lwc_node);
			return;
		}

		lwc_prev = lwc_node;
	}
}

#endif /* LWC_TMPL_GENERATE */
