/**
 * @file
 * @brief Intrusive hash table with separate chaining.
 *
 * @note The caller owns the bucket array and the items. Keep their addresses
 *       and the keys stable while in use. Use a separate node for each table
 *       an item belongs to at the same time.
 * @note The base API manages buckets and links. The typed template generates
 *       operations that hash keys, find items and reject duplicate keys.
 */
#ifndef LWC_HASHTABLE_H
#define LWC_HASHTABLE_H

#include "lwc/foreach.h"
#include "lwc/key.h"

#include <stdbool.h>
#include <stddef.h>

/** @brief A node embedded in an item to link it into a bucket. */
struct lwc_hashtable_node {
	struct lwc_hashtable_node* next; /**< Next node in this bucket, or NULL. */
	struct lwc_hashtable_node** prev_next; /**< Bucket head or previous node's next field pointing here. */
};

/** @brief An intrusive hash table backed by a fixed array of bucket heads. */
struct lwc_hashtable {
	struct lwc_hashtable_node** buckets; /**< Caller-provided bucket heads. */
	size_t bucket_count; /**< Number of buckets. */
	size_t count; /**< Number of linked nodes. */
};

/**
 * @brief Zero-initializes a struct lwc_hashtable.
 * @note Call lwc_hashtable_init() to set up the buckets before use.
 */
#define LWC_HASHTABLE_INITIALIZER { NULL, 0, 0 }

/**
 * @brief Zero-initializes a typed hash table.
 * @note Call the generated init function to set up the buckets before use.
 */
#define LWC_HASHTABLE_TMPL_INITIALIZER { LWC_HASHTABLE_INITIALIZER }

/** @brief Forward iterator over the buckets of a hash table. */
struct lwc_hashtable_iter {
	const struct lwc_hashtable* table; /**< Table being traversed. */
	size_t next_bucket; /**< Index of the next bucket to inspect. */
	struct lwc_hashtable_node* next; /**< Next node in the current bucket. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty hash table.
 * @param[out] self Table to initialize.
 * @param[out] buckets Array of bucket heads to initialize.
 * @param[in] bucket_count Number of elements in the array.
 * @return true on success, false if the array is NULL or the bucket count is zero.
 * @note On failure the table and array are unchanged. The number of buckets
 *       does not limit the number of items.
 */
bool lwc_hashtable_init(struct lwc_hashtable* self, struct lwc_hashtable_node** buckets, size_t bucket_count);

/**
 * @brief Empties the table.
 * @param[in,out] self Table to clear.
 * @note Clearing takes O(bucket_count) time and invalidates all iterators.
 *       It leaves old links untouched. You may reinsert the nodes, but do
 *       not follow their old links or remove them from the cleared table.
 */
void lwc_hashtable_clear(struct lwc_hashtable* self);

/**
 * @brief Prepends a node to a bucket.
 * @param[in,out] self Table to update.
 * @param[in] index Bucket index computed as `hash % self->bucket_count`.
 * @param[in,out] node Node to insert.
 * @return true on success, false if the index is out of range.
 * @pre The node must not belong to any table.
 * @note The caller is responsible for checking key uniqueness before insertion.
 */
bool lwc_hashtable_insert(struct lwc_hashtable* self, size_t index, struct lwc_hashtable_node* node);

/**
 * @brief Removes a node from the table.
 * @param[in,out] self Table to update.
 * @param[in,out] node Node to unlink.
 * @pre The node must belong to this table.
 * @note Removal takes O(1) time and does not free the item.
 */
void lwc_hashtable_remove(struct lwc_hashtable* self, struct lwc_hashtable_node* node);

/**
 * @brief Counts the nodes in the table.
 * @param[in] self Table to inspect.
 * @return The number of nodes in the table.
 */
size_t lwc_hashtable_get_count(const struct lwc_hashtable* self);

/**
 * @brief Checks whether the table is empty.
 * @param[in] self Table to inspect.
 * @return true if the table contains no nodes, false otherwise.
 */
bool lwc_hashtable_is_empty(const struct lwc_hashtable* self);

/**
 * @brief Initializes an iterator at the start of the table.
 * @param[in] self Table to traverse.
 * @param[out] iter Iterator to initialize.
 * @note Traversal visits buckets in increasing index order, newest node first
 *       within each bucket. A full traversal takes O(bucket_count + count) time.
 */
void lwc_hashtable_get_iter(const struct lwc_hashtable* self, struct lwc_hashtable_iter* iter);

/**
 * @brief Returns the next node and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_hashtable_get_iter().
 * @return The next node, or NULL when exhausted.
 * @note You may remove the returned node before advancing. Other changes to
 *       the table invalidate the iterator.
 */
struct lwc_hashtable_node* lwc_hashtable_iter_next(struct lwc_hashtable_iter* iter);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed hash table for lwc/template.h.
 * @param table_type Name of the table type and prefix for its functions.
 * @param item_type Complete type of the items in the table.
 * @param node_member Name of the embedded struct lwc_hashtable_node.
 * @param key Built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM matching the key member.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per table type.
 * @code{.c}
 * #include <lwc/hashtable.h>
 *
 * struct item {
 *     unsigned int key;
 *     struct lwc_hashtable_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_HASHTABLE(item_table, struct item, node, LWC_KEY_UINT(key))
 * #include <lwc/template.h>
 * @endcode
 * @note item_table_insert and item_table_remove take item pointers. The node
 *       must be unlinked before insertion and belong to the table on removal.
 *       A duplicate key returns false and leaves both the table and item unchanged.
 * @note item_table_find takes a key by value. Both item_table_find and
 *       item_table_iter_next return an item pointer or NULL.
 * @note item_table_from_node accepts the selected node of a live item or NULL
 *       and returns the enclosing item or NULL, respectively.
 * @note Lookup and insertion take O(1) on average with well-distributed
 *       hashes and bounded load, or O(n) in the worst case.
 */
#define LWC_HASHTABLE(table_type, item_type, node_member, key) \
	("lwc/tmpl/hashtable.h", table_type, item_type, node_member, key)

#endif /* LWC_HASHTABLE_H */
