/**
 * @file
 * @brief Intrusive hash set with separate chaining.
 *
 * @note The caller owns the items and supplies the bucket array for LWC_HASHSET.
 *       Keep item addresses and keys stable while in use. Use a separate node for each set
 *       an item belongs to at the same time.
 * @note The base API manages buckets and links. The typed template generates
 *       operations that hash keys, find items and reject duplicate keys.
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

/** @brief An intrusive hash set backed by an array of bucket heads. */
struct lwc_hashset {
	struct lwc_hashset_node** buckets; /**< Array of bucket heads. */
	size_t bucket_count; /**< Number of buckets. */
	size_t count; /**< Number of linked nodes. */
};

/**
 * @brief Zero-initializes a struct lwc_hashset.
 * @note Call lwc_hashset_init() to set up the buckets before use.
 */
#define LWC_HASHSET_INITIALIZER { NULL, 0, 0 }

/**
 * @brief Zero-initializes a typed hash set.
 * @note Call the generated init function to set up the buckets before use.
 */
#define LWC_HASHSET_TMPL_INITIALIZER { LWC_HASHSET_INITIALIZER }

/** @brief Forward iterator over the buckets of a hash set. */
struct lwc_hashset_iter {
	const struct lwc_hashset* set; /**< Set being traversed. */
	size_t next_bucket; /**< Index of the next bucket to inspect. */
	struct lwc_hashset_node* next; /**< Next node in the current bucket. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty hash set.
 * @param[out] self Set to initialize.
 * @param[out] buckets Array of bucket heads to initialize.
 * @param[in] bucket_count Number of elements in the array.
 * @return true on success, false if the array is NULL or the bucket count is zero.
 * @note On failure the set and array are unchanged. The number of buckets
 *       does not limit the number of items.
 */
bool lwc_hashset_init(struct lwc_hashset* self, struct lwc_hashset_node** buckets, size_t bucket_count);

/**
 * @brief Empties the set.
 * @param[in,out] self Set to clear.
 * @note Clearing takes O(bucket_count) time and invalidates all iterators.
 *       It leaves old links untouched. You may reinsert the nodes, but do
 *       not follow their old links or remove them from the cleared set.
 */
void lwc_hashset_clear(struct lwc_hashset* self);

/**
 * @brief Prepends a node to a bucket.
 * @param[in,out] self Set to update.
 * @param[in] index Bucket index computed as `hash % self->bucket_count`.
 * @param[in,out] node Node to insert.
 * @return true on success, false if the index is out of range.
 * @pre The node must not belong to any set.
 * @note The caller is responsible for checking key uniqueness before insertion.
 */
bool lwc_hashset_insert(struct lwc_hashset* self, size_t index, struct lwc_hashset_node* node);

/**
 * @brief Removes a node from the set.
 * @param[in,out] self Set to update.
 * @param[in,out] node Node to unlink.
 * @pre The node must belong to this set.
 * @note Removal takes O(1) time and does not free the item.
 */
void lwc_hashset_remove(struct lwc_hashset* self, struct lwc_hashset_node* node);

/**
 * @brief Counts the nodes in the set.
 * @param[in] self Set to inspect.
 * @return The number of nodes in the set.
 */
size_t lwc_hashset_get_count(const struct lwc_hashset* self);

/**
 * @brief Checks whether the set is empty.
 * @param[in] self Set to inspect.
 * @return true if the set contains no nodes, false otherwise.
 */
bool lwc_hashset_is_empty(const struct lwc_hashset* self);

/**
 * @brief Initializes an iterator at the start of the set.
 * @param[in] self Set to traverse.
 * @param[out] iter Iterator to initialize.
 * @note Traversal visits buckets in increasing index order, newest node first
 *       within each bucket. A full traversal takes O(bucket_count + count) time.
 */
void lwc_hashset_get_iter(const struct lwc_hashset* self, struct lwc_hashset_iter* iter);

/**
 * @brief Returns the next node and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_hashset_get_iter().
 * @return The next node, or NULL when exhausted.
 * @note You may remove the returned node before advancing. Other structural
 *       changes invalidate the iterator.
 */
struct lwc_hashset_node* lwc_hashset_iter_next(struct lwc_hashset_iter* iter);

#ifdef __cplusplus
}
#endif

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
	("lwc/tmpl/hashset.h", set_type, item_type, node_member, key, 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures an intrusive hash set that grows its bucket array automatically.
 * @param set_type Name of the set type and prefix for its functions.
 * @param item_type Complete type of the items in the set.
 * @param node_member Name of the embedded struct lwc_hashset_node.
 * @param key Built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM matching the key member.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note init(self, bucket_count) allocates the buckets. Inserting a new key
 *       doubles the bucket count before the load factor would exceed one.
 *       Rehashing takes O(n) for constant-time hashes and preserves item addresses.
 *       Removal and clear keep the buckets. Call fini(self) to release them.
 */
#define LWC_HASHSET_DYNAMIC(set_type, item_type, node_member, key) \
	("lwc/tmpl/hashset.h", set_type, item_type, node_member, key, 1)
#endif

#endif /* LWC_HASHSET_H */
