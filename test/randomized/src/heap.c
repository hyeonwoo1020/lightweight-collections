/**
 * @file
 * @brief Checks heap order and node indices against an array of expected priorities.
 */
#include <lwc/heap.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

enum { CAPACITY = 64, ITEM_COUNT = 128, PRIORITIES = 32, ABSENT = -1 };

struct item {
	int priority;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(item_heap, struct item, node, LWC_KEY_INT(priority))
#include <lwc/template.h>

/* Every expected item must own a distinct slot and follow its parent in priority order. */
static size_t check_heap(const item_heap* heap, const struct item* items, const int* expected) {
	const struct item* top = item_heap_get_top(heap);
	const struct item* parent;
	int minimum = PRIORITIES;
	size_t count = 0;
	size_t index;
	int i;

	for(i = 0; i < ITEM_COUNT; i++) {
		if(expected[i] == ABSENT)
			continue;

		assert(items[i].priority == expected[i]);
		index = items[i].node.index;
		assert(index < item_heap_get_count(heap));
		assert(heap->heap.nodes[index] == &items[i].node);
		if(index > 0) {
			parent = item_heap_from_node(heap->heap.nodes[(index - 1) / 2]);
			assert(parent->priority <= expected[i]);
		}

		if(expected[i] < minimum)
			minimum = expected[i];

		count++;
	}

	assert(item_heap_get_count(heap) == count);
	assert(item_heap_is_empty(heap) == (count == 0));
	assert(item_heap_is_full(heap) == (count == CAPACITY));
	if(count == 0)
		assert(top == NULL);
	else
		assert(top != NULL && top->priority == minimum);

	return count;
}

/* Mix insertions, removals, pops and key changes. A small key range forces ties. */
int main(void) {
	item_heap heap;
	struct lwc_heap_node* nodes[CAPACITY];
	struct item items[ITEM_COUNT] = {0};
	int expected[ITEM_COUNT];
	struct item* top;
	struct item* popped;
	size_t count;
	int i;
	int step;
	int action;
	int priority;
	bool initialized;
	bool inserted;

	initialized = item_heap_init(&heap, nodes, CAPACITY);
	assert(initialized);
	for(i = 0; i < ITEM_COUNT; i++) {
		expected[i] = ABSENT;
	}

	count = check_heap(&heap, items, expected);
	srand(42);
	for(step = 0; step < 10000; step++) {
		i = rand() % ITEM_COUNT;
		action = rand() % 10;
		priority = rand() % PRIORITIES;
		if(action == 0) {
			top = item_heap_get_top(&heap);
			popped = item_heap_pop(&heap);
			assert(popped == top);
			if(popped != NULL) {
				assert(popped->node.index == SIZE_MAX);
				expected[popped - items] = ABSENT;
			}
		} else if(expected[i] == ABSENT) {
			items[i].priority = priority;
			inserted = item_heap_insert(&heap, &items[i]);
			assert(inserted == (count < CAPACITY));
			if(inserted)
				expected[i] = priority;
		} else if(action <= 3) {
			item_heap_remove(&heap, &items[i]);
			assert(items[i].node.index == SIZE_MAX);
			expected[i] = ABSENT;
		} else {
			items[i].priority = priority;
			item_heap_update(&heap, &items[i]);
			expected[i] = priority;
		}

		count = check_heap(&heap, items, expected);
	}

	return 0;
}
