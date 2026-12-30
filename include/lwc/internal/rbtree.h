#ifndef LWC_INTERNAL_RBTREE_H
#define LWC_INTERNAL_RBTREE_H

#include "lwc/rbtree.h"

/** @brief An intrusive red-black tree. */
struct lwc_rbtree {
	struct lwc_rbtree_node* root; /**< Root node, or NULL if empty. */
	size_t count; /**< Number of linked nodes. */
};

/** @brief Forward iterator in key order. */
struct lwc_rbtree_iter {
	struct lwc_rbtree_node* next; /**< Next node to visit, or NULL when exhausted. */
};

#ifdef __cplusplus
extern "C" {
#endif

/* The caller checks uniqueness and supplies the empty child link or,
 * for the first node, the root link with a NULL parent. */
void lwc_rbtree_insert(struct lwc_rbtree* self, struct lwc_rbtree_node* parent,
		struct lwc_rbtree_node** link, struct lwc_rbtree_node* node);
void lwc_rbtree_remove(struct lwc_rbtree* self, struct lwc_rbtree_node* node);
struct lwc_rbtree_node* lwc_rbtree_get_first(const struct lwc_rbtree* self);
struct lwc_rbtree_node* lwc_rbtree_get_last(const struct lwc_rbtree* self);
struct lwc_rbtree_node* lwc_rbtree_get_next(const struct lwc_rbtree_node* node);
struct lwc_rbtree_node* lwc_rbtree_get_prev(const struct lwc_rbtree_node* node);

#ifdef __cplusplus
}
#endif

static inline void lwc_rbtree_init(struct lwc_rbtree* self) {
	self->root = NULL;
	self->count = 0;
}

static inline void lwc_rbtree_get_iter(const struct lwc_rbtree* self, struct lwc_rbtree_iter* iter) {
	iter->next = lwc_rbtree_get_first(self);
}

static inline struct lwc_rbtree_node* lwc_rbtree_iter_next(struct lwc_rbtree_iter* iter) {
	struct lwc_rbtree_node* node = iter->next;

	if(node != NULL)
		iter->next = lwc_rbtree_get_next(node);

	return node;
}

#endif /* LWC_INTERNAL_RBTREE_H */
