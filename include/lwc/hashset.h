/**
 * @file
 * @brief Intrusive hash set with separate chaining.
 *
 * @note The caller owns the items and supplies the bucket array for LWC_HASHSET.
 *       Keep item addresses and keys stable while in use. Use a separate node for each set
 *       an item belongs to at the same time.
 */
#ifndef LWC_HASHSET_H
#define LWC_HASHSET_H

#include "lwc/foreach.h"
#include "lwc/key.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief A node embedded in an item to link it into a bucket. */
struct lwc_hashset_node {
	struct lwc_hashset_node* next; /**< Next node in this bucket, or NULL. */
	struct lwc_hashset_node** prev_next; /**< Bucket head or previous node's next field pointing here. */
};

/**
 * @brief Zero-initializes a typed hash set.
 * @note Call the generated init function to set up the buckets before use.
 */
#define LWC_HASHSET_INITIALIZER { { NULL, 0, 0 } }

/**
 * @brief Configures a typed hash set for lwc/template.h.
 * @param set_type Name of the set type and prefix for its functions.
 * @param item_type Complete type of the items in the set.
 * @param node_member Name of the embedded struct lwc_hashset_node.
 * @param key Built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM matching the key member.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per set type.
 * @code{.c}
 * #include <lwc/hashset.h>
 *
 * struct item {
 *     unsigned int key;
 *     struct lwc_hashset_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, node, LWC_KEY_UINT(key))
 * #include <lwc/template.h>
 * @endcode
 *
 * @par Generated API
 * @code{.c}
 * bool item_set_init(item_set* self, struct lwc_hashset_node** buckets, size_t bucket_count);
 * void item_set_clear(item_set* self);
 *
 * bool item_set_insert(item_set* self, struct item* item);
 * void item_set_remove(item_set* self, struct item* item);
 * struct item* item_set_find(const item_set* self, unsigned int key);
 * struct item* item_set_from_node(struct lwc_hashset_node* node);
 *
 * size_t item_set_get_count(const item_set* self);
 * size_t item_set_get_bucket_count(const item_set* self);
 * bool item_set_is_empty(const item_set* self);
 *
 * void item_set_get_iter(const item_set* self, item_set_iter* iter);
 * struct item* item_set_iter_next(item_set_iter* iter);
 * @endcode
 *
 * @note item_set_init requires a non-NULL bucket array and a positive bucket
 *       count. Initialization and clearing reset the bucket heads.
 * @note Iteration visits buckets in index order, newest item first within
 *       each bucket. You may remove the current item before advancing.
 * @note item_set_insert and item_set_remove take item pointers. The node
 *       must be unlinked before insertion and belong to the set on removal.
 *       A duplicate key returns false and leaves both the set and item unchanged.
 * @note item_set_find takes a key by value. Both item_set_find and
 *       item_set_iter_next return an item pointer or NULL.
 * @note item_set_from_node accepts the selected node of a live item or NULL
 *       and returns the enclosing item or NULL, respectively.
 * @note Lookup and insertion take O(1) on average with well-distributed
 *       hashes and bounded load, or O(n) in the worst case.
 */
#define LWC_HASHSET(set_type, item_type, node_member, key) \
	("lwc/hashset.h", set_type, item_type, node_member, key, 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures an intrusive hash set that grows its bucket array automatically.
 * @param set_type Name of the set type and prefix for its functions.
 * @param item_type Complete type of the items in the set.
 * @param node_member Name of the embedded struct lwc_hashset_node.
 * @param key Built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM matching the key member.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 *
 * @par Dynamic variant
 * For the LWC_HASHSET example above, this variant replaces init and adds fini.
 * @code{.c}
 * bool item_set_init(item_set* self, size_t bucket_count);
 * void item_set_fini(item_set* self);
 * @endcode
 *
 * @note init(self, bucket_count) allocates the buckets. Inserting a new key
 *       doubles the bucket count before the load factor would exceed one.
 *       Rehashing takes O(n) for constant-time hashes and preserves item addresses.
 *       Removal and clear keep the buckets. Call fini(self) to release them.
 */
#define LWC_HASHSET_DYNAMIC(set_type, item_type, node_member, key) \
	("lwc/hashset.h", set_type, item_type, node_member, key, 1)
#endif

#endif /* LWC_HASHSET_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#include "internal/hashtable.h"

#if !LWC_TMPL_IS_TUPLE(LWC_TMPL_HASH_OPS)
#if LWC_TMPL_CAN_TRACE_KEY
#define LWC_TMPL_COLLECTION LWC_HASHSET
#include "internal/key_error.h"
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
#include "internal/key_begin.h"

#define LWC_TMPL_NODE_TYPE struct lwc_hashset_node
#include "internal/from_node.h"
#undef LWC_TMPL_NODE_TYPE

#if LWC_DYNAMIC
#include "internal/hash_dynamic.h"
#else
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self,
		struct lwc_hashset_node** lwc_buckets, size_t lwc_bucket_count) {
	return lwc_hashtable_init(&lwc_self->table, lwc_buckets, lwc_bucket_count);
}
#endif

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_hashtable_clear(&lwc_self->table);
}

#include "internal/hash.h"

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

#include "internal/key_end.h"
#undef LWC_TMPL_HASHSET

#endif

#endif /* LWC_TMPL_GENERATE */
