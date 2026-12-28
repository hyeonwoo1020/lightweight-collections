#include "benchmark.h"

#include <lwc/queue.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_QUEUE(int_queue, int*)
#include <lwc/template.h>

static int_queue queue;
static int* slots[MAX_ITEM_COUNT];
static int values[MAX_ITEM_COUNT];
static int* popped[MAX_ITEM_COUNT];

/* Fill the empty queue with consecutive item pointers. */
static void push(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_queue_push(&queue, &values[i]);
	}
}

/* Drain the queue and retain every returned pointer for the FIFO check. */
static void pop(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_queue_pop(&queue, &popped[i]);
	}
}

static void check_fifo(size_t item_count) {
	size_t i;

	assert(int_queue_is_empty(&queue));
	for(i = 0; i < item_count; i++) {
		assert(popped[i] == &values[i]);
	}
}

void benchmark_suite(size_t item_count) {
	struct benchmark steps[] = {
		{ .name = "queue.push", .run = push },
		{ .name = "queue.pop", .run = pop, .check = check_fifo }
	};
	bool initialized;

	initialized = int_queue_init(&queue, slots, item_count);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "default");
}
