#include "lwc/strintern.h"

#include "lwc/allocator.h"
#include "../include/lwc/internal/avltree.h"
#include "lwc_debug.h"

#include <stdint.h>
#include <string.h>

#ifdef LWC_ENABLE_ALLOCATOR

/* Hashing into caller-provided AVL trees shortens typical searches without
 * resizing the bucket array. Each string needs just one tree node.
 * Even if all N strings land in one bucket, lookup visits O(log N) nodes.
 *
 * We expect lookups to outnumber insertions and removals. AVL trees have a
 * tighter height bound than red-black trees, which helps when keys arrive
 * in order. A hit only increments ref_count. Rotations on insertion or
 * final release preserve the addresses of all remaining strings.
 */

/* The node comes first. The string follows the complete header, including padding. */
struct lwc_strintern_entry {
	struct lwc_avltree_node node;
	size_t ref_count;
	uint64_t key;
};

/* The low 32 bits hold the hash, so release can find the bucket without
 * reading the string again. */
static struct lwc_avltree* bucket_for_key(struct lwc_strintern* self, uint64_t key) {
	return &self->buckets[(uint32_t)key % self->bucket_count];
}

static uint32_t hash_string(const char* value, size_t length) {
	const uint32_t base = 33;
	uint32_t hash = 5381;
	unsigned char block[4];
	size_t i;

	/* strlen() gives us a safe bound for block reads without checking each byte
	 * for a terminator. memcpy also handles unaligned input. Expanding four
	 * djb2 steps at once shortens the dependency chain while preserving the
	 * low 32 bits of lwc_hash_str() regardless of host byte order. */
	for(i = 0; length - i >= sizeof(block); i += sizeof(block)) {
		memcpy(block, value + i, sizeof(block));
		hash = hash * (base * base * base * base)
				+ (block[0] * (base * base * base) + block[1] * (base * base)
				+ block[2] * base + block[3]);
	}

	for(; i < length; i++) {
		hash = hash * base + (unsigned char)value[i];
	}

	return hash;
}

static const char* acquire_sized(struct lwc_strintern* self, const char* value, size_t length) {
	struct lwc_avltree* bucket;
	struct lwc_avltree_node** link;
	struct lwc_avltree_node* parent = NULL;
	struct lwc_strintern_entry* entry;
	uint64_t key;
	char* stored;
	int order;

#if SIZE_MAX > UINT32_MAX
	if(length > UINT32_MAX)
		return NULL;
#else
	if(length > SIZE_MAX - sizeof(*entry) - 1)
		return NULL;
#endif

	/* Each bucket orders strings by length first, then by hash. A key
	 * mismatch lets us descend without reading the stored string. */
	key = ((uint64_t)length << 32) | hash_string(value, length);
	bucket = bucket_for_key(self, key);
	link = &bucket->root;
	while(*link != NULL) {
		parent = *link;
		entry = (void*)parent;
		if(key != entry->key) {
			link = key < entry->key ? &parent->left : &parent->right;
			continue;
		}

		/* Equal keys guarantee equal byte lengths. Compare exactly those bytes
		 * to recognize duplicates and order distinct strings that collide. */
		stored = (char*)(entry + 1);
		order = memcmp(value, stored, length);
		if(order != 0) {
			link = order < 0 ? &parent->left : &parent->right;
			continue;
		}

		if(entry->ref_count == SIZE_MAX)
			return NULL;

		entry->ref_count++;
		return stored;
	}

	entry = lwc_get_allocator().allocate(sizeof(*entry) + length + 1);
	if(entry == NULL)
		return NULL;

	entry->ref_count = 1;
	entry->key = key;
	stored = (char*)(entry + 1);
	memcpy(stored, value, length + 1);
	lwc_avltree_insert(bucket, parent, link, &entry->node);
	self->count++;
	return stored;
}

bool lwc_strintern_init(struct lwc_strintern* self, struct lwc_avltree* buckets, size_t bucket_count) {
	size_t i;

	if(buckets == NULL)
		return false;

	if(bucket_count == 0)
		return false;

	for(i = 0; i < bucket_count; i++) {
		lwc_avltree_init(&buckets[i]);
	}

	self->buckets = buckets;
	self->bucket_count = bucket_count;
	self->count = 0;
	return true;
}

const char* lwc_strintern_acquire(struct lwc_strintern* self, const char* value) {
	if(value == NULL)
		return NULL;

	if(self->bucket_count == 0)
		return NULL;

	return acquire_sized(self, value, strlen(value));
}

#ifdef LWC_ENABLE_DEBUG_CHECKS
/* Check pointer identity before reading a header preceding the supplied address. */
static bool contains_string(const struct lwc_strintern* self, const char* value) {
	struct lwc_avltree_node* node;
	const struct lwc_strintern_entry* entry;
	size_t i;

	for(i = 0; i < self->bucket_count; i++) {
		LWC_FOREACH(lwc_avltree, &self->buckets[i], node) {
			entry = (const void*)node;
			if((const char*)(entry + 1) == value)
				return true;
		}
	}

	return false;
}
#endif

void lwc_strintern_release(struct lwc_strintern* self, const char* value) {
	struct lwc_strintern_entry* entry;

	if(value == NULL)
		return;

	LWC_DEBUG_ASSERT(contains_string(self, value));

	/* Only the header is mutable. The returned string starts at entry + 1. */
	entry = (void*)value;
	entry--;
	entry->ref_count--;
	if(entry->ref_count == 0) {
		lwc_avltree_remove(bucket_for_key(self, entry->key), &entry->node);
		self->count--;
		lwc_get_allocator().deallocate(entry);
	}
}

static void clear_bucket(struct lwc_avltree* bucket, const struct lwc_allocator* allocator) {
	struct lwc_avltree_node* node = bucket->root;
	struct lwc_avltree_node* next;

	/* Detach each child on descent and free its parent last, without rebalancing. */
	lwc_avltree_init(bucket);
	while(node != NULL) {
		if(node->left != NULL) {
			next = node->left;
			node->left = NULL;
		} else if(node->right != NULL) {
			next = node->right;
			node->right = NULL;
		} else {
			next = node->parent;
			allocator->deallocate(node);
		}

		node = next;
	}
}

void lwc_strintern_clear(struct lwc_strintern* self) {
	struct lwc_allocator allocator = lwc_get_allocator();
	size_t i;

	for(i = 0; i < self->bucket_count; i++) {
		if(self->buckets[i].root != NULL)
			clear_bucket(&self->buckets[i], &allocator);
	}

	self->count = 0;
}

size_t lwc_strintern_get_count(const struct lwc_strintern* self) {
	return self->count;
}

bool lwc_strintern_is_empty(const struct lwc_strintern* self) {
	return self->count == 0;
}

#endif /* LWC_ENABLE_ALLOCATOR */
