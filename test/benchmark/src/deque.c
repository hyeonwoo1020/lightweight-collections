#include "benchmark.h"

#include <lwc/deque.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_DEQUE(int_deque, int)
#include <lwc/template.h>

static int_deque deque;
static int* slots[ITEM_COUNT];
static int values[ITEM_COUNT];
static int* popped[ITEM_COUNT];

/* Fill the empty deque with consecutive item pointers. */
static void push_first(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		int_deque_push_first(&deque, &values[i]);
	}
}

/* Drain the deque and retain every returned pointer for the FIFO check. */
static void pop_last(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		popped[i] = int_deque_pop_last(&deque);
	}
}

static void check_fifo(void) {
	size_t i;

	assert(int_deque_is_empty(&deque));
	for(i = 0; i < ITEM_COUNT; i++) {
		assert(popped[i] == &values[i]);
	}
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = "deque.push_first", .run = push_first },
		{ .name = "deque.pop_last", .run = pop_last, .check = check_fifo }
	};
	bool initialized;

	initialized = int_deque_init(&deque, slots, ITEM_COUNT);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
