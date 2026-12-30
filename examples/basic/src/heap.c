#include <lwc/heap.h>

#include <stdio.h>

struct item {
	unsigned int key;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(item_heap, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>

static void example_ascending(void) {
	item_heap heap;
	struct lwc_heap_node* nodes[3];
	struct item one = { .key = 1 };
	struct item two = { .key = 2 };
	struct item three = { .key = 3 };
	struct item* item;

	item_heap_init(&heap, nodes, 3);
	item_heap_insert(&heap, &one);
	item_heap_insert(&heap, &three);
	item_heap_insert(&heap, &two);

	/* Move the item with key 2 to the top, then remove the item with key 3. */
	two.key = 0;
	item_heap_update(&heap, &two);
	item_heap_remove(&heap, &three);

	printf("Min-heap:");
	while((item = item_heap_pop(&heap)) != NULL) {
		printf(" %u", item->key);
	}

	printf("\n");
}

#define LWC_TEMPLATE LWC_HEAP(descending_item_heap, struct item, node, LWC_KEY_UINT_DESC(key))
#include <lwc/template.h>

static void example_descending(void) {
	descending_item_heap heap;
	struct lwc_heap_node* nodes[2];
	struct item zero = { .key = 0 };
	struct item one = { .key = 1 };
	struct item* item;

	descending_item_heap_init(&heap, nodes, 2);
	descending_item_heap_insert(&heap, &zero);
	descending_item_heap_insert(&heap, &one);

	printf("Max-heap:");
	while((item = descending_item_heap_pop(&heap)) != NULL) {
		printf(" %u", item->key);
	}

	printf("\n");
}

int main(void) {
	example_ascending();
	example_descending();

	return 0;
}
