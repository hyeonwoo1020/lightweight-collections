#include "benchmark.h"

#include <lwc/deque.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_DEQUE(int_deque, int*)
#include <lwc/template.h>

static int_deque deque;
static int* slots[MAX_ITEM_COUNT];
static int values[MAX_ITEM_COUNT];
static int* popped[MAX_ITEM_COUNT];

/* Fill the empty deque with consecutive item pointers. */
static void push_first(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_deque_push_first(&deque, &values[i]);
	}
}

/* Drain the deque and retain every returned pointer for the FIFO check. */
static void pop_last(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_deque_pop_last(&deque, &popped[i]);
	}
}

static void check_fifo(size_t item_count) {
	size_t i;

	assert(int_deque_is_empty(&deque));
	for(i = 0; i < item_count; i++) {
		assert(popped[i] == &values[i]);
	}
}

void benchmark_suite(size_t item_count) {
	struct benchmark steps[] = {
		{ .name = "deque.push_first", .run = push_first },
		{ .name = "deque.pop_last", .run = pop_last, .check = check_fifo }
	};
	bool initialized;

	initialized = int_deque_init(&deque, slots, item_count);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "default");
}
