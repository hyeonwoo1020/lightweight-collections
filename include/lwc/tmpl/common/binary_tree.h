/* Intentionally unguarded. Generate a typed binary search tree for each
 * inclusion, using the selected tree's node type and balancing operations. */
#if !defined(LWC_TMPL_APPLY) || !defined(LWC_TMPL_TREE_PREFIX)
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#include <stdbool.h>
#include <stddef.h>

#define LWC_TMPL_TREE_NAME(suffix) LWC_TMPL_CONCAT(LWC_TMPL_TREE_PREFIX, suffix)

typedef struct LWC_TYPE {
	struct LWC_TMPL_TREE_PREFIX tree;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct LWC_TMPL_TREE_NAME(_iter) iter;
} LWC_NAME(_iter);

#include "../../internal/key_begin.h"

#define LWC_TMPL_NODE_TYPE struct LWC_TMPL_TREE_NAME(_node)
#include "from_node.h"

static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	LWC_TMPL_NODE_TYPE** lwc_link = &lwc_self->tree.root;
	LWC_TMPL_NODE_TYPE* lwc_parent = NULL;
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

	LWC_TMPL_TREE_NAME(_insert)(&lwc_self->tree, lwc_parent, lwc_link, &lwc_item->LWC_NODE_MEMBER);
	return true;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	LWC_TMPL_NODE_TYPE* lwc_node = lwc_self->tree.root;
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
	LWC_TMPL_NODE_TYPE* lwc_node = lwc_self->tree.root;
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

#undef LWC_TMPL_NODE_TYPE

#include "../../internal/key_end.h"

static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	LWC_TMPL_TREE_NAME(_init)(&lwc_self->tree);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	LWC_TMPL_TREE_NAME(_clear)(&lwc_self->tree);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	LWC_TMPL_TREE_NAME(_remove)(&lwc_self->tree, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(LWC_TMPL_TREE_NAME(_get_first)(&lwc_self->tree));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(LWC_TMPL_TREE_NAME(_get_last)(&lwc_self->tree));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_next)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(LWC_TMPL_TREE_NAME(_get_next)(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(LWC_TMPL_TREE_NAME(_get_prev)(&lwc_item->LWC_NODE_MEMBER));
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return LWC_TMPL_TREE_NAME(_get_count)(&lwc_self->tree);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return LWC_TMPL_TREE_NAME(_is_empty)(&lwc_self->tree);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	LWC_TMPL_TREE_NAME(_get_iter)(&lwc_self->tree, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(LWC_TMPL_TREE_NAME(_iter_next)(&lwc_iter->iter));
}

#undef LWC_TMPL_TREE_NAME

#endif
