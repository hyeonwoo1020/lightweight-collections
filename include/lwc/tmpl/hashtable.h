/**
 * @file
 * @brief Generates a typed intrusive hash table for lwc/template.h.
 */
#include "lwc/hashtable.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#define LWC_TMPL_KEY_TYPE(type, member, hash_fn, match_fn, match_value, compare_fn) type
#define LWC_TMPL_KEY_MEMBER(type, member, hash_fn, match_fn, match_value, compare_fn) member
#define LWC_TMPL_HASH_FN(type, member, hash_fn, match_fn, match_value, compare_fn) hash_fn
#define LWC_TMPL_MATCH_FN(type, member, hash_fn, match_fn, match_value, compare_fn) match_fn
#define LWC_TMPL_MATCH_VALUE(type, member, hash_fn, match_fn, match_value, compare_fn) match_value

#define LWC_KEY_TYPE LWC_TMPL_APPLY(LWC_TMPL_KEY_TYPE, LWC_OPTIONS)
#define LWC_KEY_MEMBER LWC_TMPL_APPLY(LWC_TMPL_KEY_MEMBER, LWC_OPTIONS)
#define LWC_HASH_FN LWC_TMPL_APPLY(LWC_TMPL_HASH_FN, LWC_OPTIONS)
#define LWC_MATCH_FN LWC_TMPL_APPLY(LWC_TMPL_MATCH_FN, LWC_OPTIONS)
#define LWC_MATCH_VALUE LWC_TMPL_APPLY(LWC_TMPL_MATCH_VALUE, LWC_OPTIONS)

typedef struct LWC_TYPE {
	struct lwc_hashtable table;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_hashtable_iter iter;
} LWC_NAME(_iter);

/* Qualifying the typedef also works when the key is a pointer. */
typedef LWC_KEY_TYPE LWC_NAME(_key_type);

static inline LWC_ITEM_TYPE* LWC_NAME(_from_node)(struct lwc_hashtable_node* lwc_node) {
	void* lwc_item;

	if(lwc_node == NULL)
		return NULL;

	lwc_item = (char*)lwc_node - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER);
	return (LWC_ITEM_TYPE*)lwc_item;
}

static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self,
		struct lwc_hashtable_node** lwc_buckets, size_t lwc_bucket_count) {
	return lwc_hashtable_init(&lwc_self->table, lwc_buckets, lwc_bucket_count);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_hashtable_clear(&lwc_self->table);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find_in_bucket)(struct lwc_hashtable_node* lwc_node,
		const LWC_NAME(_key_type)* lwc_key) {
	LWC_ITEM_TYPE* lwc_item;

	while(lwc_node != NULL) {
		lwc_item = LWC_NAME(_from_node)(lwc_node);
		if(LWC_MATCH_FN(lwc_item->LWC_KEY_MEMBER, *lwc_key) == LWC_MATCH_VALUE)
			return lwc_item;

		lwc_node = lwc_node->next;
	}

	return NULL;
}

static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	const LWC_NAME(_key_type)* lwc_key = &lwc_item->LWC_KEY_MEMBER;
	size_t lwc_hash = LWC_HASH_FN(*lwc_key);
	size_t lwc_index = lwc_hash % lwc_self->table.bucket_count;

	if(LWC_NAME(_find_in_bucket)(lwc_self->table.buckets[lwc_index], lwc_key) != NULL)
		return false;

	return lwc_hashtable_insert(&lwc_self->table, lwc_index, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	size_t lwc_hash = LWC_HASH_FN(lwc_key);
	size_t lwc_index = lwc_hash % lwc_self->table.bucket_count;

	return LWC_NAME(_find_in_bucket)(lwc_self->table.buckets[lwc_index], &lwc_key);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_hashtable_remove(&lwc_self->table, &lwc_item->LWC_NODE_MEMBER);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_hashtable_get_count(&lwc_self->table);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_hashtable_is_empty(&lwc_self->table);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_hashtable_get_iter(&lwc_self->table, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_hashtable_iter_next(&lwc_iter->iter));
}

#undef LWC_MATCH_VALUE
#undef LWC_MATCH_FN
#undef LWC_HASH_FN
#undef LWC_KEY_MEMBER
#undef LWC_KEY_TYPE
#undef LWC_TMPL_MATCH_VALUE
#undef LWC_TMPL_MATCH_FN
#undef LWC_TMPL_HASH_FN
#undef LWC_TMPL_KEY_MEMBER
#undef LWC_TMPL_KEY_TYPE

#endif
