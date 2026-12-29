/**
 * @file
 * @brief Checks pool initialization, byte buffers and block reuse.
 */
#include <lwc/mempool.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* A fresh buffer provides A then B before reaching its end. */
static void test_alloc_reaches_end_after_two_blocks(void) {
	struct lwc_mempool pool;
	unsigned char buf[2 * sizeof(void*)];
	void* block;
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, sizeof(void*), 2);
	assert(initialized);
	assert(!lwc_mempool_is_empty(&pool));

	block = lwc_mempool_alloc(&pool);
	assert(block == buf);
	assert(!lwc_mempool_is_empty(&pool));
	block = lwc_mempool_alloc(&pool);
	assert(block == buf + sizeof(void*));
	assert(lwc_mempool_is_empty(&pool));
}

/* Initialization builds head -> A -> B -> NULL and leaves both trailing bytes intact. */
static void test_init_links_blocks_in_array_order(void) {
	struct lwc_mempool pool;
	unsigned char buf[2 * (sizeof(void*) + 1)];
	size_t stride = sizeof(void*) + 1;
	void* first_link;
	void* second_link;
	bool initialized;

	memset(buf, 0x5a, sizeof(buf));

	initialized = lwc_mempool_init(&pool, buf, stride, 2);

	assert(initialized);
	assert(pool.head == buf);
	memcpy(&first_link, buf, sizeof(first_link));
	memcpy(&second_link, buf + stride, sizeof(second_link));
	assert(first_link == buf + stride);
	assert(second_link == NULL);
	assert(buf[stride - 1] == 0x5a);
	assert(buf[sizeof(buf) - 1] == 0x5a);
}

/* Reject a NULL buffer and keep the original free block available. */
static void test_init_rejects_null_buffer(void) {
	struct lwc_mempool pool;
	unsigned char buf[sizeof(void*)];
	bool initialized;
	void* block;

	initialized = lwc_mempool_init(&pool, buf, sizeof(buf), 1);
	assert(initialized);

	initialized = lwc_mempool_init(&pool, NULL, sizeof(buf), 2);

	assert(!initialized);
	block = lwc_mempool_alloc(&pool);
	assert(block == buf);
	assert(lwc_mempool_is_empty(&pool));
}

/* A pool with zero slots must leave the supplied bytes untouched. */
static void test_init_rejects_zero_capacity(void) {
	struct lwc_mempool pool;
	unsigned char buf[sizeof(void*)] = { 42 };
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, sizeof(buf), 0);

	assert(!initialized);
	assert(buf[0] == 42);
}

/* Reject a zero stride before checking the total size. */
static void test_init_rejects_zero_block_size(void) {
	struct lwc_mempool pool;
	unsigned char buf[sizeof(void*)];
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, 0, 1);

	assert(!initialized);
}

/* A block one byte short cannot hold a free link. Do not round it up. */
static void test_init_rejects_block_smaller_than_pointer(void) {
	struct lwc_mempool pool;
	unsigned char buf[sizeof(void*)] = { 42 };
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, sizeof(void*) - 1, 1);

	assert(!initialized);
	assert(buf[0] == 42);
}

/* Reject a size product above SIZE_MAX while preserving live A and free B. */
static void test_init_rejects_size_overflow_without_resetting_pool(void) {
	struct lwc_mempool pool;
	unsigned char buf[2 * sizeof(void*)];
	unsigned char* first;
	void* second;
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, sizeof(void*), 2);
	assert(initialized);
	first = lwc_mempool_alloc(&pool);
	assert(first == buf);
	first[0] = 23;

	initialized = lwc_mempool_init(&pool, buf, SIZE_MAX / 2 + 1, 2);

	assert(!initialized);
	assert(first[0] == 23);
	second = lwc_mempool_alloc(&pool);
	assert(second == buf + sizeof(void*));
	assert(lwc_mempool_is_empty(&pool));
}

/* After A is overwritten and B returned, reinitialization restores A -> B -> C. */
static void test_init_rebuilds_the_free_list_after_use(void) {
	struct lwc_mempool pool;
	unsigned char buf[3 * sizeof(void*)];
	void* block;
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, sizeof(void*), 3);
	assert(initialized);
	block = lwc_mempool_alloc(&pool);
	assert(block == buf);
	memset(block, 0x35, sizeof(void*));
	block = lwc_mempool_alloc(&pool);
	assert(block == buf + sizeof(void*));
	lwc_mempool_free(&pool, block);

	initialized = lwc_mempool_init(&pool, buf, sizeof(void*), 3);

	assert(initialized);
	assert(!lwc_mempool_is_empty(&pool));
	block = lwc_mempool_alloc(&pool);
	assert(block == buf);
	block = lwc_mempool_alloc(&pool);
	assert(block == buf + sizeof(void*));
	block = lwc_mempool_alloc(&pool);
	assert(block == buf + 2 * sizeof(void*));
	assert(lwc_mempool_is_empty(&pool));
}

/* Allocating the only block empties the pool until the block is returned. */
static void test_alloc_returns_null_when_only_block_is_in_use(void) {
	struct lwc_mempool pool;
	unsigned char buf[sizeof(void*)];
	void* block;
	void* extra;
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, sizeof(buf), 1);
	assert(initialized);
	block = lwc_mempool_alloc(&pool);
	assert(block == buf);
	memset(block, 0x5a, sizeof(buf));

	extra = lwc_mempool_alloc(&pool);

	assert(extra == NULL);
	assert(lwc_mempool_is_empty(&pool));
	assert(buf[0] == 0x5a);

	lwc_mempool_free(&pool, block);
	assert(!lwc_mempool_is_empty(&pool));
	block = lwc_mempool_alloc(&pool);
	assert(block == buf);
	assert(lwc_mempool_is_empty(&pool));
}

/* An offset byte buffer holds [A, B] at the exact stride, with guards at both ends. */
static void test_alloc_uses_unaligned_buffer_without_padding(void) {
	struct lwc_mempool pool;
	unsigned char buf[2 * (sizeof(void*) + 1) + 2];
	size_t stride = sizeof(void*) + 1;
	unsigned char* first;
	unsigned char* second;
	void* reused;
	bool initialized;

	buf[0] = 11;
	buf[sizeof(buf) - 1] = 22;
	initialized = lwc_mempool_init(&pool, buf + 1, stride, 2);
	assert(initialized);

	first = lwc_mempool_alloc(&pool);
	assert(first == buf + 1);
	memset(first, 0x12, stride);
	second = lwc_mempool_alloc(&pool);
	assert(second == buf + 1 + stride);
	memset(second, 0x34, stride);
	lwc_mempool_free(&pool, first);
	reused = lwc_mempool_alloc(&pool);

	assert(reused == first);
	assert(second[0] == 0x34);
	assert(second[stride - 1] == 0x34);
	assert(buf[0] == 11);
	assert(buf[sizeof(buf) - 1] == 22);
}

/* Returning A then B changes the free list from C to A -> C and then B -> A -> C. */
static void test_free_reuses_returned_blocks_before_unused_blocks(void) {
	struct lwc_mempool pool;
	unsigned char buf[3 * sizeof(void*)];
	void* first;
	void* second;
	void* third = buf + 2 * sizeof(void*);
	void* next;
	void* block;
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, sizeof(void*), 3);
	assert(initialized);
	first = lwc_mempool_alloc(&pool);
	second = lwc_mempool_alloc(&pool);
	assert(first == buf);
	assert(second == buf + sizeof(void*));
	memset(first, 0x11, sizeof(void*));
	memset(second, 0x22, sizeof(void*));

	lwc_mempool_free(&pool, first);

	assert(pool.head == first);
	memcpy(&next, first, sizeof(next));
	assert(next == third);
	memcpy(&next, third, sizeof(next));
	assert(next == NULL);

	lwc_mempool_free(&pool, second);

	assert(pool.head == second);
	memcpy(&next, second, sizeof(next));
	assert(next == first);
	memcpy(&next, first, sizeof(next));
	assert(next == third);
	memcpy(&next, third, sizeof(next));
	assert(next == NULL);
	assert(!lwc_mempool_is_empty(&pool));
	block = lwc_mempool_alloc(&pool);
	assert(block == second);
	block = lwc_mempool_alloc(&pool);
	assert(block == first);
	block = lwc_mempool_alloc(&pool);
	assert(block == buf + 2 * sizeof(void*));
	assert(lwc_mempool_is_empty(&pool));
}

/* Returning NULL preserves the live block A and the free block B. */
static void test_free_ignores_null(void) {
	struct lwc_mempool pool;
	unsigned char buf[2 * sizeof(void*)];
	void* block;
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, sizeof(void*), 2);
	assert(initialized);
	block = lwc_mempool_alloc(&pool);
	assert(block == buf);

	lwc_mempool_free(&pool, NULL);

	block = lwc_mempool_alloc(&pool);
	assert(block == buf + sizeof(void*));
	assert(lwc_mempool_is_empty(&pool));
}

int main(void) {
	test_alloc_reaches_end_after_two_blocks();
	test_init_links_blocks_in_array_order();
	test_init_rejects_null_buffer();
	test_init_rejects_zero_capacity();
	test_init_rejects_zero_block_size();
	test_init_rejects_block_smaller_than_pointer();
	test_init_rejects_size_overflow_without_resetting_pool();
	test_init_rebuilds_the_free_list_after_use();
	test_alloc_returns_null_when_only_block_is_in_use();
	test_alloc_uses_unaligned_buffer_without_padding();
	test_free_reuses_returned_blocks_before_unused_blocks();
	test_free_ignores_null();
	return 0;
}
