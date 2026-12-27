/**
 * @file
 * @brief Checks typed stack operations with caller-owned item pointers.
 */
#include <lwc/stack.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct event {
	int id;
};

#define LWC_TEMPLATE LWC_STACK(event_stack, struct event)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a stack"
#endif

/* The stack must reject a missing pointer array. */
static void test_init_rejects_null_array(void) {
	event_stack stack;
	bool initialized;

	initialized = event_stack_init(&stack, NULL, 1);

	assert(!initialized);
}

/* The stack must reject zero capacity even when storage is available. */
static void test_init_rejects_zero_capacity(void) {
	event_stack stack;
	struct event* items[1];
	bool initialized;

	initialized = event_stack_init(&stack, items, 0);

	assert(!initialized);
}

/* A NULL push leaves [] empty. A subsequent stack pop returns NULL. */
static void test_stack_rejects_null_and_returns_null_when_empty(void) {
	event_stack stack;
	struct event* items[1];
	struct event* popped;
	bool initialized;
	bool pushed;

	initialized = event_stack_init(&stack, items, 1);
	assert(initialized);

	pushed = event_stack_push(&stack, NULL);
	popped = event_stack_pop(&stack);

	assert(!pushed);
	assert(popped == NULL);
	assert(event_stack_is_empty(&stack));
	assert(event_stack_get_top(&stack) == NULL);
}

/* Slots [1, 2, 3] stay intact after rejecting 4. Traversal visits [3, 2, 1]. */
static void test_stack_foreach_visits_full_stack_newest_first(void) {
	event_stack stack;
	struct event* items[3];
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event four = { .id = 4 };
	struct event* event;
	struct event* visited[3];
	size_t count = 0;
	bool initialized;
	bool pushed;

	initialized = event_stack_init(&stack, items, 3);
	assert(initialized);
	pushed = event_stack_push(&stack, &one);
	assert(pushed);
	pushed = event_stack_push(&stack, &two);
	assert(pushed);
	pushed = event_stack_push(&stack, &three);
	assert(pushed);
	assert(event_stack_is_full(&stack));
	pushed = event_stack_push(&stack, &four);
	assert(!pushed);
	assert(items[0] == &one && items[1] == &two && items[2] == &three);

	LWC_FOREACH(event_stack, &stack, event) {
		assert(count < 3);
		visited[count++] = event;
	}

	assert(count == 3);
	assert(visited[0] == &three);
	assert(visited[1] == &two);
	assert(visited[2] == &one);
	assert(event_stack_get_count(&stack) == 3);
	assert(event_stack_get_top(&stack) == &three);
	event = event_stack_pop(&stack);
	assert(event == &three);
	assert(items[2] == NULL);
	event = event_stack_pop(&stack);
	assert(event == &two);
	assert(event_stack_get_top(&stack) == &one);
}

/* Store the same pointer twice. Clear [1, 1] to [] without modifying the item. */
static void test_clear_drops_all_occurrences_without_changing_the_item(void) {
	event_stack stack;
	struct event* items[2];
	struct event one = { .id = 1 };
	bool initialized;
	bool pushed;

	initialized = event_stack_init(&stack, items, 2);
	assert(initialized);
	pushed = event_stack_push(&stack, &one);
	assert(pushed);
	pushed = event_stack_push(&stack, &one);
	assert(pushed);
	assert(event_stack_get_count(&stack) == 2);

	event_stack_clear(&stack);

	assert(event_stack_is_empty(&stack));
	assert(event_stack_get_capacity(&stack) == 2);
	assert(one.id == 1);
}

int main(void) {
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_stack_rejects_null_and_returns_null_when_empty();
	test_stack_foreach_visits_full_stack_newest_first();
	test_clear_drops_all_occurrences_without_changing_the_item();
	return 0;
}
