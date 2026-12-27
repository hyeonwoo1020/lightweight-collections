/**
 * @file
 * @brief Checks both ends of a circular deque with fixed inputs.
 */
#include <lwc/deque.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initializing [] preserves the supplied slots and makes all three available. */
static void test_init_starts_empty_without_writing_slots(void) {
	struct lwc_deque deque;
	int old = 7;
	void* items[3] = { &old, &old, &old };
	bool initialized;

	initialized = lwc_deque_init(&deque, items, 3);

	assert(initialized);
	assert(lwc_deque_get_capacity(&deque) == 3);
	assert(lwc_deque_get_count(&deque) == 0);
	assert(lwc_deque_is_empty(&deque));
	assert(!lwc_deque_is_full(&deque));
	assert(lwc_deque_get_first(&deque) == NULL);
	assert(lwc_deque_get_last(&deque) == NULL);
	assert(items[0] == &old && items[1] == &old && items[2] == &old);
}

/* A missing array must leave the existing deque [1] intact. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	struct lwc_deque deque = { .items = items, .capacity = 1, .count = 1 };
	bool initialized;

	initialized = lwc_deque_init(&deque, NULL, 3);

	assert(!initialized);
	assert(lwc_deque_get_capacity(&deque) == 1);
	assert(lwc_deque_get_first(&deque) == &one);
}

/* Zero capacity must preserve the current head in the second slot. */
static void test_init_rejects_zero_capacity(void) {
	int two = 2;
	void* items[2] = { NULL, &two };
	struct lwc_deque deque = { .items = items, .capacity = 2, .count = 1, .head = 1 };
	bool initialized;

	initialized = lwc_deque_init(&deque, items, 0);

	assert(!initialized);
	assert(lwc_deque_get_capacity(&deque) == 2);
	assert(lwc_deque_get_first(&deque) == &two);
}

/* Neither end of an empty deque can return an item, even with stale slots. */
static void test_empty_pops_ignore_unused_slots(void) {
	int old = 7;
	void* items[1] = { &old };
	struct lwc_deque deque = { .items = items, .capacity = 1 };
	void* first;
	void* last;

	first = lwc_deque_pop_first(&deque);
	last = lwc_deque_pop_last(&deque);

	assert(first == NULL);
	assert(last == NULL);
	assert(lwc_deque_get_at(&deque, 0) == NULL);
	assert(lwc_deque_is_empty(&deque));
	assert(items[0] == &old);
}

/* Reject NULL at either end without changing [1] or using the free slot. */
static void test_push_rejects_null_at_both_ends(void) {
	int one = 1;
	void* items[2] = { &one, NULL };
	struct lwc_deque deque = { .items = items, .capacity = 2, .count = 1 };
	bool first;
	bool last;

	first = lwc_deque_push_first(&deque, NULL);
	last = lwc_deque_push_last(&deque, NULL);

	assert(!first && !last);
	assert(lwc_deque_get_count(&deque) == 1);
	assert(lwc_deque_get_first(&deque) == &one);
	assert(items[1] == NULL);
}

/* A one-slot deque rejects both pushes while full and can reuse the slot. */
static void test_single_slot_rejects_overflow_and_allows_reuse(void) {
	struct lwc_deque deque;
	void* items[1];
	int one = 1;
	int two = 2;
	bool initialized;
	bool pushed;
	void* popped;

	initialized = lwc_deque_init(&deque, items, 1);
	assert(initialized);
	pushed = lwc_deque_push_first(&deque, &one);
	assert(pushed);
	assert(lwc_deque_is_full(&deque));

	pushed = lwc_deque_push_first(&deque, &two);
	assert(!pushed);
	pushed = lwc_deque_push_last(&deque, &two);
	assert(!pushed);
	assert(lwc_deque_get_count(&deque) == 1);
	assert(lwc_deque_get_first(&deque) == &one);
	assert(lwc_deque_get_last(&deque) == &one);

	popped = lwc_deque_pop_last(&deque);
	assert(popped == &one);
	assert(lwc_deque_is_empty(&deque));
	pushed = lwc_deque_push_last(&deque, &two);
	assert(pushed);
	assert(lwc_deque_get_at(&deque, 0) == &two);
}

/* Prepend 2 and 1 to [3]. Slots [3, 1, 2] must read as [1, 2, 3]. */
static void test_push_first_wraps_and_indexes_from_the_front(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { &three };
	struct lwc_deque deque = { .items = items, .capacity = 3, .count = 1 };
	bool pushed;

	pushed = lwc_deque_push_first(&deque, &two);
	assert(pushed);
	pushed = lwc_deque_push_first(&deque, &one);

	assert(pushed);
	assert(items[0] == &three && items[1] == &one && items[2] == &two);
	assert(lwc_deque_get_first(&deque) == &one);
	assert(lwc_deque_get_last(&deque) == &three);
	assert(lwc_deque_get_at(&deque, 0) == &one);
	assert(lwc_deque_get_at(&deque, 1) == &two);
	assert(lwc_deque_get_at(&deque, 2) == &three);
	assert(lwc_deque_get_at(&deque, 3) == NULL);
}

/* Append 3 across the boundary, then pop [1, 2, 3] from both ends to leave [2]. */
static void test_push_last_and_pop_last_use_the_wrapped_slot(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { NULL, &one, &two };
	struct lwc_deque deque = { .items = items, .capacity = 3, .count = 2, .head = 1 };
	bool pushed;
	void* last;
	void* first;

	pushed = lwc_deque_push_last(&deque, &three);
	assert(pushed);
	assert(items[0] == &three);
	assert(lwc_deque_get_last(&deque) == &three);

	last = lwc_deque_pop_last(&deque);
	first = lwc_deque_pop_first(&deque);

	assert(last == &three && first == &one);
	assert(items[0] == NULL && items[1] == NULL);
	assert(lwc_deque_get_count(&deque) == 1);
	assert(lwc_deque_get_first(&deque) == &two);
	assert(lwc_deque_get_last(&deque) == &two);
}

/* Pop 1 from [1, 2] at the final physical slot. The new front is 2 at slot zero. */
static void test_pop_first_wraps_the_head_to_zero(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &two, &one };
	struct lwc_deque deque = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	void* popped;

	popped = lwc_deque_pop_first(&deque);

	assert(popped == &one);
	assert(deque.head == 0);
	assert(lwc_deque_get_first(&deque) == &two);
	assert(lwc_deque_get_at(&deque, 1) == NULL);
}

/* Clearing wrapped [2, 1] discards both entries without writing the array. */
static void test_clear_preserves_storage_and_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	struct lwc_deque deque = { .items = items, .capacity = 2, .count = 2, .head = 1 };

	lwc_deque_clear(&deque);

	assert(lwc_deque_is_empty(&deque));
	assert(lwc_deque_get_capacity(&deque) == 2);
	assert(items[0] == &one && items[1] == &two);
	assert(lwc_deque_get_at(&deque, 0) == NULL);
}

/* Traversal yields [2, 1, 1] across the boundary and leaves all entries in place. */
static void test_iterator_visits_wrapped_duplicates_from_front_to_back(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one, &one, &two };
	struct lwc_deque deque = { .items = items, .capacity = 3, .count = 3, .head = 2 };
	struct lwc_deque_iter iter;
	void* entry;

	lwc_deque_get_iter(&deque, &iter);

	entry = lwc_deque_iter_next(&iter);
	assert(entry == &two);
	entry = lwc_deque_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_deque_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_deque_iter_next(&iter);
	assert(entry == NULL);
	entry = lwc_deque_iter_next(&iter);
	assert(entry == NULL);
	assert(lwc_deque_get_count(&deque) == 3);
	assert(lwc_deque_get_first(&deque) == &two);
}

int main(void) {
	test_init_starts_empty_without_writing_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_empty_pops_ignore_unused_slots();
	test_push_rejects_null_at_both_ends();
	test_single_slot_rejects_overflow_and_allows_reuse();
	test_push_first_wraps_and_indexes_from_the_front();
	test_push_last_and_pop_last_use_the_wrapped_slot();
	test_pop_first_wraps_the_head_to_zero();
	test_clear_preserves_storage_and_capacity();
	test_iterator_visits_wrapped_duplicates_from_front_to_back();
	return 0;
}
