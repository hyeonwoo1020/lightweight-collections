/* Intentionally unguarded. Generate shared set and map operations. */
#if !defined(LWC_TMPL_HASHSET) && !defined(LWC_TMPL_HASHMAP)
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#include "../../internal/debug.h"
#include "../../internal/hashtable.h"

#ifdef LWC_TMPL_HASHMAP
#define LWC_TMPL_HASH_ITEM LWC_NAME(_entry)
#else
#define LWC_TMPL_HASH_ITEM LWC_ITEM_TYPE
#endif

/* Insertion already has the bucket index and can reuse the hash after growth. */
static inline LWC_TMPL_HASH_ITEM* LWC_NAME(_find_in_bucket)(struct lwc_hashset_node* lwc_node,
		const LWC_NAME(_key_type)* lwc_key) {
	LWC_TMPL_HASH_ITEM* lwc_item;

	while(lwc_node != NULL) {
#ifdef LWC_TMPL_HASHMAP
		/* The bucket link is the first member of each map entry. */
		lwc_item = (LWC_NAME(_entry)*)(void*)lwc_node;
#else
		lwc_item = LWC_NAME(_from_node)(lwc_node);
#endif
		if(LWC_MATCH_FN(lwc_item->LWC_KEY_MEMBER, *lwc_key) == LWC_MATCH_VALUE) {
			return lwc_item;
		}

		lwc_node = lwc_node->next;
	}

	return NULL;
}

static inline LWC_TMPL_HASH_ITEM* LWC_NAME(_lookup)(const LWC_TYPE* lwc_self,
		const LWC_NAME(_key_type)* lwc_key) {
	size_t lwc_hash;
	size_t lwc_index;

	LWC_DEBUG_ASSERT(lwc_self->table.bucket_count > 0);
	lwc_hash = LWC_HASH_FN(*lwc_key);
	lwc_index = lwc_hash % lwc_self->table.bucket_count;
	return LWC_NAME(_find_in_bucket)(lwc_self->table.buckets[lwc_index], lwc_key);
}

#undef LWC_TMPL_HASH_ITEM

/* Reject duplicates before allocating. Dynamic maps have one slot per bucket. */
static inline bool LWC_NAME(_prepare_insert)(LWC_TYPE* lwc_self,
		const LWC_NAME(_key_type)* lwc_key, size_t* lwc_index) {
	size_t lwc_hash;

#if LWC_DYNAMIC
	if(lwc_self->table.bucket_count == 0)
		return false;

#elif defined(LWC_TMPL_HASHMAP)
	if(lwc_self->table.count == lwc_self->capacity)
		return false;

#else
	LWC_DEBUG_ASSERT(lwc_self->table.bucket_count > 0);
#endif
	lwc_hash = LWC_HASH_FN(*lwc_key);
	*lwc_index = lwc_hash % lwc_self->table.bucket_count;
	if(LWC_NAME(_find_in_bucket)(lwc_self->table.buckets[*lwc_index], lwc_key) != NULL)
		return false;

#if LWC_DYNAMIC
	if(lwc_self->table.count == lwc_self->table.bucket_count) {
		if(!LWC_NAME(_grow)(lwc_self)) {
			return false;
		}

		*lwc_index = lwc_hash % lwc_self->table.bucket_count;
	}

#endif
	return true;
}

#endif
