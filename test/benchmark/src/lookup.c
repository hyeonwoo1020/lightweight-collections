#include "benchmark.h"

#if defined(BENCHMARK_HASHTABLE)
#include <lwc/hashtable.h>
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
#if defined(BENCHMARK_HASHTABLE)
typedef struct lwc_hashtable_node index_node;
#define LWC_TEMPLATE LWC_HASHTABLE(item_index, struct item, node, LWC_KEY_UINT(key))
#elif defined(BENCHMARK_RBTREE)
typedef struct lwc_rbtree_node index_node;
#define LWC_TEMPLATE LWC_RBTREE(item_index, struct item, node, LWC_KEY_UINT(key))
#elif defined(BENCHMARK_AVLTREE)
typedef struct lwc_avltree_node index_node;
#define LWC_TEMPLATE LWC_AVLTREE(item_index, struct item, node, LWC_KEY_UINT(key))
#endif

struct item {
	unsigned int key;
	index_node node;
};

#include <lwc/template.h>

static item_index collection;
static struct item items[ITEM_COUNT];
static struct item* found[ITEM_COUNT];

/* Insert each distinct even key once in shuffled order. */
static void insert_items(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		item_index_insert(&collection, &items[i]);
	}
}

static void check_count(void) {
	assert(item_index_get_count(&collection) == ITEM_COUNT);
}

/* Search for every inserted key in the same order. */
static void find_hits(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		found[i] = item_index_find(&collection, items[i].key);
	}
}

static void check_hits(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		assert(found[i] == &items[i]);
	}
}

/* Search for the absent odd key just above each stored key. */
static void find_misses(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		found[i] = item_index_find(&collection, items[i].key + 1u);
	}
}

static void check_misses(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		assert(found[i] == NULL);
	}
}

/* Remove known nodes in insertion order without an extra search. */
static void remove_items(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		item_index_remove(&collection, &items[i]);
	}
}

static void check_empty(void) {
	assert(item_index_is_empty(&collection));
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = BENCHMARK_NAME ".insert", .run = insert_items, .check = check_count },
		{ .name = BENCHMARK_NAME ".find_hit", .run = find_hits, .check = check_hits },
		{ .name = BENCHMARK_NAME ".find_miss", .run = find_misses, .check = check_misses },
		{ .name = BENCHMARK_NAME ".remove", .run = remove_items, .check = check_empty }
	};
	unsigned int keys[ITEM_COUNT];
	size_t i;
#ifdef BENCHMARK_HASHTABLE
	/* An odd bucket count spreads the even keys across chains of about two items. */
	enum { BUCKET_COUNT = ITEM_COUNT / 2 + 1 };
	static index_node* buckets[BUCKET_COUNT];
	bool initialized;
#endif

	benchmark_shuffle(keys);
	for(i = 0; i < ITEM_COUNT; i++) {
		items[i].key = keys[i] * 2u;
	}

#ifdef BENCHMARK_HASHTABLE
	initialized = item_index_init(&collection, buckets, BUCKET_COUNT);
	assert(initialized);
#else
	item_index_init(&collection);
#endif

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
