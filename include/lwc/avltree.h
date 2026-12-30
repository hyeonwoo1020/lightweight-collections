/**
 * @file
 * @brief Intrusive AVL tree with in-order traversal.
 *
 * @note The caller owns the items. Keep their addresses and keys stable
 *       while linked. Use a separate node for each simultaneous membership.
 * @note After each update, every balance factor is -1, 0 or 1.
 *       Updates use constant auxiliary space and never allocate or copy items.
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

/** @brief AVL tree storage, also used for caller-supplied string intern buckets. */
struct lwc_avltree {
	struct lwc_avltree_node* root; /**< Root node, or NULL if empty. */
	size_t count; /**< Number of linked nodes. */
};

/** @brief Zero-initializes a typed AVL tree. */
#define LWC_AVLTREE_INITIALIZER { { NULL, 0 } }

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
 * @note clear drops the root and resets the count without changing node links.
 *       During iteration you may remove the current item before advancing.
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
	("lwc/avltree.h", tree_type, item_type, node_member, key, 0)

#endif /* LWC_AVLTREE_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#include "internal/avltree.h"

#if !LWC_TMPL_IS_TUPLE(LWC_TMPL_ORDER_OPS)
#if LWC_TMPL_CAN_TRACE_KEY
#define LWC_TMPL_COLLECTION LWC_AVLTREE
#include "internal/key_error.h"
#undef LWC_TMPL_COLLECTION
#else
#error "LWC_AVLTREE requires an ordered key. Use a built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM."
#endif
#else

#define LWC_TMPL_TREE_PREFIX lwc_avltree
#include "internal/binary_tree.h"
#undef LWC_TMPL_TREE_PREFIX

#endif

#endif /* LWC_TMPL_GENERATE */
