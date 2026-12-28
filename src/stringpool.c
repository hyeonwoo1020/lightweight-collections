#include "lwc/stringpool.h"

#include "lwc/allocator.h"

#include <stdint.h>
#include <string.h>

#ifdef LWC_ENABLE_ALLOCATOR

/* One tree node per distinct string avoids sizing a bucket array up front.
 * A lookup visits O(log N) nodes even if all N strings share the same hash.
 *
 * We expect lookups to outnumber insertions and removals. AVL trees have a
 * tighter height bound than red-black trees, which helps when keys arrive
 * in order. A hit only increments ref_count. Rotations on insertion or
 * final release preserve the addresses of all remaining strings.
 */

/* The node comes first. The string follows the complete header, including padding. */
struct lwc_stringpool_entry {
	struct lwc_avltree_node node;
	size_t ref_count;
	uint64_t key;
};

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

static const char* intern_sized(struct lwc_stringpool* self, const char* value, size_t length) {
	struct lwc_avltree_node** link = &self->tree.root;
	struct lwc_avltree_node* parent = NULL;
	struct lwc_stringpool_entry* entry;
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

	/* Packing the byte length above the hash orders strings by length first,
	 * then by hash. A key mismatch lets us descend without reading the string. */
	key = ((uint64_t)length << 32) | hash_string(value, length);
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
	lwc_avltree_insert(&self->tree, parent, link, &entry->node);
	return stored;
}

void lwc_stringpool_init(struct lwc_stringpool* self) {
	lwc_avltree_init(&self->tree);
}

const char* lwc_stringpool_intern(struct lwc_stringpool* self, const char* value) {
	if(value == NULL)
		return NULL;

	return intern_sized(self, value, strlen(value));
}

void lwc_stringpool_release(struct lwc_stringpool* self, const char* value) {
	struct lwc_stringpool_entry* entry;

	if(value == NULL)
		return;

	/* Only the header is mutable. The returned string starts at entry + 1. */
	entry = (void*)value;
	entry--;
	entry->ref_count--;
	if(entry->ref_count == 0) {
		lwc_avltree_remove(&self->tree, &entry->node);
		lwc_get_allocator().deallocate(entry);
	}
}

void lwc_stringpool_clear(struct lwc_stringpool* self) {
	struct lwc_allocator allocator = lwc_get_allocator();
	struct lwc_avltree_node* node = self->tree.root;
	struct lwc_avltree_node* next;

	/* Detach each child on descent and free its parent last, without rebalancing. */
	lwc_avltree_clear(&self->tree);
	while(node != NULL) {
		if(node->left != NULL) {
			next = node->left;
			node->left = NULL;
		} else if(node->right != NULL) {
			next = node->right;
			node->right = NULL;
		} else {
			next = node->parent;
			allocator.deallocate(node);
		}

		node = next;
	}
}

size_t lwc_stringpool_get_count(const struct lwc_stringpool* self) {
	return lwc_avltree_get_count(&self->tree);
}

bool lwc_stringpool_is_empty(const struct lwc_stringpool* self) {
	return lwc_avltree_is_empty(&self->tree);
}

#endif /* LWC_ENABLE_ALLOCATOR */
