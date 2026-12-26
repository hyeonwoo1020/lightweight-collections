/**
 * @file
 * @brief Generates a typed intrusive AVL tree for lwc/template.h.
 */
#include "lwc/avltree.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#define LWC_TMPL_KEY_TYPE(type, member, hash_fn, match_fn, match_value, compare_fn) type
#define LWC_TMPL_KEY_MEMBER(type, member, hash_fn, match_fn, match_value, compare_fn) member
#define LWC_TMPL_COMPARE_FN(type, member, hash_fn, match_fn, match_value, compare_fn) compare_fn

#define LWC_KEY_TYPE LWC_TMPL_APPLY(LWC_TMPL_KEY_TYPE, LWC_OPTIONS)
#define LWC_KEY_MEMBER LWC_TMPL_APPLY(LWC_TMPL_KEY_MEMBER, LWC_OPTIONS)
#define LWC_COMPARE_FN LWC_TMPL_APPLY(LWC_TMPL_COMPARE_FN, LWC_OPTIONS)

typedef struct LWC_TYPE {
	struct lwc_avltree tree;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_avltree_iter iter;
} LWC_NAME(_iter);

typedef LWC_KEY_TYPE LWC_NAME(_key_type);

static inline LWC_ITEM_TYPE* LWC_NAME(_from_node)(struct lwc_avltree_node* lwc_node) {
	void* lwc_item;

	if(lwc_node == NULL)
		return NULL;

	lwc_item = (char*)lwc_node - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER);
	return (LWC_ITEM_TYPE*)lwc_item;
}

static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	lwc_avltree_init(&lwc_self->tree);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_avltree_clear(&lwc_self->tree);
}

static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_avltree_node** lwc_link = &lwc_self->tree.root;
	struct lwc_avltree_node* lwc_parent = NULL;
	const LWC_NAME(_key_type)* lwc_key = &lwc_item->LWC_KEY_MEMBER;
	LWC_ITEM_TYPE* lwc_current;
	int lwc_cmp;

	while(*lwc_link != NULL) {
		lwc_parent = *lwc_link;
		lwc_current = LWC_NAME(_from_node)(lwc_parent);
		lwc_cmp = LWC_COMPARE_FN(*lwc_key, lwc_current->LWC_KEY_MEMBER);
		if(lwc_cmp == 0)
			return false;

		lwc_link = lwc_cmp < 0 ? &lwc_parent->left : &lwc_parent->right;
	}

	lwc_avltree_insert(&lwc_self->tree, lwc_parent, lwc_link, &lwc_item->LWC_NODE_MEMBER);
	return true;
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_avltree_remove(&lwc_self->tree, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	struct lwc_avltree_node* lwc_node = lwc_self->tree.root;
	LWC_ITEM_TYPE* lwc_item;
	int lwc_cmp;

	while(lwc_node != NULL) {
		lwc_item = LWC_NAME(_from_node)(lwc_node);
		lwc_cmp = LWC_COMPARE_FN(lwc_key, lwc_item->LWC_KEY_MEMBER);
		if(lwc_cmp == 0)
			return lwc_item;

		lwc_node = lwc_cmp < 0 ? lwc_node->left : lwc_node->right;
	}

	return NULL;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_bound)(const LWC_TYPE* lwc_self,
		const LWC_NAME(_key_type)* lwc_key, bool lwc_less, bool lwc_inclusive) {
	struct lwc_avltree_node* lwc_node = lwc_self->tree.root;
	LWC_ITEM_TYPE* lwc_candidate = NULL;
	LWC_ITEM_TYPE* lwc_item;
	int lwc_cmp;

	while(lwc_node != NULL) {
		lwc_item = LWC_NAME(_from_node)(lwc_node);
		lwc_cmp = LWC_COMPARE_FN(*lwc_key, lwc_item->LWC_KEY_MEMBER);
		if(lwc_cmp < 0) {
			if(!lwc_less)
				lwc_candidate = lwc_item;

			lwc_node = lwc_node->left;
		} else if(lwc_cmp > 0) {
			if(lwc_less)
				lwc_candidate = lwc_item;

			lwc_node = lwc_node->right;
		} else if(lwc_inclusive) {
			return lwc_item;
		} else {
			lwc_node = lwc_less ? lwc_node->left : lwc_node->right;
		}
	}

	return lwc_candidate;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find_less)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	return LWC_NAME(_bound)(lwc_self, &lwc_key, true, false);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find_less_equal)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	return LWC_NAME(_bound)(lwc_self, &lwc_key, true, true);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find_greater_equal)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	return LWC_NAME(_bound)(lwc_self, &lwc_key, false, true);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find_greater)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	return LWC_NAME(_bound)(lwc_self, &lwc_key, false, false);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_avltree_get_first(&lwc_self->tree));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_avltree_get_last(&lwc_self->tree));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_next)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_avltree_get_next(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_avltree_get_prev(&lwc_item->LWC_NODE_MEMBER));
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_avltree_get_count(&lwc_self->tree);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_avltree_is_empty(&lwc_self->tree);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_avltree_get_iter(&lwc_self->tree, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_avltree_iter_next(&lwc_iter->iter));
}

#undef LWC_COMPARE_FN
#undef LWC_KEY_MEMBER
#undef LWC_KEY_TYPE
#undef LWC_TMPL_COMPARE_FN
#undef LWC_TMPL_KEY_MEMBER
#undef LWC_TMPL_KEY_TYPE

#endif
