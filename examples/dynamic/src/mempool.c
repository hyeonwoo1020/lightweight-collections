#include <lwc/mempool.h>

#include <stdio.h>

struct item {
	int value;
};

#define LWC_TEMPLATE LWC_MEMPOOL_DYNAMIC(item_pool, struct item)
#include <lwc/template.h>

int main(void) {
	item_pool pool;
	struct item* one;
	struct item* two;
	struct item* three;
	size_t capacity;
	int result = 1;

	/* Start with one block and add one more whenever the free list runs out. */
	if(!item_pool_init(&pool, 1))
		return 1;

	one = item_pool_alloc(&pool);
	if(one == NULL)
		goto cleanup;

	one->value = 1;
	capacity = item_pool_get_capacity(&pool);
	two = item_pool_alloc(&pool);
	if(two == NULL)
		goto cleanup;

	two->value = 2;
	printf("Capacity: %zu -> %zu\n", capacity, item_pool_get_capacity(&pool));

	capacity = item_pool_get_capacity(&pool);
	three = item_pool_alloc(&pool);
	if(three == NULL)
		goto cleanup;

	three->value = 3;
	printf("Capacity: %zu -> %zu\n", capacity, item_pool_get_capacity(&pool));

	/* Pointers into earlier chunks remain valid after growth. */
	printf("Live items: %d %d %d\n", one->value, two->value, three->value);
	result = 0;

cleanup:
	/* Release all chunks together, including any blocks still in use. */
	item_pool_fini(&pool);
	return result;
}
