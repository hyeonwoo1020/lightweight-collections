#ifndef LWC_INTERNAL_HASHTABLE_H
#define LWC_INTERNAL_HASHTABLE_H

#include "lwc/hashset.h"

/** @brief Bucket chains shared by hash sets and maps. */
struct lwc_hashtable {
	struct lwc_hashset_node** buckets; /**< Array of bucket heads. */
	size_t bucket_count; /**< Number of buckets. */
	size_t count; /**< Number of linked nodes. */
};

/** @brief Forward iterator over the buckets of a hash table. */
struct lwc_hashtable_iter {
	const struct lwc_hashtable* table; /**< Table being traversed. */
	size_t next_bucket; /**< Index of the next bucket to inspect. */
	struct lwc_hashset_node* next; /**< Next node in the current bucket. */
};

#ifdef __cplusplus
extern "C" {
#endif

bool lwc_hashtable_init(struct lwc_hashtable* self, struct lwc_hashset_node** buckets, size_t bucket_count);
void lwc_hashtable_clear(struct lwc_hashtable* self);
/* The template selects the bucket and checks key uniqueness before linking. */
void lwc_hashtable_link(struct lwc_hashtable* self, size_t index, struct lwc_hashset_node* node);
void lwc_hashtable_unlink(struct lwc_hashtable* self, struct lwc_hashset_node* node);
struct lwc_hashset_node* lwc_hashtable_iter_next(struct lwc_hashtable_iter* iter);

#ifdef __cplusplus
}
#endif

static inline void lwc_hashtable_get_iter(const struct lwc_hashtable* self, struct lwc_hashtable_iter* iter) {
	iter->table = self;
	iter->next_bucket = 0;
	iter->next = NULL;
}

#endif /* LWC_INTERNAL_HASHTABLE_H */
