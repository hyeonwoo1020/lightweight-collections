/**
 * @file
 * @brief Checks typed stack operations with integer values.
 */
#include <lwc/stack.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_STACK(int_stack, int)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a stack"
#endif

/* The stack must reject a missing array. */
static void test_init_rejects_null_array(void) {
	int_stack stack;
	bool initialized;

	initialized = int_stack_init(&stack, NULL, 1);

	assert(!initialized);
}

/* The stack must reject zero capacity even when storage is available. */
static void test_init_rejects_zero_capacity(void) {
	int_stack stack;
	int items[1];
	bool initialized;

	initialized = int_stack_init(&stack, items, 0);

	assert(!initialized);
}

/* Both pop and get_top must preserve their outputs on an empty stack. */
static void test_pop_preserves_output_when_empty(void) {
	int_stack stack;
	int items[1];
	int value = 42;
	int item = 99;
	bool initialized;
	bool popped;
	bool found;

	initialized = int_stack_init(&stack, items, 1);
	assert(initialized);

	popped = int_stack_pop(&stack, &value);

	assert(!popped);
	assert(value == 42);
	assert(int_stack_is_empty(&stack));
	found = int_stack_get_top(&stack, &item);
	assert(!found);
	assert(item == 99);
}

/* Slots [1, 2, 3] stay intact after rejecting 4. Traversal visits [3, 2, 1]. */
static void test_stack_foreach_visits_full_stack_newest_first(void) {
	int_stack stack;
	int items[3];
	int* slot;
	int value;
	int visited[3];
	size_t count = 0;
	int item;
	bool initialized;
	bool pushed;
	bool popped;
	bool found;

	initialized = int_stack_init(&stack, items, 3);
	assert(initialized);
	pushed = int_stack_push(&stack, 1);
	assert(pushed);
	pushed = int_stack_push(&stack, 2);
	assert(pushed);
	pushed = int_stack_push(&stack, 3);
	assert(pushed);
	assert(int_stack_is_full(&stack));
	pushed = int_stack_push(&stack, 4);
	assert(!pushed);
	assert(items[0] == 1 && items[1] == 2 && items[2] == 3);

	LWC_FOREACH(int_stack, &stack, slot) {
		assert(count < 3);
		visited[count++] = *slot;
	}

	assert(count == 3);
	assert(visited[0] == 3);
	assert(visited[1] == 2);
	assert(visited[2] == 1);
	assert(int_stack_get_count(&stack) == 3);
	found = int_stack_get_top(&stack, &item);
	assert(found);
	assert(item == 3);

	popped = int_stack_pop(&stack, &value);
	assert(popped);
	assert(value == 3);
	popped = int_stack_pop(&stack, &value);
	assert(popped);
	assert(value == 2);
	found = int_stack_get_top(&stack, &item);
	assert(found);
	assert(item == 1);
}

/* Reading 20 leaves [10, 20] intact. Reusing the top slot does not change the copy. */
static void test_get_top_copies_value_without_removing_it(void) {
	int items[2] = { 10, 20 };
	int_stack stack = { .items = items, .capacity = 2, .count = 2 };
	int top;
	bool found;

	found = int_stack_get_top(&stack, &top);

	assert(found);
	assert(top == 20);
	assert(int_stack_get_count(&stack) == 2);
	assert(items[0] == 10 && items[1] == 20);

	items[1] = 30;
	assert(top == 20);
}

/* Store the same value twice. Clear [1, 1] to [] without modifying the slots. */
static void test_clear_drops_all_occurrences_without_changing_the_slots(void) {
	int_stack stack;
	int items[2];
	bool initialized;
	bool pushed;

	initialized = int_stack_init(&stack, items, 2);
	assert(initialized);
	pushed = int_stack_push(&stack, 1);
	assert(pushed);
	pushed = int_stack_push(&stack, 1);
	assert(pushed);
	assert(int_stack_get_count(&stack) == 2);

	int_stack_clear(&stack);

	assert(int_stack_is_empty(&stack));
	assert(int_stack_get_capacity(&stack) == 2);
	assert(items[0] == 1 && items[1] == 1);
}

/* Push 0, then discard -1 from [0, -1]. Reusing the slot must preserve the popped 0. */
static void test_zero_survives_discard_and_slot_reuse(void) {
	int items[2];
	int_stack stack = { .items = items, .capacity = 2 };
	int value = 7;
	int item;
	bool pushed;
	bool popped;
	bool found;

	pushed = int_stack_push(&stack, 0);
	assert(pushed);
	pushed = int_stack_push(&stack, -1);
	assert(pushed);

	popped = int_stack_pop(&stack, NULL);
	assert(popped);
	found = int_stack_get_top(&stack, &item);
	assert(found);
	assert(item == 0);
	popped = int_stack_pop(&stack, &value);
	assert(popped);
	pushed = int_stack_push(&stack, 8);

	assert(pushed);
	assert(items[0] == 8);
	assert(value == 0);
}

/* A lookup without an output must fail and leave [1] intact. */
static void test_get_top_rejects_null_output(void) {
	int items[1] = { 1 };
	int_stack stack = { .items = items, .capacity = 1, .count = 1 };
	bool top;

	top = int_stack_get_top(&stack, NULL);

	assert(!top);
	assert(int_stack_get_count(&stack) == 1);
	assert(items[0] == 1);
}

int main(void) {
	test_get_top_rejects_null_output();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_pop_preserves_output_when_empty();
	test_stack_foreach_visits_full_stack_newest_first();
	test_get_top_copies_value_without_removing_it();
	test_clear_drops_all_occurrences_without_changing_the_slots();
	test_zero_survives_discard_and_slot_reuse();
	return 0;
}
