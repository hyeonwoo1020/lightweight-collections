/**
 * @file
 * @brief Generates a typed intrusive hash set for lwc/template.h.
 * @note Uses shared helpers for node conversion and dynamic hash table storage.
 * @see common/from_node.h, common/hash.h, common/hash_dynamic.h
 */
#include "../internal/hashtable.h"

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
	struct lwc_hashtable table;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_hashtable_iter iter;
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
	return lwc_hashtable_init(&lwc_self->table, lwc_buckets, lwc_bucket_count);
}
#endif

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_hashtable_clear(&lwc_self->table);
}

#include "common/hash.h"

/**
 * @brief Inserts an item with a unique key.
 * @param[in,out] lwc_self Set to update.
 * @param[in,out] lwc_item Item containing an unlinked node.
 * @return true on success, false for a duplicate key or failed growth.
 * @note Failure leaves the table and item unchanged.
 */
static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	const LWC_NAME(_key_type)* lwc_key = &lwc_item->LWC_KEY_MEMBER;
	size_t lwc_index;

	if(!LWC_NAME(_prepare_insert)(lwc_self, lwc_key, &lwc_index))
		return false;

	lwc_hashtable_link(&lwc_self->table, lwc_index, &lwc_item->LWC_NODE_MEMBER);
	return true;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_find)(const LWC_TYPE* lwc_self,
		LWC_NAME(_key_type) lwc_key) {
	return LWC_NAME(_lookup)(lwc_self, &lwc_key);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_hashtable_unlink(&lwc_self->table, &lwc_item->LWC_NODE_MEMBER);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->table.count;
}

/**
 * @brief Gets the current number of buckets.
 * @param[in] lwc_self Set to inspect.
 * @return The bucket count.
 */
static inline size_t LWC_NAME(_get_bucket_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->table.bucket_count;
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->table.count == 0;
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_hashtable_get_iter(&lwc_self->table, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_hashtable_iter_next(&lwc_iter->iter));
}

#include "../internal/key_end.h"
#undef LWC_TMPL_HASHSET

#endif
