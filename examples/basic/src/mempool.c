#include <lwc/mempool.h>

#include <stdio.h>

struct item {
	int value;
};

#define LWC_TEMPLATE LWC_MEMPOOL(item_pool, struct item)
#include <lwc/template.h>

int main(void) {
	item_pool pool;
	item_pool_block blocks[2];
	struct item* one;
	struct item* two;
	struct item* three;

	if(!item_pool_init(&pool, blocks, 2))
		return 1;

	one = item_pool_alloc(&pool);
	two = item_pool_alloc(&pool);
	if(one == NULL)
		return 1;

	if(two == NULL)
		return 1;

	one->value = 1;
	two->value = 2;
	printf("Allocated: %d, %d\n", one->value, two->value);

	three = item_pool_alloc(&pool);
	if(three != NULL)
		return 1;

	printf("Third allocation: NULL (pool empty)\n");
	item_pool_free(&pool, one);
	three = item_pool_alloc(&pool);
	if(three == NULL)
		return 1;

	three->value = 3;
	printf("Item %d reused the first block: %s\n", three->value, three == one ? "yes" : "no");

	item_pool_free(&pool, two);
	item_pool_free(&pool, three);
	printf("Pool empty after returning both blocks: %s\n", item_pool_is_empty(&pool) ? "yes" : "no");
	return 0;
}
