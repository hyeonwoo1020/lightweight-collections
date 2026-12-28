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

/** @brief An intrusive singly linked list. */
struct lwc_forwardlist {
	struct lwc_forwardlist_node* head; /**< First node, or NULL if empty. */
	struct lwc_forwardlist_node* tail; /**< Last node, or NULL if empty. */
	size_t count; /**< Number of nodes in the list. */
};

/** @brief Zero-initializes a struct lwc_forwardlist. */
#define LWC_FORWARDLIST_INITIALIZER { NULL, NULL, 0 }

/** @brief Zero-initializes a typed singly linked list. */
#define LWC_FORWARDLIST_TMPL_INITIALIZER { LWC_FORWARDLIST_INITIALIZER }

/** @brief Forward iterator for a singly linked list. */
struct lwc_forwardlist_iter {
	struct lwc_forwardlist_node* next; /**< Next node to visit, or NULL when exhausted. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty list.
 * @param[out] self List to initialize.
 * @note Reinitializing a list leaves its existing node links untouched.
 */
void lwc_forwardlist_init(struct lwc_forwardlist* self);

/**
 * @brief Empties the list.
 * @param[in,out] self List to clear.
 * @note Clearing takes O(1) time and invalidates all iterators. You may
 *       reinsert the nodes, but do not follow their old links or remove
 *       them from the cleared list.
 */
void lwc_forwardlist_clear(struct lwc_forwardlist* self);

/**
 * @brief Inserts a node at the start of the list.
 * @param[in,out] self List to update.
 * @param[in,out] node Node to insert.
 * @pre The node must not belong to any list.
 */
void lwc_forwardlist_add_first(struct lwc_forwardlist* self, struct lwc_forwardlist_node* node);

/**
 * @brief Appends a node to the end of the list.
 * @param[in,out] self List to update.
 * @param[in,out] node Node to append.
 * @pre The node must not belong to any list.
 */
void lwc_forwardlist_add_last(struct lwc_forwardlist* self, struct lwc_forwardlist_node* node);

/**
 * @brief Inserts a node immediately after another node.
 * @param[in,out] self List to update.
 * @param[in,out] position Node that will precede the new node.
 * @param[in,out] node Node to insert.
 * @pre The position must belong to this list and the new node must not belong to any list.
 */
void lwc_forwardlist_insert_after(struct lwc_forwardlist* self,
		struct lwc_forwardlist_node* position, struct lwc_forwardlist_node* node);

/**
 * @brief Removes the first node.
 * @param[in,out] self List to update.
 * @return The removed node, or NULL if the list is empty.
 */
struct lwc_forwardlist_node* lwc_forwardlist_remove_first(struct lwc_forwardlist* self);

/**
 * @brief Removes the node immediately after a given node.
 * @param[in,out] self List to update.
 * @param[in,out] position Node whose successor to remove.
 * @return The removed node, or NULL if position is the tail.
 * @pre The position must belong to this list.
 */
struct lwc_forwardlist_node* lwc_forwardlist_remove_after(struct lwc_forwardlist* self, struct lwc_forwardlist_node* position);

/**
 * @brief Removes a specific node if present.
 * @param[in,out] self List to update.
 * @param[in,out] node Node to remove.
 * @pre The node must be non-NULL.
 * @note Finding the predecessor takes O(n) time in the worst case. Use
 *       lwc_forwardlist_remove_after() for O(1) removal when the predecessor is known.
 */
void lwc_forwardlist_remove(struct lwc_forwardlist* self, struct lwc_forwardlist_node* node);

/**
 * @brief Gets the first node.
 * @param[in] self List to inspect.
 * @return The first node, or NULL if the list is empty.
 */
struct lwc_forwardlist_node* lwc_forwardlist_get_first(const struct lwc_forwardlist* self);

/**
 * @brief Gets the last node.
 * @param[in] self List to inspect.
 * @return The last node, or NULL if the list is empty.
 */
struct lwc_forwardlist_node* lwc_forwardlist_get_last(const struct lwc_forwardlist* self);

/**
 * @brief Gets the next node.
 * @param[in] node Current node.
 * @return The next node, or NULL if there is no successor.
 * @pre The node must be non-NULL.
 */
struct lwc_forwardlist_node* lwc_forwardlist_get_next(const struct lwc_forwardlist_node* node);

/**
 * @brief Counts the nodes in the list.
 * @param[in] self List to inspect.
 * @return The number of nodes in the list.
 */
size_t lwc_forwardlist_get_count(const struct lwc_forwardlist* self);

/**
 * @brief Checks whether the list is empty.
 * @param[in] self List to inspect.
 * @return true if the list contains no nodes, false otherwise.
 */
bool lwc_forwardlist_is_empty(const struct lwc_forwardlist* self);

/**
 * @brief Initializes a forward iterator at the head of the list.
 * @param[in] self List to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_forwardlist_get_iter(const struct lwc_forwardlist* self, struct lwc_forwardlist_iter* iter);

/**
 * @brief Returns the next node and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_forwardlist_get_iter().
 * @return The next node, or NULL when exhausted.
 * @note You may remove the returned node. Keep its saved successor linked
 *       and alive until traversal resumes.
 * @note An exhausted iterator continues to return NULL until reinitialized.
 */
struct lwc_forwardlist_node* lwc_forwardlist_iter_next(struct lwc_forwardlist_iter* iter);

#ifdef __cplusplus
}
#endif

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
 * @note LWC_FOREACH saves the next item before visiting the current one.
 *       You may remove the current item while its successor stays linked and alive.
 */
#define LWC_FORWARDLIST(list_type, item_type, node_member) \
	("lwc/tmpl/forwardlist.h", list_type, item_type, node_member, (), 0)

#endif /* LWC_FORWARDLIST_H */
