/**
 * @file
 * @brief Checks typed pool blocks for small and aligned items.
 */
#include <lwc/mempool.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdint.h>

struct reading {
	long double value;
	int channel;
};

#define LWC_TEMPLATE LWC_MEMPOOL(reading_pool, struct reading)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a pool"
#endif

#define LWC_TEMPLATE LWC_MEMPOOL(byte_pool, unsigned char)
#include <lwc/template.h>

/* A missing block array must fail even with a valid capacity. */
static void test_init_rejects_null_blocks(void) {
	reading_pool pool;
	bool initialized;

	initialized = reading_pool_init(&pool, NULL, 1);

	assert(!initialized);
}

/* An array with no usable blocks cannot initialize a pool. */
static void test_init_rejects_zero_capacity(void) {
	reading_pool pool;
	reading_pool_block blocks[1];
	bool initialized;

	initialized = reading_pool_init(&pool, blocks, 0);

	assert(!initialized);
}

/* Reject an overflowing array size and keep the next allocation at B. */
static void test_init_rejects_size_overflow_without_moving_next(void) {
	reading_pool pool;
	reading_pool_block blocks[2];
	struct reading* item;
	bool initialized;

	initialized = reading_pool_init(&pool, blocks, 2);
	assert(initialized);
	item = reading_pool_alloc(&pool);
	assert(item == &blocks[0].item);

	initialized = reading_pool_init(&pool, blocks, SIZE_MAX / sizeof(blocks[0]) + 1);

	assert(!initialized);
	item = reading_pool_alloc(&pool);
	assert(item == &blocks[1].item);
	assert(reading_pool_is_empty(&pool));
}

/* Reinitializing with B returned discards its link and restarts at A. */
static void test_init_restarts_at_the_first_block_after_a_return(void) {
	reading_pool pool;
	reading_pool_block blocks[2];
	struct reading* item;
	bool initialized;

	initialized = reading_pool_init(&pool, blocks, 2);
	assert(initialized);
	item = reading_pool_alloc(&pool);
	assert(item == &blocks[0].item);
	item = reading_pool_alloc(&pool);
	assert(item == &blocks[1].item);
	reading_pool_free(&pool, item);

	initialized = reading_pool_init(&pool, blocks, 2);

	assert(initialized);
	assert(!reading_pool_is_empty(&pool));
	item = reading_pool_alloc(&pool);
	assert(item == &blocks[0].item);
	item = reading_pool_alloc(&pool);
	assert(item == &blocks[1].item);
	assert(reading_pool_is_empty(&pool));
}

/* Both readings must occupy their own aligned union members. A third request fails. */
static void test_alloc_returns_aligned_items_in_array_order(void) {
	reading_pool pool;
	reading_pool_block blocks[2];
	struct reading* first;
	struct reading* second;
	struct reading* extra;
	bool initialized;

	initialized = reading_pool_init(&pool, blocks, 2);
	assert(initialized);
	assert(!reading_pool_is_empty(&pool));

	first = reading_pool_alloc(&pool);
	assert(first == &blocks[0].item);
	*first = (struct reading){ .value = 1.5L, .channel = 3 };
	second = reading_pool_alloc(&pool);
	assert(second == &blocks[1].item);
	*second = (struct reading){ .value = 2.5L, .channel = 5 };
	extra = reading_pool_alloc(&pool);

	assert(extra == NULL);
	assert(reading_pool_is_empty(&pool));
	assert(first->value == 1.5L && first->channel == 3);
	assert(second->value == 2.5L && second->channel == 5);
}

/* Return A while B stays live. The next allocation must reuse A and preserve B. */
static void test_free_preserves_the_other_reading(void) {
	reading_pool pool;
	reading_pool_block blocks[2];
	struct reading* first;
	struct reading* second;
	struct reading* reused;
	bool initialized;

	initialized = reading_pool_init(&pool, blocks, 2);
	assert(initialized);
	first = reading_pool_alloc(&pool);
	second = reading_pool_alloc(&pool);
	assert(first != NULL && second != NULL);
	second->channel = 7;

	reading_pool_free(&pool, first);

	assert(!reading_pool_is_empty(&pool));
	reused = reading_pool_alloc(&pool);
	assert(reused == first);
	assert(reading_pool_is_empty(&pool));
	reused->channel = 8;
	assert(second->channel == 7);
}

/* Returning A then B makes the next allocations B -> A -> unused C. */
static void test_alloc_reuses_returned_readings_before_unused_blocks(void) {
	reading_pool pool;
	reading_pool_block blocks[3];
	struct reading* first;
	struct reading* second;
	struct reading* item;
	bool initialized;

	initialized = reading_pool_init(&pool, blocks, 3);
	assert(initialized);
	first = reading_pool_alloc(&pool);
	second = reading_pool_alloc(&pool);
	assert(first == &blocks[0].item);
	assert(second == &blocks[1].item);

	reading_pool_free(&pool, first);
	reading_pool_free(&pool, second);

	item = reading_pool_alloc(&pool);
	assert(item == second);
	item = reading_pool_alloc(&pool);
	assert(item == first);
	assert(!reading_pool_is_empty(&pool));
	item = reading_pool_alloc(&pool);
	assert(item == &blocks[2].item);
	assert(reading_pool_is_empty(&pool));
}

/* A NULL return must leave a single live reading in use. */
static void test_free_ignores_null_when_empty(void) {
	reading_pool pool;
	reading_pool_block blocks[1];
	struct reading* item;
	bool initialized;

	initialized = reading_pool_init(&pool, blocks, 1);
	assert(initialized);
	item = reading_pool_alloc(&pool);
	assert(item == &blocks[0].item);

	reading_pool_free(&pool, NULL);

	assert(reading_pool_is_empty(&pool));
	item = reading_pool_alloc(&pool);
	assert(item == NULL);
}

/* Each one-byte item has room for a free link without overlapping its neighbor. */
static void test_free_reuses_a_one_byte_item(void) {
	byte_pool pool;
	byte_pool_block blocks[2];
	unsigned char* first;
	unsigned char* second;
	unsigned char* reused;
	unsigned char* extra;
	bool initialized;

	initialized = byte_pool_init(&pool, blocks, 2);
	assert(initialized);
	assert(!byte_pool_is_empty(&pool));
	first = byte_pool_alloc(&pool);
	second = byte_pool_alloc(&pool);
	assert(first == &blocks[0].item);
	assert(second == &blocks[1].item);
	*first = 1;
	*second = 2;

	byte_pool_free(&pool, first);
	assert(!byte_pool_is_empty(&pool));
	reused = byte_pool_alloc(&pool);
	assert(reused == first);
	*reused = 3;
	extra = byte_pool_alloc(&pool);

	assert(extra == NULL);
	assert(byte_pool_is_empty(&pool));
	assert(*second == 2);
	byte_pool_free(&pool, second);
	byte_pool_free(&pool, reused);
	assert(!byte_pool_is_empty(&pool));
}

int main(void) {
	test_init_rejects_null_blocks();
	test_init_rejects_zero_capacity();
	test_init_rejects_size_overflow_without_moving_next();
	test_init_restarts_at_the_first_block_after_a_return();
	test_alloc_returns_aligned_items_in_array_order();
	test_free_preserves_the_other_reading();
	test_alloc_reuses_returned_readings_before_unused_blocks();
	test_free_ignores_null_when_empty();
	test_free_reuses_a_one_byte_item();
	return 0;
}
