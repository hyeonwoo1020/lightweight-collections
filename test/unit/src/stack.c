/**
 * @file
 * @brief Checks LIFO order and circular slot reuse with fixed inputs.
 */
#include <lwc/stack.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initializing [] preserves the supplied slots and starts with no top entry. */
static void test_init_starts_empty_without_writing_slots(void) {
	struct lwc_stack stack;
	int old = 7;
	void* items[2] = { &old, &old };
	bool initialized;

	initialized = lwc_stack_init(&stack, items, 2);

	assert(initialized);
	assert(lwc_stack_get_capacity(&stack) == 2);
	assert(lwc_stack_get_count(&stack) == 0);
	assert(lwc_stack_is_empty(&stack));
	assert(!lwc_stack_is_full(&stack));
	assert(lwc_stack_get_top(&stack) == NULL);
	assert(items[0] == &old && items[1] == &old);
}

/* A missing array must leave the existing stack [1] intact. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	struct lwc_stack stack = { .items = items, .capacity = 1, .count = 1 };
	bool initialized;

	initialized = lwc_stack_init(&stack, NULL, 3);

	assert(!initialized);
	assert(lwc_stack_get_capacity(&stack) == 1);
	assert(lwc_stack_get_top(&stack) == &one);
}

/* Zero capacity must preserve the top in the second slot. */
static void test_init_rejects_zero_capacity(void) {
	int two = 2;
	void* items[2] = { NULL, &two };
	struct lwc_stack stack = { .items = items, .capacity = 2, .count = 1, .head = 1 };
	bool initialized;

	initialized = lwc_stack_init(&stack, items, 0);

	assert(!initialized);
	assert(lwc_stack_get_capacity(&stack) == 2);
	assert(lwc_stack_get_top(&stack) == &two);
}

/* Reject a NULL item without moving the top of [1]. */
static void test_push_rejects_null_item(void) {
	int one = 1;
	void* items[2] = { &one, NULL };
	struct lwc_stack stack = { .items = items, .capacity = 2, .count = 1 };
	bool pushed;

	pushed = lwc_stack_push(&stack, NULL);

	assert(!pushed);
	assert(lwc_stack_get_count(&stack) == 1);
	assert(lwc_stack_get_top(&stack) == &one);
}

/* A one-slot stack holds [1], rejects 2 and can hold [2] after a pop. */
static void test_full_stack_preserves_only_entry_until_popped(void) {
	struct lwc_stack stack;
	void* items[1];
	int one = 1;
	int two = 2;
	bool initialized;
	bool pushed;
	void* popped;

	initialized = lwc_stack_init(&stack, items, 1);
	assert(initialized);
	pushed = lwc_stack_push(&stack, &one);
	assert(pushed);
	assert(lwc_stack_is_full(&stack));

	pushed = lwc_stack_push(&stack, &two);

	assert(!pushed);
	assert(lwc_stack_get_count(&stack) == 1);
	assert(lwc_stack_get_top(&stack) == &one);

	popped = lwc_stack_pop(&stack);
	assert(popped == &one);
	assert(lwc_stack_is_empty(&stack));
	pushed = lwc_stack_push(&stack, &two);
	assert(pushed);
	assert(lwc_stack_get_top(&stack) == &two);
}

/* Prepending 2 and 3 to [1] wraps the top and produces pop order [3, 2, 1]. */
static void test_push_wraps_before_slot_zero_and_pop_restores_previous_top(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { &one, NULL, NULL };
	struct lwc_stack stack = { .items = items, .capacity = 3, .count = 1 };
	bool pushed;
	void* popped;

	pushed = lwc_stack_push(&stack, &two);
	assert(pushed);
	pushed = lwc_stack_push(&stack, &three);

	assert(pushed);
	assert(items[0] == &one && items[1] == &three && items[2] == &two);
	assert(lwc_stack_is_full(&stack));
	assert(lwc_stack_get_top(&stack) == &three);

	popped = lwc_stack_pop(&stack);
	assert(popped == &three);
	assert(lwc_stack_get_top(&stack) == &two);
	popped = lwc_stack_pop(&stack);
	assert(popped == &two);
	assert(lwc_stack_get_top(&stack) == &one);
	popped = lwc_stack_pop(&stack);
	assert(popped == &one);
	assert(lwc_stack_is_empty(&stack));
}

/* Clearing [2, 1] leaves old slots untouched. Popping [] ignores them. */
static void test_clear_discards_wrapped_entries_and_preserves_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	struct lwc_stack stack = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	void* popped;
	bool pushed;

	lwc_stack_clear(&stack);
	popped = lwc_stack_pop(&stack);

	assert(popped == NULL);
	assert(lwc_stack_is_empty(&stack));
	assert(lwc_stack_get_capacity(&stack) == 2);
	assert(items[0] == &one && items[1] == &two);

	pushed = lwc_stack_push(&stack, &one);
	assert(pushed);
	assert(lwc_stack_get_top(&stack) == &one);
}

/* Traversal yields [2, 1, 1] from top to bottom without popping any entry. */
static void test_iterator_visits_wrapped_duplicates_in_pop_order(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one, &two, &one };
	struct lwc_stack stack = { .items = items, .capacity = 3, .count = 3, .head = 1 };
	struct lwc_stack_iter iter;
	void* entry;

	lwc_stack_get_iter(&stack, &iter);

	entry = lwc_stack_iter_next(&iter);
	assert(entry == &two);
	entry = lwc_stack_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_stack_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_stack_iter_next(&iter);
	assert(entry == NULL);
	entry = lwc_stack_iter_next(&iter);
	assert(entry == NULL);
	assert(lwc_stack_get_count(&stack) == 3);
	assert(lwc_stack_get_top(&stack) == &two);
}

int main(void) {
	test_init_starts_empty_without_writing_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_push_rejects_null_item();
	test_full_stack_preserves_only_entry_until_popped();
	test_push_wraps_before_slot_zero_and_pop_restores_previous_top();
	test_clear_discards_wrapped_entries_and_preserves_capacity();
	test_iterator_visits_wrapped_duplicates_in_pop_order();
	return 0;
}
