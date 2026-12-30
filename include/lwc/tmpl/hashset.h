/**
 * @file
 * @brief Generates a typed intrusive hash set for lwc/template.h.
 * @note Uses shared helpers for node conversion and dynamic hash table storage.
 * @see common/from_node.h, common/hash_dynamic.h
 */
#include "lwc/hashset.h"
#include "../internal/debug.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#elif !LWC_TMPL_IS_TUPLE(LWC_TMPL_HASH_OPS)
#if LWC_TMPL_CAN_TRACE_KEY
#define LWC_TMPL_COLLECTION LWC_HASHSET
#include "../internal/key_error.h"
#undef LWC_TMPL_COLLECTION
#elif LWC_DYNAMIC
#error "LWC_HASHSET_DYNAMIC requires a hashable key. Use a built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM."
#else
#error "LWC_HASHSET requires a hashable key. Use a built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM."
#endif
#else

typedef struct LWC_TYPE {
	struct lwc_hashset set;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_hashset_iter iter;
} LWC_NAME(_iter);

#define LWC_TMPL_HASHSET
#include "../internal/key_begin.h"

#define LWC_TMPL_NODE_TYPE struct lwc_hashset_node
#include "common/from_node.h"
#undef LWC_TMPL_NODE_TYPE

#if LWC_DYNAMIC
#include "common/hash_dynamic.h"
#else
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self,
		struct lwc_hashset_node** lwc_buckets, size_t lwc_bucket_count) {
	return lwc_hashset_init(&lwc_self->set, lwc_buckets, lwc_bucket_count);
}
#endif

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_hashset_clear(&lwc_self->set);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find_in_bucket)(struct lwc_hashset_node* lwc_node,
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

/**
 * @brief Inserts an item with a unique key.
 * @param[in,out] lwc_self Set to update.
 * @param[in,out] lwc_item Item containing an unlinked node.
 * @return true on success, false for a duplicate key or failed growth.
 * @note Failure leaves the set and item unchanged.
 */
static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	const LWC_NAME(_key_type)* lwc_key = &lwc_item->LWC_KEY_MEMBER;
	size_t lwc_hash;
	size_t lwc_index;

#if LWC_DYNAMIC
	if(lwc_self->set.bucket_count == 0)
		return false;

#else
	LWC_DEBUG_ASSERT(lwc_self->set.bucket_count > 0);
#endif
	lwc_hash = LWC_HASH_FN(*lwc_key);
	lwc_index = lwc_hash % lwc_self->set.bucket_count;
	if(LWC_NAME(_find_in_bucket)(lwc_self->set.buckets[lwc_index], lwc_key) != NULL)
		return false;

#if LWC_DYNAMIC
	if(lwc_self->set.count == lwc_self->set.bucket_count) {
		if(!LWC_NAME(_grow)(lwc_self))
			return false;

		lwc_index = lwc_hash % lwc_self->set.bucket_count;
	}

#endif
	return lwc_hashset_insert(&lwc_self->set, lwc_index, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	size_t lwc_hash;
	size_t lwc_index;

	LWC_DEBUG_ASSERT(lwc_self->set.bucket_count > 0);
	lwc_hash = LWC_HASH_FN(lwc_key);
	lwc_index = lwc_hash % lwc_self->set.bucket_count;

	return LWC_NAME(_find_in_bucket)(lwc_self->set.buckets[lwc_index], &lwc_key);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_hashset_remove(&lwc_self->set, &lwc_item->LWC_NODE_MEMBER);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_hashset_get_count(&lwc_self->set);
}

/**
 * @brief Gets the current number of buckets.
 * @param[in] lwc_self Set to inspect.
 * @return The bucket count.
 */
static inline size_t LWC_NAME(_get_bucket_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->set.bucket_count;
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_hashset_is_empty(&lwc_self->set);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_hashset_get_iter(&lwc_self->set, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_hashset_iter_next(&lwc_iter->iter));
}

#include "../internal/key_end.h"
#undef LWC_TMPL_HASHSET

#endif
