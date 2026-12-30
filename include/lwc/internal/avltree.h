#ifndef LWC_INTERNAL_AVLTREE_H
#define LWC_INTERNAL_AVLTREE_H

#include "lwc/avltree.h"

/** @brief Forward iterator in key order. */
struct lwc_avltree_iter {
	struct lwc_avltree_node* next; /**< Next node to visit, or NULL when exhausted. */
};

#ifdef __cplusplus
extern "C" {
#endif

/* The caller checks uniqueness and supplies the empty child link or,
 * for the first node, the root link with a NULL parent. */
void lwc_avltree_insert(struct lwc_avltree* self, struct lwc_avltree_node* parent,
		struct lwc_avltree_node** link, struct lwc_avltree_node* node);
void lwc_avltree_remove(struct lwc_avltree* self, struct lwc_avltree_node* node);
struct lwc_avltree_node* lwc_avltree_get_first(const struct lwc_avltree* self);
struct lwc_avltree_node* lwc_avltree_get_last(const struct lwc_avltree* self);
struct lwc_avltree_node* lwc_avltree_get_next(const struct lwc_avltree_node* node);
struct lwc_avltree_node* lwc_avltree_get_prev(const struct lwc_avltree_node* node);

#ifdef __cplusplus
}
#endif

static inline void lwc_avltree_init(struct lwc_avltree* self) {
	self->root = NULL;
	self->count = 0;
}

static inline void lwc_avltree_get_iter(const struct lwc_avltree* self, struct lwc_avltree_iter* iter) {
	iter->next = lwc_avltree_get_first(self);
}

static inline struct lwc_avltree_node* lwc_avltree_iter_next(struct lwc_avltree_iter* iter) {
	struct lwc_avltree_node* node = iter->next;

	if(node != NULL)
		iter->next = lwc_avltree_get_next(node);

	return node;
}

#endif /* LWC_INTERNAL_AVLTREE_H */
