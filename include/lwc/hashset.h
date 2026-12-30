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
#define LWC_HASHSET_TMPL_INITIALIZER { { NULL, 0, 0 } }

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
