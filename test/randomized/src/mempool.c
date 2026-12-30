/**
 * @file
 * @brief Checks block order and live data in pools with large and small items.
 */
#include <lwc/mempool.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct payload {
	unsigned char bytes[sizeof(void*) + 3];
};

#define LWC_TEMPLATE LWC_MEMPOOL(payload_pool, struct payload)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_MEMPOOL(byte_pool, unsigned char)
#include <lwc/template.h>

/* Both pools must allocate the same indices and preserve every live fill byte. */
int main(void) {
	enum { CAPACITY = 7 };
	payload_pool pool;
	payload_pool_block buf[CAPACITY];
	byte_pool typed;
	byte_pool_block blocks[CAPACITY];
	size_t available[CAPACITY];
	size_t live[CAPACITY];
	unsigned char fill[CAPACITY];
	struct payload* block;
	unsigned char* item;
	payload_pool_block* next;
	byte_pool_block* typed_next;
	size_t count = 0;
	size_t index;
	size_t i;
	size_t j;
	int step;
	int operation;
	bool initialized;

	initialized = payload_pool_init(&pool, buf, CAPACITY);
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
			initialized = payload_pool_init(&pool, buf, CAPACITY);
			assert(initialized);
			initialized = byte_pool_init(&typed, blocks, CAPACITY);
			assert(initialized);
			count = 0;
			for(i = 0; i < CAPACITY; i++) {
				available[i] = i;
			}
		} else if(count == 0 || operation <= 16) {
			block = payload_pool_alloc(&pool);
			item = byte_pool_alloc(&typed);
			if(count == CAPACITY) {
				assert(block == NULL);
				assert(item == NULL);
			} else {
				index = available[count];
				assert(block == &buf[index].item);
				assert(item == &blocks[index].item);
				live[count] = index;
				fill[count] = (unsigned char)step;
				memset(block->bytes, fill[count], sizeof(block->bytes));
				*item = fill[count];
				count++;
			}
		} else {
			index = (size_t)rand() % count;
			payload_pool_free(&pool, &buf[live[index]].item);
			byte_pool_free(&typed, &blocks[live[index]].item);
			count--;
			available[count] = live[index];
			live[index] = live[count];
			fill[index] = fill[count];
		}

		if(count == CAPACITY) {
			assert(pool.head == NULL);
			assert(byte_pool_is_empty(&typed));
		} else {
			assert(pool.head != NULL);
			assert(!byte_pool_is_empty(&typed));
		}

		/* The unused suffix lists the free blocks in allocation order. */
		next = pool.head;
		typed_next = typed.head;
		for(i = count; i < CAPACITY; i++) {
			index = available[i];
			assert(next == &buf[index]);
			assert(typed_next == &blocks[index]);
			next = next->next;
			typed_next = blocks[index].next;
		}

		assert(next == NULL);
		assert(typed_next == NULL);

		for(i = 0; i < count; i++) {
			assert(blocks[live[i]].item == fill[i]);
			for(j = 0; j < sizeof(buf[0].item.bytes); j++) {
				assert(buf[live[i]].item.bytes[j] == fill[i]);
			}
		}
	}

	return 0;
}
