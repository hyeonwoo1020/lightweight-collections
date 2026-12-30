/* Keep the most recently used entry at the front of a two-entry cache. */
#include <lwc/hashset.h>
#include <lwc/linkedlist.h>
#include <lwc/mempool.h>

#include <stdbool.h>
#include <stdio.h>

struct entry {
	unsigned int key;
	int value;
	struct lwc_hashset_node hash_node;
	struct lwc_linkedlist_node list_node;
};

#define LWC_TEMPLATE LWC_HASHSET(entry_set, struct entry, hash_node, LWC_KEY_UINT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_LINKEDLIST(entry_list, struct entry, list_node)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_MEMPOOL(entry_pool, struct entry)
#include <lwc/template.h>

enum { CACHE_CAPACITY = 2 };

struct cache {
	entry_set by_key;
	entry_list recency;
	entry_pool pool;
	struct lwc_hashset_node* buckets[CACHE_CAPACITY];
	entry_pool_block blocks[CACHE_CAPACITY];
};

static bool cache_init(struct cache* cache) {
	entry_list_init(&cache->recency);
	if(!entry_set_init(&cache->by_key, cache->buckets, CACHE_CAPACITY))
		return false;

	return entry_pool_init(&cache->pool, cache->blocks, CACHE_CAPACITY);
}

/* A hit changes the list order without disturbing the hash table. */
static void promote(struct cache* cache, struct entry* entry) {
	entry_list_remove(&cache->recency, entry);
	entry_list_add_first(&cache->recency, entry);
}

static bool cache_get(struct cache* cache, unsigned int key, int* value) {
	struct entry* entry = entry_set_find(&cache->by_key, key);

	if(entry == NULL)
		return false;

	promote(cache, entry);
	*value = entry->value;
	return true;
}

static bool cache_put(struct cache* cache, unsigned int key, int value) {
	struct entry* entry = entry_set_find(&cache->by_key, key);

	/* Updating an existing key never needs another block. */
	if(entry != NULL) {
		entry->value = value;
		promote(cache, entry);
		return true;
	}

	/* Unlink the oldest entry from both collections before reusing its block. */
	if(entry_pool_is_empty(&cache->pool)) {
		entry = entry_list_remove_last(&cache->recency);
		entry_set_remove(&cache->by_key, entry);
		printf("Evicted key %u\n", entry->key);
		entry_pool_free(&cache->pool, entry);
	}

	entry = entry_pool_alloc(&cache->pool);
	if(entry == NULL)
		return false;

	entry->key = key;
	entry->value = value;
	if(!entry_set_insert(&cache->by_key, entry)) {
		entry_pool_free(&cache->pool, entry);
		return false;
	}

	entry_list_add_first(&cache->recency, entry);
	return true;
}

static void print_cache(const struct cache* cache) {
	struct entry* entry;

	printf("Newest to oldest:");
	LWC_FOREACH(entry_list, &cache->recency, entry) {
		printf(" %u=%d", entry->key, entry->value);
	}

	printf("\n");
}

int main(void) {
	struct cache cache;
	int value;

	if(!cache_init(&cache))
		return 1;

	if(!cache_put(&cache, 1, 10))
		return 1;

	if(!cache_put(&cache, 2, 20))
		return 1;

	print_cache(&cache);

	/* Reading key 1 makes key 2 the next eviction candidate. */
	if(!cache_get(&cache, 1, &value))
		return 1;

	printf("Read key 1 with value %d\n", value);
	print_cache(&cache);

	if(!cache_put(&cache, 3, 30))
		return 1;

	print_cache(&cache);
	if(cache_get(&cache, 2, &value))
		return 1;

	if(!cache_put(&cache, 1, 11))
		return 1;

	print_cache(&cache);
	return 0;
}
