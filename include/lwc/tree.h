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
#define LWC_TREE_INITIALIZER { NULL }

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
 *
 * @par Generated API
 * @code{.c}
 * void item_tree_init(item_tree* self);
 * void item_tree_init_node(struct item* item);
 * void item_tree_clear(item_tree* self);
 *
 * bool item_tree_set_root(item_tree* self, struct item* item);
 * struct item* item_tree_get_root(const item_tree* self);
 * bool item_tree_add_first_child(item_tree* self, struct item* parent, struct item* item);
 * bool item_tree_add_last_child(item_tree* self, struct item* parent, struct item* item);
 * bool item_tree_insert_before(item_tree* self, struct item* position, struct item* item);
 * bool item_tree_insert_after(item_tree* self, struct item* position, struct item* item);
 * void item_tree_detach(item_tree* self, struct item* item);
 *
 * struct item* item_tree_get_parent(const struct item* item);
 * struct item* item_tree_get_first_child(const struct item* item);
 * struct item* item_tree_get_last_child(const struct item* item);
 * struct item* item_tree_get_prev_sibling(const struct item* item);
 * struct item* item_tree_get_next_sibling(const struct item* item);
 * struct item* item_tree_from_node(struct lwc_tree_node* node);
 *
 * size_t item_tree_get_depth(const struct item* item);
 * bool item_tree_is_leaf(const struct item* item);
 *
 * size_t item_tree_get_count(const item_tree* self);
 * bool item_tree_is_empty(const item_tree* self);
 *
 * void item_tree_get_iter(const item_tree* self, item_tree_iter* iter);
 * void item_tree_get_postorder_iter(const item_tree* self, item_tree_iter* iter);
 * void item_tree_get_subtree_iter(struct item* root, enum lwc_tree_order order,
 *         item_tree_iter* iter);
 * struct item* item_tree_iter_next(item_tree_iter* iter);
 * @endcode
 *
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
	("lwc/tree.h", tree_type, item_type, node_member, (), 0)

#endif /* LWC_TREE_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#include "internal/tree.h"
#include "internal/debug.h"

typedef struct LWC_TYPE {
	struct lwc_tree_node* root;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_tree_iter iter;
} LWC_NAME(_iter);

#define LWC_TMPL_NODE_TYPE struct lwc_tree_node
#include "internal/from_node.h"
#undef LWC_TMPL_NODE_TYPE

static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	lwc_self->root = NULL;
}

static inline void LWC_NAME(_init_node)(LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_item->LWC_NODE_MEMBER;

	lwc_node->parent = NULL;
	lwc_node->first_child = NULL;
	lwc_node->last_child = NULL;
	lwc_node->prev_sibling = NULL;
	lwc_node->next_sibling = NULL;
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	LWC_NAME(_init)(lwc_self);
}

static inline bool LWC_NAME(_set_root)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	if(lwc_self->root != NULL)
		return false;

	LWC_DEBUG_ASSERT(lwc_item != NULL);
	if(lwc_item->LWC_NODE_MEMBER.parent != NULL)
		return false;

	lwc_self->root = &lwc_item->LWC_NODE_MEMBER;
	return true;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_root)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_self->root);
}

static inline bool LWC_NAME(_add_first_child)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_parent, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_parent->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(lwc_self->root, lwc_node));
	return lwc_tree_link_child(lwc_self->root, lwc_node, NULL, lwc_node->first_child,
			&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_add_last_child)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_parent, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_parent->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(lwc_self->root, lwc_node));
	return lwc_tree_link_child(lwc_self->root, lwc_node, lwc_node->last_child, NULL,
			&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_insert_before)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_position->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(lwc_self->root, lwc_node));
	return lwc_tree_link_child(lwc_self->root, lwc_node->parent, lwc_node->prev_sibling, lwc_node,
			&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_insert_after)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_tree_node* lwc_node = &lwc_position->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(lwc_tree_contains_node(lwc_self->root, lwc_node));
	return lwc_tree_link_child(lwc_self->root, lwc_node->parent, lwc_node, lwc_node->next_sibling,
			&lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_detach)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_tree_detach(&lwc_self->root, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_parent)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.parent);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first_child)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.first_child);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last_child)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.last_child);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev_sibling)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.prev_sibling);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_next_sibling)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.next_sibling);
}

static inline size_t LWC_NAME(_get_depth)(const LWC_ITEM_TYPE* lwc_item) {
	return lwc_tree_get_depth(&lwc_item->LWC_NODE_MEMBER);
}

static inline bool LWC_NAME(_is_leaf)(const LWC_ITEM_TYPE* lwc_item) {
	return lwc_item->LWC_NODE_MEMBER.first_child == NULL;
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_tree_get_count(lwc_self->root);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->root == NULL;
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_tree_get_subtree_iter(lwc_self->root, LWC_TREE_PREORDER, &lwc_iter->iter);
}

static inline void LWC_NAME(_get_postorder_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_tree_get_subtree_iter(lwc_self->root, LWC_TREE_POSTORDER, &lwc_iter->iter);
}

static inline void LWC_NAME(_get_subtree_iter)(LWC_ITEM_TYPE* lwc_root, enum lwc_tree_order lwc_order,
		LWC_NAME(_iter)* lwc_iter) {
	lwc_tree_get_subtree_iter(lwc_root == NULL ? NULL : &lwc_root->LWC_NODE_MEMBER,
			lwc_order, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_tree_iter_next(&lwc_iter->iter));
}

#endif /* LWC_TMPL_GENERATE */
