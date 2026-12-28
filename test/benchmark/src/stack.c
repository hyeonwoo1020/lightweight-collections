#include "benchmark.h"

#include <lwc/stack.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_STACK(int_stack, int*)
#include <lwc/template.h>

static int_stack stack;
static int* slots[MAX_ITEM_COUNT];
static int values[MAX_ITEM_COUNT];
static int* popped[MAX_ITEM_COUNT];

/* Fill the empty stack with consecutive item pointers. */
static void push(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_stack_push(&stack, &values[i]);
	}
}

/* Drain the stack and retain every returned pointer for the LIFO check. */
static void pop(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_stack_pop(&stack, &popped[i]);
	}
}

static void check_lifo(size_t item_count) {
	size_t i;

	assert(int_stack_is_empty(&stack));
	for(i = 0; i < item_count; i++) {
		assert(popped[i] == &values[item_count - 1 - i]);
	}
}

void benchmark_suite(size_t item_count) {
	struct benchmark steps[] = {
		{ .name = "stack.push", .run = push },
		{ .name = "stack.pop", .run = pop, .check = check_lifo }
	};
	bool initialized;

	initialized = int_stack_init(&stack, slots, item_count);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "default");
}
