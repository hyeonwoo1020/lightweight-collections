#include "benchmark.h"

#include <lwc/mempool.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

#define LWC_TEMPLATE LWC_MEMPOOL(int_pool, int)
#include <lwc/template.h>

static int_pool pool;
static int_pool_block blocks[MAX_ITEM_COUNT];
static int* allocated[MAX_ITEM_COUNT];

/* Exhaust the pool one block at a time. */
static void allocate_blocks(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		allocated[i] = int_pool_alloc(&pool);
	}
}

static void check_allocations(size_t item_count) {
	size_t i;

	assert(int_pool_is_empty(&pool));
	for(i = 0; i < item_count; i++) {
		assert(allocated[i] == &blocks[i].item);
	}
}

/* Return blocks in reverse order to restore the original free list. */
static void free_blocks(size_t item_count) {
	size_t i;

	for(i = item_count; i > 0; i--) {
		int_pool_free(&pool, allocated[i - 1]);
	}
}

/* Request the same number of bytes as one pool block for each allocation. */
static void allocate_with_malloc(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		allocated[i] = malloc(sizeof(int_pool_block));
	}
}

static void check_malloc_results(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		assert(allocated[i] != NULL);
	}
}

/* Release the same number of live blocks in the same reverse order. */
static void release_with_free(size_t item_count) {
	size_t i;

	for(i = item_count; i > 0; i--) {
		free(allocated[i - 1]);
	}
}

void benchmark_suite(size_t item_count) {
	struct benchmark steps[] = {
		{ .name = "mempool.alloc", .run = allocate_blocks, .check = check_allocations },
		{ .name = "mempool.free", .run = free_blocks },
		{ .name = "libc.malloc", .run = allocate_with_malloc, .check = check_malloc_results },
		{ .name = "libc.free", .run = release_with_free }
	};
	bool initialized;

	initialized = int_pool_init(&pool, blocks, item_count);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "default");
}
