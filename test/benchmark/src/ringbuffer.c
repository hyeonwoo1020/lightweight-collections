#include "benchmark.h"

#include <lwc/ringbuffer.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(int_buffer, int*)
#include <lwc/template.h>

static int_buffer buffer;
static int* slots[MAX_ITEM_COUNT];
static int values[MAX_ITEM_COUNT];
static int replacements[MAX_ITEM_COUNT];
static int* evicted[MAX_ITEM_COUNT];
static int* popped[MAX_ITEM_COUNT];

/* Fill the buffer before measuring pushes that evict old entries. */
static void push(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_buffer_push(&buffer, &values[i], NULL);
	}
}

/* Overwrite each slot once, wrapping the head back to its original position. */
static void overwrite(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_buffer_push(&buffer, &replacements[i], &evicted[i]);
	}
}

/* Drain the replacement entries in FIFO order. */
static void pop(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_buffer_pop(&buffer, &popped[i]);
	}
}

static void check_fifo(size_t item_count) {
	size_t i;

	assert(int_buffer_is_empty(&buffer));
	for(i = 0; i < item_count; i++) {
		assert(evicted[i] == &values[i]);
		assert(popped[i] == &replacements[i]);
	}
}

void benchmark_suite(size_t item_count) {
	struct benchmark steps[] = {
		{ .name = "ringbuffer.push", .run = push },
		{ .name = "ringbuffer.push_overwrite", .run = overwrite },
		{ .name = "ringbuffer.pop", .run = pop, .check = check_fifo }
	};
	bool initialized;

	initialized = int_buffer_init(&buffer, slots, item_count);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "default");
}
