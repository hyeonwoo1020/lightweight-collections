/**
 * @file
 * @brief Intrusive ordered N-ary tree operations.
 *
 * @note Each item embeds a node. Keep linked items at stable addresses and
 *       use a separate node for each simultaneous membership.
 * @note Initialize a new node with {0} or the generated init_node function. Insertion
 *       accepts a single node or the root of a detached subtree. A node
 *       serving as another tree's root must be detached from that tree first.
 * @note All pointer arguments must be non-NULL unless explicitly stated.
 */
#ifndef LWC_TREE_H
#define LWC_TREE_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief A node with an ordered list of children. */
struct lwc_tree_node {
	struct lwc_tree_node* parent; /**< Parent, or NULL at a root. */
	struct lwc_tree_node* first_child; /**< First child, or NULL at a leaf. */
	struct lwc_tree_node* last_child; /**< Last child, or NULL at a leaf. */
	struct lwc_tree_node* prev_sibling; /**< Previous child of the same parent, or NULL. */
	struct lwc_tree_node* next_sibling; /**< Next child of the same parent, or NULL. */
};

/** @brief Depth-first traversal order, visiting children from first to last. */
enum lwc_tree_order {
	LWC_TREE_PREORDER, /**< Visit parents before their children. */
	LWC_TREE_POSTORDER /**< Visit parents after their children. */
};

/** @brief Zero-initializes a typed N-ary tree. */
#define LWC_TREE_TMPL_INITIALIZER { NULL }

/**
 * @brief Configures a typed N-ary tree for lwc/template.h.
 * @param tree_type Name of the tree type and prefix for its functions.
 * @param item_type Complete type of the items in the tree.
 * @param node_member Name of the embedded struct lwc_tree_node.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per tree type.
 * @code{.c}
 * #include <lwc/tree.h>
 *
 * struct item {
 *     int value;
 *     struct lwc_tree_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_TREE(item_tree, struct item, node)
 * #include <lwc/template.h>
 * @endcode
 * @note Generated functions use item pointers in place of node pointers.
 *       item_tree_from_node returns the enclosing item or NULL for a NULL node.
 *       Initialize each new node with {0} or item_tree_init_node(&one).
 * @note Parents and sibling positions must belong to the destination tree.
 *       detach preserves the subtree. clear drops the root without changing
 *       any links. Reinitialize nodes before reusing them individually.
 * @note LWC_FOREACH visits items in preorder. Use item_tree_get_postorder_iter
 *       and item_tree_iter_next to detach items from the leaves up.
 */
#define LWC_TREE(tree_type, item_type, node_member) \
	("lwc/tmpl/tree.h", tree_type, item_type, node_member, (), 0)

#endif /* LWC_TREE_H */
