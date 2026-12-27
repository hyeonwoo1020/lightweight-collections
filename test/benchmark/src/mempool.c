#include "benchmark.h"

#include <lwc/mempool.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_MEMPOOL(int_pool, int)
#include <lwc/template.h>

static int_pool pool;
static int_pool_block blocks[ITEM_COUNT];
static int* allocated[ITEM_COUNT];

/* Exhaust the pool one block at a time. */
static void allocate_blocks(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		allocated[i] = int_pool_alloc(&pool);
	}
}

static void check_allocations(void) {
	size_t i;

	assert(int_pool_is_full(&pool));
	for(i = 0; i < ITEM_COUNT; i++) {
		assert(allocated[i] == &blocks[i].item);
	}
}

/* Return blocks in reverse order to restore the original free list. */
static void free_blocks(void) {
	size_t i;

	for(i = ITEM_COUNT; i > 0; i--) {
		int_pool_free(&pool, allocated[i - 1]);
	}
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = "mempool.alloc", .run = allocate_blocks, .check = check_allocations },
		{ .name = "mempool.free", .run = free_blocks }
	};
	bool initialized;

	initialized = int_pool_init(&pool, blocks, ITEM_COUNT);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
