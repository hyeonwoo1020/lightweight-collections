#ifndef LWC_INTERNAL_TREE_H
#define LWC_INTERNAL_TREE_H

#include "lwc/tree.h"

/** @brief A nonrecursive iterator over a tree or subtree. */
struct lwc_tree_iter {
	struct lwc_tree_node* root; /**< Traversal boundary. */
	struct lwc_tree_node* next; /**< Next node, or NULL when exhausted. */
	enum lwc_tree_order order; /**< Order of visits. */
};

#ifdef __cplusplus
extern "C" {
#endif

bool lwc_tree_link_child(struct lwc_tree_node* root, struct lwc_tree_node* parent,
		struct lwc_tree_node* prev, struct lwc_tree_node* next, struct lwc_tree_node* node);
void lwc_tree_detach(struct lwc_tree_node** root, struct lwc_tree_node* node);
size_t lwc_tree_get_depth(const struct lwc_tree_node* node);
size_t lwc_tree_get_count(struct lwc_tree_node* root);
#ifdef LWC_ENABLE_DEBUG_CHECKS
bool lwc_tree_contains_node(struct lwc_tree_node* root, const struct lwc_tree_node* node);
#endif
void lwc_tree_get_subtree_iter(struct lwc_tree_node* root, enum lwc_tree_order order,
		struct lwc_tree_iter* iter);
struct lwc_tree_node* lwc_tree_iter_next(struct lwc_tree_iter* iter);

#ifdef __cplusplus
}
#endif

#endif /* LWC_INTERNAL_TREE_H */
