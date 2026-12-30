/* Intentionally unguarded. Generate storage operations for each dynamic hash table. */
#if !defined(LWC_TMPL_APPLY) || !defined(LWC_ENABLE_ALLOCATOR)
#error "Use a dynamic hash template with LWC_ENABLE_ALLOCATOR enabled"
#else

#include "lwc/allocator.h"
#include "../../internal/hashtable.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Allocates an empty hash table.
 * @param[out] lwc_self Table to initialize.
 * @param[in] lwc_capacity Initial bucket count and, for maps, entry capacity.
 * @return true on success, false on zero capacity, overflow or allocation failure.
 * @pre Call fini before reinitializing a table that owns storage.
 * @pre The allocator must provide suitable alignment for buckets and map entries.
 * @note Failure preserves the table. Keep the allocator unchanged until fini
 *       and do not make shallow copies of an owning table.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, size_t lwc_capacity) {
	struct lwc_allocator lwc_alloc = lwc_get_allocator();
	struct lwc_hashset_node** lwc_buckets;
#ifdef LWC_TMPL_HASHMAP
	LWC_NAME(_entry)* lwc_entries;
#endif

	if(lwc_capacity == 0)
		return false;

	if(lwc_capacity > SIZE_MAX / sizeof(*lwc_buckets))
		return false;

#ifdef LWC_TMPL_HASHMAP
	if(lwc_capacity > SIZE_MAX / sizeof(*lwc_entries))
		return false;

#endif
	lwc_buckets = (struct lwc_hashset_node**)lwc_alloc.allocate(lwc_capacity * sizeof(*lwc_buckets));
	if(lwc_buckets == NULL)
		return false;

#ifdef LWC_TMPL_HASHMAP
	lwc_entries = (LWC_NAME(_entry)*)lwc_alloc.allocate(lwc_capacity * sizeof(*lwc_entries));
	if(lwc_entries == NULL) {
		lwc_alloc.deallocate(lwc_buckets);
		return false;
	}

	lwc_self->entries = lwc_entries;
	lwc_self->capacity = lwc_capacity;
	lwc_self->free_head = NULL;
#endif
	/* The bucket pointer and count have already been validated. */
	return lwc_hashtable_init(&lwc_self->table, lwc_buckets, lwc_capacity);
}

/**
 * @brief Releases owned storage and resets the table to its initial state.
 * @param[in,out] lwc_self Table to finalize.
 * @pre The table is initialized, zero-initialized or already finalized.
 * @note The caller retains all table items and objects referenced by keys and values.
 *       As with clear, do not follow old node links. Call init before reuse.
 */
static inline void LWC_NAME(_fini)(LWC_TYPE* lwc_self) {
	struct lwc_allocator lwc_alloc = lwc_get_allocator();
#ifdef LWC_TMPL_HASHMAP
	LWC_TYPE lwc_empty = LWC_HASHMAP_TMPL_INITIALIZER;
#else
	LWC_TYPE lwc_empty = LWC_HASHSET_TMPL_INITIALIZER;
#endif

#ifdef LWC_TMPL_HASHMAP
	if(lwc_self->entries != NULL)
		lwc_alloc.deallocate(lwc_self->entries);

#endif
	if(lwc_self->table.buckets != NULL)
		lwc_alloc.deallocate(lwc_self->table.buckets);

	*lwc_self = lwc_empty;
}

/* Acquire all storage before touching any live links. An old bucket i can only
 * split into i and i + old_count when the number of buckets doubles. Append to
 * each chain to preserve newest-first order without repeating duplicate checks. */
static inline bool LWC_NAME(_grow)(LWC_TYPE* lwc_self) {
	LWC_TYPE lwc_next;
	size_t lwc_old_count = lwc_self->table.bucket_count;
	size_t lwc_i;
	size_t lwc_hash;
	struct lwc_hashset_node* lwc_node;
	struct lwc_hashset_node* lwc_saved;
	struct lwc_hashset_node** lwc_low;
	struct lwc_hashset_node** lwc_high;
#ifdef LWC_TMPL_HASHMAP
	LWC_NAME(_entry)* lwc_entry;
#endif

	if(lwc_old_count > SIZE_MAX / 2)
		return false;

	if(!LWC_NAME(_init)(&lwc_next, lwc_old_count * 2))
		return false;

	for(lwc_i = 0; lwc_i < lwc_old_count; lwc_i++) {
		lwc_low = &lwc_next.table.buckets[lwc_i];
		lwc_high = &lwc_next.table.buckets[lwc_i + lwc_old_count];
		lwc_node = lwc_self->table.buckets[lwc_i];
		while(lwc_node != NULL) {
			lwc_saved = lwc_node->next;
#ifdef LWC_TMPL_HASHMAP
			lwc_entry = &lwc_next.entries[lwc_next.table.count];
			*lwc_entry = *(const LWC_NAME(_entry)*)(const void*)lwc_node;
			lwc_node = &lwc_entry->node;
			lwc_hash = LWC_HASH_FN(lwc_entry->LWC_KEY_MEMBER);
#else
			lwc_hash = LWC_HASH_FN(LWC_NAME(_from_node)(lwc_node)->LWC_KEY_MEMBER);
#endif
			if(lwc_hash % lwc_next.table.bucket_count == lwc_i) {
				lwc_node->prev_next = lwc_low;
				lwc_low = &lwc_node->next;
			} else {
				lwc_node->prev_next = lwc_high;
				lwc_high = &lwc_node->next;
			}

			*lwc_node->prev_next = lwc_node;
			lwc_node->next = NULL;
			lwc_next.table.count++;
			lwc_node = lwc_saved;
		}
	}

	LWC_NAME(_fini)(lwc_self);
	*lwc_self = lwc_next;
	return true;
}

#endif
