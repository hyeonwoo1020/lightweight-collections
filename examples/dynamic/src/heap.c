#include <lwc/heap.h>

#include <stdio.h>

struct item {
	unsigned int key;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP_DYNAMIC(item_heap, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>

int main(void) {
	item_heap heap;
	struct item one = { .key = 1 };
	struct item two = { .key = 2 };
	struct item three = { .key = 3 };
	struct item* item;
	size_t capacity;
	int result = 1;

	if(!item_heap_init(&heap, 2))
		return 1;

	if(!item_heap_insert(&heap, &three))
		goto cleanup;

	if(!item_heap_insert(&heap, &two))
		goto cleanup;

	/* Only the node pointer array grows. The caller still owns all three items. */
	capacity = item_heap_get_capacity(&heap);
	if(!item_heap_insert(&heap, &one))
		goto cleanup;

	printf("Capacity: %zu -> %zu\n", capacity, item_heap_get_capacity(&heap));
	printf("Min-heap:");
	while((item = item_heap_pop(&heap)) != NULL) {
		printf(" %u", item->key);
	}

	printf("\n");
	result = 0;

cleanup:
	item_heap_fini(&heap);
	return result;
}
