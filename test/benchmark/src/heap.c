#include "benchmark.h"

#include <lwc/heap.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

struct item {
	unsigned int priority;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(item_heap, struct item, node, LWC_KEY_UINT(priority))
#include <lwc/template.h>

static item_heap heap;
static struct lwc_heap_node* nodes[MAX_ITEM_COUNT];
static struct item items[MAX_ITEM_COUNT];
static struct item* popped[MAX_ITEM_COUNT];

/* Fill the heap with distinct priorities in shuffled order. */
static void insert_items(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		item_heap_insert(&heap, &items[i]);
	}
}

/* Pop minima until the heap is empty again. */
static void pop_items(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		popped[i] = item_heap_pop(&heap);
	}
}

static void check_priorities(size_t item_count) {
	size_t i;

	assert(item_heap_is_empty(&heap));
	for(i = 0; i < item_count; i++) {
		assert(popped[i] != NULL);
		assert(popped[i]->priority == i);
	}
}

void benchmark_suite(size_t item_count) {
	struct benchmark steps[] = {
		{ .name = "heap.insert", .run = insert_items },
		{ .name = "heap.pop", .run = pop_items, .check = check_priorities }
	};
	static unsigned int priorities[MAX_ITEM_COUNT];
	size_t i;
	bool initialized;

	benchmark_shuffle(priorities, item_count);
	for(i = 0; i < item_count; i++) {
		items[i].priority = priorities[i];
	}

	initialized = item_heap_init(&heap, nodes, item_count);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "default");
}
