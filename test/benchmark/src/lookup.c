#include "benchmark.h"

#if defined(BENCHMARK_HASHSET)
#include <lwc/hashset.h>
#elif defined(BENCHMARK_HASHMAP)
#include <lwc/hashmap.h>
#elif defined(BENCHMARK_RBTREE)
#include <lwc/rbtree.h>
#elif defined(BENCHMARK_AVLTREE)
#include <lwc/avltree.h>
#endif

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

/* Specialize the same workload for each index without per-operation dispatch. */
#if defined(BENCHMARK_HASHSET)
typedef struct lwc_hashset_node index_node;
#define LWC_TEMPLATE LWC_HASHSET(item_index, struct item, node, LWC_KEY_UINT(key))
#elif defined(BENCHMARK_HASHMAP)
#define LWC_TEMPLATE LWC_HASHMAP(item_index, struct item*, LWC_KEY_UINT(key))
#elif defined(BENCHMARK_RBTREE)
typedef struct lwc_rbtree_node index_node;
#define LWC_TEMPLATE LWC_RBTREE(item_index, struct item, node, LWC_KEY_UINT(key))
#elif defined(BENCHMARK_AVLTREE)
typedef struct lwc_avltree_node index_node;
#define LWC_TEMPLATE LWC_AVLTREE(item_index, struct item, node, LWC_KEY_UINT(key))
#endif

struct item {
	unsigned int key;
#ifndef BENCHMARK_HASHMAP
	index_node node;
#endif
};

#include <lwc/template.h>

static item_index collection;
static struct item items[MAX_ITEM_COUNT];
static struct item* found[MAX_ITEM_COUNT];
static unsigned int miss_offset = 1;

/* Insert each distinct key once in shuffled order. */
static void insert_items(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
#ifdef BENCHMARK_HASHMAP
		item_index_insert(&collection, items[i].key, &items[i]);
#else
		item_index_insert(&collection, &items[i]);
#endif
	}
}

static void check_count(size_t item_count) {
	assert(item_index_get_count(&collection) == item_count);
}

/* All stored pointers in this workload are non-NULL, so NULL marks a miss. */
static inline struct item* find_item(unsigned int key) {
#ifdef BENCHMARK_HASHMAP
	struct item* item;

	if(!item_index_find(&collection, key, &item))
		return NULL;

	return item;
#else
	return item_index_find(&collection, key);
#endif
}

/* Search for every inserted key in the same order. */
static void find_hits(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		found[i] = find_item(items[i].key);
	}
}

static void check_hits(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		assert(found[i] == &items[i]);
	}
}

/* Probe a disjoint key range or the odd keys between stored even keys. */
static void find_misses(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		found[i] = find_item(items[i].key + miss_offset);
	}
}

static void check_misses(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		assert(found[i] == NULL);
	}
}

/* Remove in insertion order, using keys for the map and known nodes otherwise. */
static void remove_items(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
#ifdef BENCHMARK_HASHMAP
		item_index_remove(&collection, items[i].key, NULL);
#else
		item_index_remove(&collection, &items[i]);
#endif
	}
}

static void check_empty(size_t item_count) {
	(void)item_count;
	assert(item_index_is_empty(&collection));
}

static void run_lookup(size_t item_count, const char* scenario) {
	struct benchmark steps[] = {
		{ .name = BENCHMARK_NAME ".insert", .run = insert_items, .check = check_count },
		{ .name = BENCHMARK_NAME ".find_hit", .run = find_hits, .check = check_hits },
		{ .name = BENCHMARK_NAME ".find_miss", .run = find_misses, .check = check_misses },
		{ .name = BENCHMARK_NAME ".remove", .run = remove_items, .check = check_empty }
	};

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, scenario);
}

#if defined(BENCHMARK_HASHSET) || defined(BENCHMARK_HASHMAP)
static void run_hash(size_t item_count, size_t bucket_count, const char* scenario) {
#ifdef BENCHMARK_HASHMAP
	static item_index_bucket buckets[MAX_ITEM_COUNT * 2];
	static item_index_entry entries[MAX_ITEM_COUNT];
#else
	static index_node* buckets[MAX_ITEM_COUNT * 2];
#endif
	bool initialized;

#ifdef BENCHMARK_HASHMAP
	initialized = item_index_init(&collection, buckets, bucket_count, entries, item_count);
#else
	initialized = item_index_init(&collection, buckets, bucket_count);
#endif
	assert(initialized);
	run_lookup(item_count, scenario);
}
#endif

void benchmark_suite(size_t item_count) {
	static unsigned int keys[MAX_ITEM_COUNT];
	size_t i;

	/* Keep the original even-key workload identical for all indexes. */
	benchmark_shuffle(keys, item_count);
	miss_offset = 1;
	for(i = 0; i < item_count; i++) {
		items[i].key = keys[i] * 2u;
	}

#if defined(BENCHMARK_HASHSET) || defined(BENCHMARK_HASHMAP)
	run_hash(item_count, item_count / 2 + 1, "default");

	/* The offset is a multiple of each bucket count, so misses visit occupied buckets. */
	miss_offset = (unsigned int)item_count * 2u;
	for(i = 0; i < item_count; i++) {
		items[i].key = keys[i];
	}

	run_hash(item_count, item_count * 2, "load=0.5 uniform");
	run_hash(item_count, item_count, "load=1 uniform");
	run_hash(item_count, item_count / 2, "load=2 uniform");
	run_hash(item_count, item_count / 4, "load=4 uniform");

	/* At load one, a stride of eight puts eight keys in every eighth bucket. */
	miss_offset = (unsigned int)item_count * 8u;
	for(i = 0; i < item_count; i++) {
		items[i].key = keys[i] * 8u;
	}

	run_hash(item_count, item_count, "load=1 clustered");
#else
	item_index_init(&collection);
	run_lookup(item_count, "default");
#endif
}
