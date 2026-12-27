/* Intentionally unguarded. Generate binary search tree operations for each tree type.
 * LWC_TMPL_TREE_INSERT links the node and rebalances the tree at the chosen position. */
#if !defined(LWC_TMPL_NODE_TYPE) || !defined(LWC_TMPL_TREE_INSERT)
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#include <stdbool.h>
#include <stddef.h>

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

	LWC_TMPL_TREE_INSERT(&lwc_self->tree, lwc_parent, lwc_link, &lwc_item->LWC_NODE_MEMBER);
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

#endif
