#include "benchmark.h"

#include <lwc/stack.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_STACK(int_stack, int)
#include <lwc/template.h>

static int_stack stack;
static int* slots[ITEM_COUNT];
static int values[ITEM_COUNT];
static int* popped[ITEM_COUNT];

/* Fill the empty stack with consecutive item pointers. */
static void push(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		int_stack_push(&stack, &values[i]);
	}
}

/* Drain the stack and retain every returned pointer for the LIFO check. */
static void pop(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		popped[i] = int_stack_pop(&stack);
	}
}

static void check_lifo(void) {
	size_t i;

	assert(int_stack_is_empty(&stack));
	for(i = 0; i < ITEM_COUNT; i++) {
		assert(popped[i] == &values[ITEM_COUNT - 1 - i]);
	}
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = "stack.push", .run = push },
		{ .name = "stack.pop", .run = pop, .check = check_lifo }
	};
	bool initialized;

	initialized = int_stack_init(&stack, slots, ITEM_COUNT);
	assert(initialized);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
