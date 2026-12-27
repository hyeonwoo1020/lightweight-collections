#include "benchmark.h"

#include <lwc/ringbuffer.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(int_buffer, int)
#include <lwc/template.h>

static int_buffer buffer;
static int* slots[ITEM_COUNT];
static int values[ITEM_COUNT];
static int replacements[ITEM_COUNT];
static int* evicted[ITEM_COUNT];
static int* popped[ITEM_COUNT];

/* Fill the buffer before measuring pushes that evict old entries. */
static void push(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		int_buffer_push(&buffer, &values[i]);
	}
}

/* Overwrite each slot once, wrapping the head back to its original position. */
static void overwrite(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		evicted[i] = int_buffer_push(&buffer, &replacements[i]);
	}
}

/* Drain the replacement entries in FIFO order. */
static void pop(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		popped[i] = int_buffer_pop(&buffer);
	}
}

static void check_fifo(void) {
	size_t i;

	assert(int_buffer_is_empty(&buffer));
	for(i = 0; i < ITEM_COUNT; i++) {
		assert(evicted[i] == &values[i]);
		assert(popped[i] == &replacements[i]);
	}
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = "ringbuffer.push", .run = push },
		{ .name = "ringbuffer.push_full", .run = overwrite },
		{ .name = "ringbuffer.pop", .run = pop, .check = check_fifo }
	};
	bool initialized;

	initialized = int_buffer_init(&buffer, slots, ITEM_COUNT);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
