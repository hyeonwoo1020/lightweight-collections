/**
 * @file
 * @brief Checks the generated free list independently of the item size.
 */
#include <lwc/mempool.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_MEMPOOL(byte_pool, unsigned char)
#include <lwc/template.h>

/* Initializing three blocks links A -> B -> C without touching the guard. */
static void test_init_links_only_the_requested_blocks(void) {
	byte_pool pool;
	byte_pool_block blocks[4];
	bool initialized;

	blocks[3].item = 42;
	initialized = byte_pool_init(&pool, blocks, 3);

	assert(initialized);
	assert(pool.head == &blocks[0]);
	assert(blocks[0].next == &blocks[1]);
	assert(blocks[1].next == &blocks[2]);
	assert(blocks[2].next == NULL);
	assert(blocks[3].item == 42);
}

/* A rejected initialization after allocating A must leave B available. */
static void test_invalid_init_preserves_live_item_and_free_list(void) {
	byte_pool pool;
	byte_pool_block blocks[2];
	unsigned char* first;
	unsigned char* second;
	bool initialized;

	initialized = byte_pool_init(&pool, blocks, 2);
	assert(initialized);
	first = byte_pool_alloc(&pool);
	assert(first == &blocks[0].item);
	*first = 23;

	initialized = byte_pool_init(&pool, NULL, 2);

	assert(!initialized);
	assert(*first == 23);
	second = byte_pool_alloc(&pool);
	assert(second == &blocks[1].item);
	assert(byte_pool_is_empty(&pool));
}

/* Returning A then B places them ahead of unused C in order B -> A -> C. */
static void test_free_prepends_to_remaining_chain(void) {
	byte_pool pool;
	byte_pool_block blocks[3];
	unsigned char* first;
	unsigned char* second;
	bool initialized;

	initialized = byte_pool_init(&pool, blocks, 3);
	assert(initialized);
	first = byte_pool_alloc(&pool);
	second = byte_pool_alloc(&pool);

	byte_pool_free(&pool, first);
	byte_pool_free(&pool, second);

	assert(pool.head == &blocks[1]);
	assert(blocks[1].next == &blocks[0]);
	assert(blocks[0].next == &blocks[2]);
	assert(blocks[2].next == NULL);
}

int main(void) {
	test_init_links_only_the_requested_blocks();
	test_invalid_init_preserves_live_item_and_free_list();
	test_free_prepends_to_remaining_chain();

	return 0;
}
