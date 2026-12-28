/**
 * @file
 * @brief Intrusive AVL tree with in-order traversal.
 *
 * @note The caller owns the items. Keep their addresses and keys stable
 *       while linked. Use a separate node for each simultaneous membership.
 * @note After each update, every balance factor is -1, 0 or 1.
 *       Updates use constant auxiliary space and never allocate or copy items.
 * @note The base API manages links and balancing. The typed template
 *       compares keys, rejects duplicates and finds insertion positions.
 */
#ifndef LWC_AVLTREE_H
#define LWC_AVLTREE_H

#include "lwc/foreach.h"
#include "lwc/key.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief A node embedded in an item to link it into a tree. */
struct lwc_avltree_node {
	struct lwc_avltree_node* parent; /**< Parent, or NULL at the root. */
	struct lwc_avltree_node* left; /**< Left child, or NULL. */
	struct lwc_avltree_node* right; /**< Right child, or NULL. */
	signed char balance; /**< Right subtree height minus left subtree height. */
};

/** @brief An intrusive AVL tree. */
struct lwc_avltree {
	struct lwc_avltree_node* root; /**< Root node, or NULL if empty. */
	size_t count; /**< Number of linked nodes. */
};

/** @brief Zero-initializes a struct lwc_avltree. */
#define LWC_AVLTREE_INITIALIZER { NULL, 0 }

/** @brief Zero-initializes a typed AVL tree. */
#define LWC_AVLTREE_TMPL_INITIALIZER { LWC_AVLTREE_INITIALIZER }

/** @brief Forward iterator in key order. */
struct lwc_avltree_iter {
	struct lwc_avltree_node* next; /**< Next node to visit, or NULL when exhausted. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty tree.
 * @param[out] self Tree to initialize.
 */
void lwc_avltree_init(struct lwc_avltree* self);

/**
 * @brief Empties the tree.
 * @param[in,out] self Tree to clear.
 * @note Clearing takes O(1) time, invalidates all iterators and leaves the
 *       old links untouched. Reinsert nodes before using their links again.
 */
void lwc_avltree_clear(struct lwc_avltree* self);

/**
 * @brief Links a node at an empty position and rebalances the tree.
 * @param[in,out] self Tree to update.
 * @param[in,out] parent Parent of the new node, or NULL for the root.
 * @param[in,out] link Address of the empty link at the insertion position.
 * @param[out] node Node to insert.
 * @pre The node must be unlinked. The caller must check key uniqueness
 *      and locate the correct position in key order.
 * @pre For an empty tree, pass NULL and `&self->root`. Otherwise parent must
 *      belong to the tree and link must be `&parent->left` or `&parent->right`.
 *      In both cases `*link` must be NULL.
 */
void lwc_avltree_insert(struct lwc_avltree* self, struct lwc_avltree_node* parent,
		struct lwc_avltree_node** link, struct lwc_avltree_node* node);

/**
 * @brief Unlinks a node and rebalances the tree.
 * @param[in,out] self Tree to update.
 * @param[in,out] node Node to remove.
 * @pre The node must belong to this tree.
 * @note Removal preserves the addresses of all remaining items.
 */
void lwc_avltree_remove(struct lwc_avltree* self, struct lwc_avltree_node* node);

/**
 * @brief Gets the first node in key order.
 * @param[in] self Tree to inspect.
 * @return The first node, or NULL if empty.
 */
struct lwc_avltree_node* lwc_avltree_get_first(const struct lwc_avltree* self);

/**
 * @brief Gets the last node in key order.
 * @param[in] self Tree to inspect.
 * @return The last node, or NULL if empty.
 */
struct lwc_avltree_node* lwc_avltree_get_last(const struct lwc_avltree* self);

/**
 * @brief Gets the successor in key order.
 * @param[in] node Current node.
 * @return The next node, or NULL if there is no successor.
 * @pre The node must be linked in a tree.
 */
struct lwc_avltree_node* lwc_avltree_get_next(const struct lwc_avltree_node* node);

/**
 * @brief Gets the predecessor in key order.
 * @param[in] node Current node.
 * @return The previous node, or NULL if there is no predecessor.
 * @pre The node must be linked in a tree.
 */
struct lwc_avltree_node* lwc_avltree_get_prev(const struct lwc_avltree_node* node);

/**
 * @brief Counts the nodes in the tree.
 * @param[in] self Tree to inspect.
 * @return The number of linked nodes.
 */
size_t lwc_avltree_get_count(const struct lwc_avltree* self);

/**
 * @brief Checks whether the tree is empty.
 * @param[in] self Tree to inspect.
 * @return true if the tree contains no nodes, false otherwise.
 */
bool lwc_avltree_is_empty(const struct lwc_avltree* self);

/**
 * @brief Initializes an iterator at the first node in key order.
 * @param[in] self Tree to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_avltree_get_iter(const struct lwc_avltree* self, struct lwc_avltree_iter* iter);

/**
 * @brief Returns the next node in key order and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_avltree_get_iter().
 * @return The next node, or NULL when exhausted.
 * @note The iterator saves the successor before returning. You may remove
 *       the returned node. Other changes to the tree invalidate the iterator.
 */
struct lwc_avltree_node* lwc_avltree_iter_next(struct lwc_avltree_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed AVL tree for lwc/template.h.
 * @param tree_type Name of the tree type and prefix for its functions.
 * @param item_type Complete type of the items in the tree.
 * @param node_member Name of the embedded struct lwc_avltree_node.
 * @param key Built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM matching the key member.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per tree type.
 * @code{.c}
 * #include <lwc/avltree.h>
 *
 * struct item {
 *     unsigned int key;
 *     struct lwc_avltree_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_AVLTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
 * #include <lwc/template.h>
 * @endcode
 * @note item_tree_insert takes an unlinked item and returns true on success.
 *       A duplicate key returns false and leaves both items and the tree unchanged.
 *       Pass a linked item to item_tree_remove, item_tree_get_prev and item_tree_get_next.
 * @note All searches take a key by value and return NULL if no item matches.
 *       The key comparator defines the order. item_tree_find returns an exact match.
 *       Built-in keys default to ascending order. Use _DESC for descending order.
 * @note item_tree_find_less returns the last item before the query.
 *       item_tree_find_greater returns the first item after the query.
 *       item_tree_find_less_equal and item_tree_find_greater_equal also
 *       accept the query itself and prefer an exact match when present.
 * @note Insertion, removal and lookup take O(log n) time for constant-time
 *       comparisons. A full traversal with LWC_FOREACH takes O(n) time.
 */
#define LWC_AVLTREE(tree_type, item_type, node_member, key) \
	("lwc/tmpl/avltree.h", tree_type, item_type, node_member, key, 0)

#endif /* LWC_AVLTREE_H */
