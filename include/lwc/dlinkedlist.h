/**
 * @file
 * @brief Intrusive doubly linked list operations.
 *
 * @note The caller owns the nodes and must keep them alive while linked.
 *       Removing a node does not free it.
 * @note A const list still provides mutable node pointers. Use list operations
 *       to change the links of a node while it belongs to a list.
 */
#ifndef LWC_DLINKEDLIST_H
#define LWC_DLINKEDLIST_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief A node embedded in an item to link it into a list.
 *
 * @note Use a separate node for each list the item belongs to at the same time.
 */
struct lwc_dlinkedlist_node {
	struct lwc_dlinkedlist_node* prev; /**< Previous node, or NULL at the head. */
	struct lwc_dlinkedlist_node* next; /**< Next node, or NULL at the tail. */
};

/** @brief An intrusive doubly linked list. */
struct lwc_dlinkedlist {
	struct lwc_dlinkedlist_node* head; /**< First node, or NULL if empty. */
	struct lwc_dlinkedlist_node* tail; /**< Last node, or NULL if empty. */
	size_t count; /**< Number of nodes in the list. */
};

/** @brief Forward iterator for a doubly linked list. */
struct lwc_dlinkedlist_iter {
	struct lwc_dlinkedlist_node* next; /**< Next node to visit, or NULL when exhausted. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty list.
 * @param[out] self List to initialize.
 *
 * @note Reinitializing a list does not unlink its existing nodes.
 */
void lwc_dlinkedlist_init(struct lwc_dlinkedlist* self);

/**
 * @brief Empties the list in O(1) time.
 * @param[in,out] self List to clear.
 * @note Clearing invalidates all iterators for this list. It leaves the
 *       nodes and their links untouched. You may reinsert the nodes, but
 *       do not follow their old links or remove them from the cleared list.
 */
void lwc_dlinkedlist_clear(struct lwc_dlinkedlist* self);

/**
 * @brief Appends a node to the end of the list.
 * @param[in,out] self List to update.
 * @param[in,out] node Node to append.
 * @pre The node must not belong to any list.
 */
void lwc_dlinkedlist_add_last(struct lwc_dlinkedlist* self, struct lwc_dlinkedlist_node* node);

/**
 * @brief Inserts a node at the start of the list.
 * @param[in,out] self List to update.
 * @param[in,out] node Node to insert.
 * @pre The node must not belong to any list.
 */
void lwc_dlinkedlist_add_first(struct lwc_dlinkedlist* self, struct lwc_dlinkedlist_node* node);

/**
 * @brief Inserts a node immediately before another node.
 * @param[in,out] self List to update.
 * @param[in,out] position Node that will follow the new node.
 * @param[in,out] node Node to insert.
 * @pre The position must belong to this list and the new node must not belong to any list.
 */
void lwc_dlinkedlist_insert_before(struct lwc_dlinkedlist* self,
		struct lwc_dlinkedlist_node* position, struct lwc_dlinkedlist_node* node);

/**
 * @brief Inserts a node immediately after another node.
 * @param[in,out] self List to update.
 * @param[in,out] position Node that will precede the new node.
 * @param[in,out] node Node to insert.
 * @pre The position must belong to this list and the new node must not belong to any list.
 */
void lwc_dlinkedlist_insert_after(struct lwc_dlinkedlist* self,
		struct lwc_dlinkedlist_node* position, struct lwc_dlinkedlist_node* node);

/**
 * @brief Removes a specific node from the list.
 * @param[in,out] self List to update.
 * @param[in,out] node Node to remove.
 * @pre The node must be non-NULL and belong to this list.
 */
void lwc_dlinkedlist_remove(struct lwc_dlinkedlist* self, struct lwc_dlinkedlist_node* node);

/**
 * @brief Removes the first node.
 * @param[in,out] self List to update.
 * @return The removed node, or NULL if the list is empty.
 */
struct lwc_dlinkedlist_node* lwc_dlinkedlist_remove_first(struct lwc_dlinkedlist* self);

/**
 * @brief Removes the last node.
 * @param[in,out] self List to update.
 * @return The removed node, or NULL if the list is empty.
 */
struct lwc_dlinkedlist_node* lwc_dlinkedlist_remove_last(struct lwc_dlinkedlist* self);

/**
 * @brief Gets the first node without removing it.
 * @param[in] self List to inspect.
 * @return A pointer to the first node, or NULL if the list is empty.
 */
struct lwc_dlinkedlist_node* lwc_dlinkedlist_get_first(const struct lwc_dlinkedlist* self);

/**
 * @brief Gets the last node without removing it.
 * @param[in] self List to inspect.
 * @return A pointer to the last node, or NULL if the list is empty.
 */
struct lwc_dlinkedlist_node* lwc_dlinkedlist_get_last(const struct lwc_dlinkedlist* self);

/**
 * @brief Gets the next node.
 * @param[in] node Current node.
 * @return The next node, or NULL if there is no successor.
 * @pre The node must be non-NULL.
 */
struct lwc_dlinkedlist_node* lwc_dlinkedlist_get_next(const struct lwc_dlinkedlist_node* node);

/**
 * @brief Gets the previous node.
 * @param[in] node Current node.
 * @return The previous node, or NULL if there is no predecessor.
 * @pre The node must be non-NULL.
 */
struct lwc_dlinkedlist_node* lwc_dlinkedlist_get_prev(const struct lwc_dlinkedlist_node* node);

/**
 * @brief Counts the nodes in the list.
 * @param[in] self List to inspect.
 * @return The number of nodes in the list.
 */
size_t lwc_dlinkedlist_get_count(const struct lwc_dlinkedlist* self);

/**
 * @brief Checks whether the list is empty.
 * @param[in] self List to inspect.
 * @return true if the list contains no nodes, false otherwise.
 */
bool lwc_dlinkedlist_is_empty(const struct lwc_dlinkedlist* self);

/**
 * @brief Initializes a forward iterator at the head of the list.
 * @param[in] self List to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_dlinkedlist_get_iter(const struct lwc_dlinkedlist* self, struct lwc_dlinkedlist_iter* iter);

/**
 * @brief Returns the next node and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_dlinkedlist_get_iter().
 * @return The next node, or NULL if the iterator is exhausted.
 * @note The iterator saves the successor before returning. You may remove
 *       the returned node, but keep the saved successor linked and alive.
 * @note An exhausted iterator continues to return NULL. Call
 *       lwc_dlinkedlist_get_iter() again to restart traversal.
 */
struct lwc_dlinkedlist_node* lwc_dlinkedlist_iter_next(struct lwc_dlinkedlist_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed doubly linked list for lwc/template.h.
 * @param list_type Name of the list type and prefix for its functions.
 * @param item_type Complete type of the items in the list.
 * @param node_member Name of the embedded struct lwc_dlinkedlist_node.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per list type.
 * @code{.c}
 * #include <lwc/dlinkedlist.h>
 *
 * struct item {
 *     int value;
 *     struct lwc_dlinkedlist_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_DLINKEDLIST(item_list, struct item, node)
 * #include <lwc/template.h>
 * @endcode
 * @note The generated functions take and return item pointers. A const list
 *       still provides mutable items. Pass a non-NULL item to item_list_get_next
 *       and item_list_get_prev.
 * @note item_list_from_node accepts the selected node of a live item or NULL
 *       and returns the enclosing item or NULL, respectively.
 * @note Initialize an item_list_iter with item_list_get_iter and call
 *       item_list_iter_next until it returns NULL. You may remove the current
 *       item. Clearing the list invalidates its iterators and leaves nodes intact.
 */
#define LWC_DLINKEDLIST(list_type, item_type, node_member) \
	("lwc/tmpl/dlinkedlist.h", list_type, item_type, node_member, ())

#endif /* LWC_DLINKEDLIST_H */
