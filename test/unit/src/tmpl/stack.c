/**
 * @file
 * @brief Checks LIFO order and contiguous storage of pointers and integers.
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

#define LWC_TEMPLATE LWC_STACK(pointer_stack, void*)
#include <lwc/template.h>

/* Initializing [] preserves the supplied slots and starts with no top entry. */
static void test_init_starts_empty_without_writing_slots(void) {
	pointer_stack stack;
	int old = 7;
	void* items[2] = { &old, &old };
	void* item = &old;
	bool initialized;
	bool found;

	initialized = pointer_stack_init(&stack, items, 2);

	assert(initialized);
	assert(pointer_stack_get_capacity(&stack) == 2);
	assert(pointer_stack_get_count(&stack) == 0);
	assert(pointer_stack_is_empty(&stack));
	assert(!pointer_stack_is_full(&stack));
	found = pointer_stack_get_top(&stack, &item);
	assert(!found);
	assert(item == &old);
	assert(items[0] == &old && items[1] == &old);
}

/* A missing array must leave the existing stack [1] intact. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	pointer_stack stack = { .items = items, .capacity = 1, .count = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_stack_init(&stack, NULL, 3);

	assert(!initialized);
	assert(pointer_stack_get_capacity(&stack) == 1);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &one);
}

/* Zero capacity must preserve the top in the second slot. */
static void test_init_rejects_zero_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	pointer_stack stack = { .items = items, .capacity = 2, .count = 2 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_stack_init(&stack, items, 0);

	assert(!initialized);
	assert(pointer_stack_get_capacity(&stack) == 2);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &two);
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

/* Push NULL onto [1]. Its occupied slot is distinct from an empty stack. */
static void test_push_and_pop_accept_null_pointer(void) {
	int one = 1;
	void* items[2] = { &one, &one };
	pointer_stack stack = { .items = items, .capacity = 2, .count = 1 };
	void* value = &one;
	void* item = &one;
	bool pushed;
	bool popped;
	bool found;

	pushed = pointer_stack_push(&stack, NULL);

	assert(pushed);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == NULL);
	assert(items[1] == NULL);

	popped = pointer_stack_pop(&stack, &value);

	assert(popped);
	assert(value == NULL);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &one);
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

/* A one-slot stack holds [1], rejects 2 and can hold [2] after a pop. */
static void test_full_stack_preserves_only_entry_until_popped(void) {
	pointer_stack stack;
	void* items[1];
	int one = 1;
	int two = 2;
	void* item;
	bool initialized;
	bool pushed;
	void* popped;
	bool success;
	bool found;

	initialized = pointer_stack_init(&stack, items, 1);
	assert(initialized);
	pushed = pointer_stack_push(&stack, &one);
	assert(pushed);
	assert(pointer_stack_is_full(&stack));

	pushed = pointer_stack_push(&stack, &two);

	assert(!pushed);
	assert(pointer_stack_get_count(&stack) == 1);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &one);

	success = pointer_stack_pop(&stack, &popped);
	assert(success);
	assert(popped == &one);
	assert(pointer_stack_is_empty(&stack));
	pushed = pointer_stack_push(&stack, &two);
	assert(pushed);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &two);
}

/* Check [1] -> [1, 2] -> [1, 2, 3] after each push, then pop in order [3, 2, 1]. */
static void test_push_fills_consecutive_slots_and_pop_restores_previous_top(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = {0};
	pointer_stack stack;
	void* item;
	bool initialized;
	bool pushed;
	void* popped;
	bool success;
	bool found;

	initialized = pointer_stack_init(&stack, items, 3);
	assert(initialized);

	pushed = pointer_stack_push(&stack, &one);

	assert(pushed);
	assert(stack.count == 1);
	assert(items[0] == &one);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &one);

	pushed = pointer_stack_push(&stack, &two);

	assert(pushed);
	assert(stack.count == 2);
	assert(items[0] == &one && items[1] == &two);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &two);

	pushed = pointer_stack_push(&stack, &three);

	assert(pushed);
	assert(stack.count == 3);
	assert(items[0] == &one && items[1] == &two && items[2] == &three);
	assert(pointer_stack_is_full(&stack));
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &three);

	success = pointer_stack_pop(&stack, &popped);
	assert(success);
	assert(popped == &three);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &two);
	success = pointer_stack_pop(&stack, &popped);
	assert(success);
	assert(popped == &two);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &one);
	success = pointer_stack_pop(&stack, &popped);
	assert(success);
	assert(popped == &one);
	assert(pointer_stack_is_empty(&stack));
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

/* Clearing [1, 2] leaves old slots untouched. Popping [] ignores them. */
static void test_clear_preserves_slots_and_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	pointer_stack stack = { .items = items, .capacity = 2, .count = 2 };
	void* popped = &one;
	void* item;
	bool pushed;
	bool success;
	bool found;

	pointer_stack_clear(&stack);
	success = pointer_stack_pop(&stack, &popped);

	assert(!success);
	assert(popped == &one);
	assert(pointer_stack_is_empty(&stack));
	assert(pointer_stack_get_capacity(&stack) == 2);
	assert(items[0] == &one && items[1] == &two);

	pushed = pointer_stack_push(&stack, &one);
	assert(pushed);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &one);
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

/* Traverse [1, 1, 2] from top to bottom as [2, 1, 1] without popping any entry. */
static void test_iterator_visits_duplicates_in_pop_order(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one, &one, &two };
	pointer_stack stack = { .items = items, .capacity = 3, .count = 3 };
	pointer_stack_iter iter;
	void** entry;
	void* item;
	bool found;

	pointer_stack_get_iter(&stack, &iter);

	entry = pointer_stack_iter_next(&iter);
	assert(entry == &items[2]);
	entry = pointer_stack_iter_next(&iter);
	assert(entry == &items[1]);
	entry = pointer_stack_iter_next(&iter);
	assert(entry == &items[0]);
	entry = pointer_stack_iter_next(&iter);
	assert(entry == NULL);
	entry = pointer_stack_iter_next(&iter);
	assert(entry == NULL);
	assert(pointer_stack_get_count(&stack) == 3);
	found = pointer_stack_get_top(&stack, &item);
	assert(found);
	assert(item == &two);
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

/* Update [1, 2] through its slots and pop 20 before 10. */
static void test_foreach_updates_slots_without_changing_pop_order(void) {
	int items[2] = { 1, 2 };
	int_stack stack = { .items = items, .capacity = 2, .count = 2 };
	const int replacements[2] = { 20, 10 };
	size_t count = 0;
	int* slot;
	int value;
	bool popped;

	LWC_FOREACH(int_stack, &stack, slot) {
		assert(count < 2);
		*slot = replacements[count++];
	}

	assert(count == 2);
	assert(int_stack_get_count(&stack) == 2);
	popped = int_stack_pop(&stack, &value);
	assert(popped);
	assert(value == 20);
	popped = int_stack_pop(&stack, &value);
	assert(popped);
	assert(value == 10);
}

int main(void) {
	test_init_starts_empty_without_writing_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_pop_preserves_output_when_empty();
	test_get_top_rejects_null_output();
	test_push_and_pop_accept_null_pointer();
	test_zero_survives_discard_and_slot_reuse();
	test_full_stack_preserves_only_entry_until_popped();
	test_push_fills_consecutive_slots_and_pop_restores_previous_top();
	test_get_top_copies_value_without_removing_it();
	test_clear_preserves_slots_and_capacity();
	test_clear_drops_all_occurrences_without_changing_the_slots();
	test_iterator_visits_duplicates_in_pop_order();
	test_stack_foreach_visits_full_stack_newest_first();
	test_foreach_updates_slots_without_changing_pop_order();

	return 0;
}
