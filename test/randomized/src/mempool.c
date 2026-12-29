/**
 * @file
 * @brief Checks block order and live data in both memory pool implementations.
 */
#include <lwc/mempool.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define LWC_TEMPLATE LWC_MEMPOOL(byte_pool, unsigned char)
#include <lwc/template.h>

/* Both pools must allocate the same indices and preserve every live fill byte. */
int main(void) {
	enum { CAPACITY = 7, BLOCK_SIZE = sizeof(void*) + 3 };
	struct lwc_mempool pool;
	unsigned char buf[CAPACITY * BLOCK_SIZE];
	byte_pool typed;
	byte_pool_block blocks[CAPACITY];
	size_t available[CAPACITY];
	size_t live[CAPACITY];
	unsigned char fill[CAPACITY];
	unsigned char* block;
	unsigned char* item;
	void* next;
	void* typed_next;
	size_t count = 0;
	size_t index;
	size_t i;
	size_t j;
	int step;
	int operation;
	bool initialized;

	initialized = lwc_mempool_init(&pool, buf, BLOCK_SIZE, CAPACITY);
	assert(initialized);
	initialized = byte_pool_init(&typed, blocks, CAPACITY);
	assert(initialized);
	for(i = 0; i < CAPACITY; i++) {
		available[i] = i;
	}

	srand(42);
	for(step = 0; step < 10000; step++) {
		operation = rand() % 32;
		if(operation == 0) {
			initialized = lwc_mempool_init(&pool, buf, BLOCK_SIZE, CAPACITY);
			assert(initialized);
			initialized = byte_pool_init(&typed, blocks, CAPACITY);
			assert(initialized);
			count = 0;
			for(i = 0; i < CAPACITY; i++) {
				available[i] = i;
			}
		} else if(count == 0 || operation <= 16) {
			block = lwc_mempool_alloc(&pool);
			item = byte_pool_alloc(&typed);
			if(count == CAPACITY) {
				assert(block == NULL);
				assert(item == NULL);
			} else {
				index = available[count];
				assert(block == buf + index * BLOCK_SIZE);
				assert(item == &blocks[index].item);
				live[count] = index;
				fill[count] = (unsigned char)step;
				memset(block, fill[count], BLOCK_SIZE);
				*item = fill[count];
				count++;
			}
		} else {
			index = (size_t)rand() % count;
			lwc_mempool_free(&pool, buf + live[index] * BLOCK_SIZE);
			byte_pool_free(&typed, &blocks[live[index]].item);
			count--;
			available[count] = live[index];
			live[index] = live[count];
			fill[index] = fill[count];
		}

		assert(lwc_mempool_is_empty(&pool) == (count == CAPACITY));
		assert(byte_pool_is_empty(&typed) == (count == CAPACITY));

		/* The unused suffix lists the free blocks in allocation order. */
		next = pool.head;
		typed_next = typed.pool.head;
		for(i = count; i < CAPACITY; i++) {
			index = available[i];
			assert(next == buf + index * BLOCK_SIZE);
			assert(typed_next == &blocks[index]);
			memcpy(&next, buf + index * BLOCK_SIZE, sizeof(next));
			typed_next = blocks[index].next;
		}

		assert(next == NULL);
		assert(typed_next == NULL);

		for(i = 0; i < count; i++) {
			assert(blocks[live[i]].item == fill[i]);
			for(j = 0; j < BLOCK_SIZE; j++) {
				assert(buf[live[i] * BLOCK_SIZE + j] == fill[i]);
			}
		}
	}

	return 0;
}
