/**
 * @file
 * @brief Intrusive ordered N-ary tree operations.
 *
 * @note Each item embeds a node. Keep linked items at stable addresses and
 *       use a separate node for each simultaneous membership.
 * @note Initialize a new node with {0} or lwc_tree_init_node(). Insertion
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

/** @brief An intrusive tree with at most one root. */
struct lwc_tree {
	struct lwc_tree_node* root; /**< Root node, or NULL if empty. */
};

/** @brief Zero-initializes a struct lwc_tree. */
#define LWC_TREE_INITIALIZER { NULL }

/** @brief Zero-initializes a typed N-ary tree. */
#define LWC_TREE_TMPL_INITIALIZER { LWC_TREE_INITIALIZER }

/** @brief Depth-first traversal order, visiting children from first to last. */
enum lwc_tree_order {
	LWC_TREE_PREORDER, /**< Visit parents before their children. */
	LWC_TREE_POSTORDER /**< Visit parents after their children. */
};

/** @brief A nonrecursive iterator over a tree or subtree. */
struct lwc_tree_iter {
	struct lwc_tree_node* root; /**< Traversal boundary. */
	struct lwc_tree_node* next; /**< Next node, or NULL when exhausted. */
	enum lwc_tree_order order; /**< Order of visits. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty tree.
 * @param[out] self Tree to initialize.
 */
void lwc_tree_init(struct lwc_tree* self);

/**
 * @brief Initializes a detached leaf.
 * @param[out] node Node to initialize.
 * @pre The node must be new or no longer in use by any tree or subtree.
 * @note This overwrites all five links. Do not initialize a detached subtree
 *       root before reattaching it with its children.
 */
void lwc_tree_init_node(struct lwc_tree_node* node);

/**
 * @brief Empties the tree.
 * @param[in,out] self Tree to clear.
 * @note Clearing invalidates iterators and leaves all node links untouched.
 *       Reinitialize individual nodes before reusing them independently.
 */
void lwc_tree_clear(struct lwc_tree* self);

/**
 * @brief Sets the root of an empty tree.
 * @param[in,out] self Tree to update.
 * @param[in] node Initialized node or subtree root.
 * @return true on success, false if the tree is nonempty or node has a parent.
 * @pre The node must not be the root of another tree.
 */
bool lwc_tree_set_root(struct lwc_tree* self, struct lwc_tree_node* node);

/**
 * @brief Gets the root of the tree.
 * @param[in] self Tree to inspect.
 * @return The root, or NULL if empty.
 */
struct lwc_tree_node* lwc_tree_get_root(const struct lwc_tree* self);

/**
 * @brief Prepends a child to a parent.
 * @param[in,out] self Tree to update.
 * @param[in,out] parent Parent of the new child.
 * @param[in,out] node Initialized node or subtree to attach.
 * @return true on success, false if node has a parent or is the tree's root.
 * @pre The parent must belong to this tree. The node must not be another tree's root.
 */
bool lwc_tree_add_first_child(struct lwc_tree* self, struct lwc_tree_node* parent, struct lwc_tree_node* node);

/**
 * @brief Appends a child to a parent.
 * @param[in,out] self Tree to update.
 * @param[in,out] parent Parent of the new child.
 * @param[in,out] node Initialized node or subtree to attach.
 * @return true on success, false if node has a parent or is the tree's root.
 * @pre The parent must belong to this tree. The node must not be another tree's root.
 */
bool lwc_tree_add_last_child(struct lwc_tree* self, struct lwc_tree_node* parent, struct lwc_tree_node* node);

/**
 * @brief Inserts a sibling immediately before a node.
 * @param[in,out] self Tree to update.
 * @param[in,out] position Sibling that will follow the new node.
 * @param[in,out] node Initialized node or subtree to attach.
 * @return true on success, false if position is the root or node is already linked.
 * @pre The position must belong to this tree. The node must not be another tree's root.
 */
bool lwc_tree_insert_before(struct lwc_tree* self, struct lwc_tree_node* position, struct lwc_tree_node* node);

/**
 * @brief Inserts a sibling immediately after a node.
 * @param[in,out] self Tree to update.
 * @param[in,out] position Sibling that will precede the new node.
 * @param[in,out] node Initialized node or subtree to attach.
 * @return true on success, false if position is the root or node is already linked.
 * @pre The position must belong to this tree. The node must not be another tree's root.
 */
bool lwc_tree_insert_after(struct lwc_tree* self, struct lwc_tree_node* position, struct lwc_tree_node* node);

/**
 * @brief Detaches a node together with all its descendants.
 * @param[in,out] self Tree to update.
 * @param[in,out] node Root of the subtree to detach.
 * @pre The node must belong to this tree.
 * @note Detaching the root empties the tree. The detached node has no parent
 *       or siblings and keeps its children. No items are freed.
 */
void lwc_tree_detach(struct lwc_tree* self, struct lwc_tree_node* node);

/**
 * @brief Gets a node's parent.
 * @param[in] node Node to inspect.
 * @return The parent, or NULL at a root.
 */
struct lwc_tree_node* lwc_tree_get_parent(const struct lwc_tree_node* node);

/**
 * @brief Gets the first child.
 * @param[in] node Parent to inspect.
 * @return The first child, or NULL at a leaf.
 */
struct lwc_tree_node* lwc_tree_get_first_child(const struct lwc_tree_node* node);

/**
 * @brief Gets the last child.
 * @param[in] node Parent to inspect.
 * @return The last child, or NULL at a leaf.
 */
struct lwc_tree_node* lwc_tree_get_last_child(const struct lwc_tree_node* node);

/**
 * @brief Gets the previous sibling.
 * @param[in] node Node to inspect.
 * @return The previous sibling, or NULL if absent.
 */
struct lwc_tree_node* lwc_tree_get_prev_sibling(const struct lwc_tree_node* node);

/**
 * @brief Gets the next sibling.
 * @param[in] node Node to inspect.
 * @return The next sibling, or NULL if absent.
 */
struct lwc_tree_node* lwc_tree_get_next_sibling(const struct lwc_tree_node* node);

/**
 * @brief Gets a node's depth.
 * @param[in] node Node to inspect.
 * @return The number of parent links to the root, or zero at a root.
 */
size_t lwc_tree_get_depth(const struct lwc_tree_node* node);

/**
 * @brief Checks whether a node is a leaf.
 * @param[in] node Node to inspect.
 * @return true if the node has no children, false otherwise.
 */
bool lwc_tree_is_leaf(const struct lwc_tree_node* node);

/**
 * @brief Counts all nodes in the tree.
 * @param[in] self Tree to inspect.
 * @return The number of nodes, including the root.
 * @note Counting visits the whole tree in O(n) time so that subtree
 *       attachment and detachment can both take O(1) time.
 */
size_t lwc_tree_get_count(const struct lwc_tree* self);

/**
 * @brief Checks whether the tree is empty.
 * @param[in] self Tree to inspect.
 * @return true if the tree has no root, false otherwise.
 */
bool lwc_tree_is_empty(const struct lwc_tree* self);

/**
 * @brief Initializes a preorder iterator for the entire tree.
 * @param[in] self Tree to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_tree_get_iter(const struct lwc_tree* self, struct lwc_tree_iter* iter);

/**
 * @brief Initializes a postorder iterator for the entire tree.
 * @param[in] self Tree to traverse.
 * @param[out] iter Iterator to initialize.
 */
void lwc_tree_get_postorder_iter(const struct lwc_tree* self, struct lwc_tree_iter* iter);

/**
 * @brief Initializes an iterator restricted to a subtree.
 * @param[in] root Node to visit with its descendants, or NULL for an empty traversal.
 * @param[in] order Preorder or postorder.
 * @param[out] iter Iterator to initialize.
 * @note The iterator never visits siblings or ancestors of root.
 */
void lwc_tree_get_subtree_iter(struct lwc_tree_node* root, enum lwc_tree_order order,
		struct lwc_tree_iter* iter);

/**
 * @brief Returns the next node and advances the iterator.
 * @param[in,out] iter Initialized tree iterator.
 * @return The next node, or NULL when exhausted.
 * @note In postorder you may detach the returned node. All other structural
 *       changes invalidate the iterator. A full traversal uses O(1) extra
 *       space and takes O(n) time.
 */
struct lwc_tree_node* lwc_tree_iter_next(struct lwc_tree_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed N-ary tree for lwc/template.h.
 * @param tree_type Name of the tree type and prefix for its functions.
 * @param item_type Complete type of the items in the tree.
 * @param node_member Name of the embedded struct lwc_tree_node.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per tree type.
 * @code{.c}
 * #include <lwc/tree.h>
 *
 * struct device {
 *     const char* name;
 *     struct lwc_tree_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_TREE(device_tree, struct device, node)
 * #include <lwc/template.h>
 * @endcode
 * @note Generated functions use item pointers in place of node pointers.
 *       device_tree_from_node returns the enclosing item or NULL for a NULL node.
 *       Initialize each new node with {0} or device_tree_init_node(&item).
 * @note LWC_FOREACH visits items in preorder. Use device_tree_get_postorder_iter
 *       and device_tree_iter_next to detach items from the leaves up.
 */
#define LWC_TREE(tree_type, item_type, node_member) \
	("lwc/tmpl/tree.h", tree_type, item_type, node_member, (), 0)

#endif /* LWC_TREE_H */
