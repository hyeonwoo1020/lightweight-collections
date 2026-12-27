#include "benchmark.h"

#include <lwc/queue.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_QUEUE(int_queue, int)
#include <lwc/template.h>

static int_queue queue;
static int* slots[ITEM_COUNT];
static int values[ITEM_COUNT];
static int* popped[ITEM_COUNT];

/* Fill the empty queue with consecutive item pointers. */
static void push(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		int_queue_push(&queue, &values[i]);
	}
}

/* Drain the queue and retain every returned pointer for the FIFO check. */
static void pop(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		popped[i] = int_queue_pop(&queue);
	}
}

static void check_fifo(void) {
	size_t i;

	assert(int_queue_is_empty(&queue));
	for(i = 0; i < ITEM_COUNT; i++) {
		assert(popped[i] == &values[i]);
	}
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = "queue.push", .run = push },
		{ .name = "queue.pop", .run = pop, .check = check_fifo }
	};
	bool initialized;

	initialized = int_queue_init(&queue, slots, ITEM_COUNT);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
