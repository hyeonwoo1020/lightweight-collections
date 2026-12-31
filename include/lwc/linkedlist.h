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
#define LWC_LINKEDLIST_INITIALIZER { NULL, NULL, 0 }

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
 *
 * @par Generated API
 * @code{.c}
 * void item_list_init(item_list* self);
 * void item_list_clear(item_list* self);
 *
 * void item_list_add_first(item_list* self, struct item* item);
 * void item_list_add_last(item_list* self, struct item* item);
 * void item_list_insert_before(item_list* self, struct item* position, struct item* item);
 * void item_list_insert_after(item_list* self, struct item* position, struct item* item);
 *
 * void item_list_remove(item_list* self, struct item* item);
 * struct item* item_list_remove_first(item_list* self);
 * struct item* item_list_remove_last(item_list* self);
 *
 * struct item* item_list_get_first(const item_list* self);
 * struct item* item_list_get_last(const item_list* self);
 * struct item* item_list_get_prev(const struct item* item);
 * struct item* item_list_get_next(const struct item* item);
 * struct item* item_list_from_node(struct lwc_linkedlist_node* node);
 *
 * size_t item_list_get_count(const item_list* self);
 * bool item_list_is_empty(const item_list* self);
 *
 * void item_list_get_iter(const item_list* self, item_list_iter* iter);
 * struct item* item_list_iter_next(item_list_iter* iter);
 * @endcode
 *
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
	("lwc/linkedlist.h", list_type, item_type, node_member, (), 0)

#endif /* LWC_LINKEDLIST_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#define LWC_TMPL_NODE_TYPE struct lwc_linkedlist_node
#define LWC_TMPL_DOUBLY_LINKED
#include "internal/list.h"
#undef LWC_TMPL_DOUBLY_LINKED
#undef LWC_TMPL_NODE_TYPE

static inline void LWC_NAME(_insert_before)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, &lwc_position->LWC_NODE_MEMBER));
	LWC_NAME(_link)(lwc_self, lwc_position->LWC_NODE_MEMBER.prev,
			&lwc_position->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_linkedlist_node* lwc_node = &lwc_item->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, lwc_node));
	LWC_NAME(_unlink)(lwc_self, lwc_node->prev, lwc_node);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_last)(LWC_TYPE* lwc_self) {
	struct lwc_linkedlist_node* lwc_node = lwc_self->tail;

	if(lwc_node == NULL)
		return NULL;

	LWC_NAME(_unlink)(lwc_self, lwc_node->prev, lwc_node);
	return LWC_NAME(_from_node)(lwc_node);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev)(const LWC_ITEM_TYPE* lwc_item) {
	LWC_DEBUG_ASSERT(lwc_item != NULL);
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.prev);
}

#endif /* LWC_TMPL_GENERATE */
