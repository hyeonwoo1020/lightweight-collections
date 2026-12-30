/**
 * @file
 * @brief Checks both ends of a circular deque with pointers and structures.
 */
#include <lwc/deque.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct event {
	int id;
};

#define LWC_TEMPLATE LWC_DEQUE(event_deque, struct event)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a deque"
#endif

#if defined(LWC_TMPL_PUSH_BACK) || defined(LWC_TMPL_POP_FRONT)
#error "Circular array helpers leaked from the deque template"
#endif

#define LWC_TEMPLATE LWC_DEQUE(pointer_deque, void*)
#include <lwc/template.h>

/* Initializing [] preserves the supplied slots and makes all three available. */
static void test_init_starts_empty_without_writing_slots(void) {
	pointer_deque deque;
	int old = 7;
	void* items[3] = { &old, &old, &old };
	void* item = &old;
	bool initialized;
	bool found;

	initialized = pointer_deque_init(&deque, items, 3);

	assert(initialized);
	assert(pointer_deque_get_capacity(&deque) == 3);
	assert(pointer_deque_get_count(&deque) == 0);
	assert(pointer_deque_is_empty(&deque));
	assert(!pointer_deque_is_full(&deque));
	found = pointer_deque_get_first(&deque, &item);
	assert(!found);
	assert(item == &old);
	found = pointer_deque_get_last(&deque, &item);
	assert(!found);
	assert(item == &old);
	assert(items[0] == &old && items[1] == &old && items[2] == &old);
}

/* A missing array must leave the existing deque [1] intact. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	pointer_deque deque = { .items = items, .capacity = 1, .count = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_deque_init(&deque, NULL, 3);

	assert(!initialized);
	assert(pointer_deque_get_capacity(&deque) == 1);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == &one);
}

/* Zero capacity must preserve the current head in the second slot. */
static void test_init_rejects_zero_capacity(void) {
	int two = 2;
	void* items[2] = { NULL, &two };
	pointer_deque deque = { .items = items, .capacity = 2, .count = 1, .head = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_deque_init(&deque, items, 0);

	assert(!initialized);
	assert(pointer_deque_get_capacity(&deque) == 2);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == &two);
}

/* Neither end of an empty deque can return an item, even with stale slots. */
static void test_empty_pops_ignore_unused_slots(void) {
	int old = 7;
	void* items[1] = { &old };
	pointer_deque deque = { .items = items, .capacity = 1 };
	void* first = &old;
	void* last = &old;
	void* item = &old;
	bool success;
	bool found;

	success = pointer_deque_pop_first(&deque, &first);
	assert(!success);
	success = pointer_deque_pop_last(&deque, &last);

	assert(!success);
	assert(first == &old);
	assert(last == &old);
	found = pointer_deque_get_at(&deque, 0, &item);
	assert(!found);
	assert(item == &old);
	assert(pointer_deque_is_empty(&deque));
	assert(items[0] == &old);
}

/* Lookups and pops on [] must fail without changing their outputs. */
static void test_empty_deque_has_no_endpoints(void) {
	event_deque deque;
	struct event items[1];
	struct event first = { .id = 7 };
	struct event last = { .id = 7 };
	struct event item = { .id = 99 };
	bool initialized;
	bool success;
	bool found;

	initialized = event_deque_init(&deque, items, 1);
	assert(initialized);

	success = event_deque_pop_first(&deque, &first);
	assert(!success);
	success = event_deque_pop_last(&deque, &last);

	assert(!success);
	assert(first.id == 7);
	assert(last.id == 7);
	assert(event_deque_is_empty(&deque));
	found = event_deque_get_first(&deque, &item);
	assert(!found);
	assert(item.id == 99);
	found = event_deque_get_last(&deque, &item);
	assert(!found);
	assert(item.id == 99);
	found = event_deque_get_at(&deque, 0, &item);
	assert(!found);
	assert(item.id == 99);
}

/* A lookup without an output must fail and leave [1] intact. */
static void test_getters_reject_null_output(void) {
	struct event items[1] = { { 1 } };
	event_deque deque = { .items = items, .capacity = 1, .count = 1 };
	bool first;
	bool last;
	bool indexed;

	first = event_deque_get_first(&deque, NULL);
	last = event_deque_get_last(&deque, NULL);
	indexed = event_deque_get_at(&deque, 0, NULL);

	assert(!first);
	assert(!last);
	assert(!indexed);
	assert(event_deque_get_count(&deque) == 1);
	assert(items[0].id == 1);
}

/* Prepend and append NULL to [1] to obtain [NULL, 1, NULL]. */
static void test_push_accepts_null_at_both_ends(void) {
	int one = 1;
	void* items[3] = { &one, &one, &one };
	pointer_deque deque = { .items = items, .capacity = 3, .count = 1 };
	void* item = &one;
	bool first;
	bool last;
	bool found;

	first = pointer_deque_push_first(&deque, NULL);
	last = pointer_deque_push_last(&deque, NULL);

	assert(first && last);
	assert(pointer_deque_get_count(&deque) == 3);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == NULL);
	item = &one;
	found = pointer_deque_get_last(&deque, &item);
	assert(found);
	assert(item == NULL);
	assert(items[2] == NULL && items[1] == NULL);
}

/* Discard both ends of [1, 2, 3] without outputs and leave [2]. */
static void test_pop_discards_both_ends_without_outputs(void) {
	struct event items[3] = { { 1 }, { 2 }, { 3 } };
	event_deque deque = { .items = items, .capacity = 3, .count = 3 };
	struct event item;
	bool first;
	bool last;
	bool found;

	first = event_deque_pop_first(&deque, NULL);
	last = event_deque_pop_last(&deque, NULL);

	assert(first && last);
	assert(event_deque_get_count(&deque) == 1);
	found = event_deque_get_first(&deque, &item);
	assert(found);
	assert(item.id == 2);
	assert(items[1].id == 2);
}

/* A one-slot deque rejects both pushes while full and can reuse the slot. */
static void test_single_slot_rejects_overflow_and_allows_reuse(void) {
	pointer_deque deque;
	void* items[1];
	int one = 1;
	int two = 2;
	void* item;
	bool initialized;
	bool pushed;
	void* popped;
	bool success;
	bool found;

	initialized = pointer_deque_init(&deque, items, 1);
	assert(initialized);
	pushed = pointer_deque_push_first(&deque, &one);
	assert(pushed);
	assert(pointer_deque_is_full(&deque));

	pushed = pointer_deque_push_first(&deque, &two);
	assert(!pushed);
	pushed = pointer_deque_push_last(&deque, &two);
	assert(!pushed);
	assert(pointer_deque_get_count(&deque) == 1);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == &one);
	found = pointer_deque_get_last(&deque, &item);
	assert(found);
	assert(item == &one);

	success = pointer_deque_pop_last(&deque, &popped);
	assert(success);
	assert(popped == &one);
	assert(pointer_deque_is_empty(&deque));
	pushed = pointer_deque_push_last(&deque, &two);
	assert(pushed);
	found = pointer_deque_get_at(&deque, 0, &item);
	assert(found);
	assert(item == &two);
}

/* Pushing at either end of a full [1] must preserve the only entry. */
static void test_full_deque_rejects_both_pushes(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[1] = { one };
	event_deque deque = { .items = items, .capacity = 1, .count = 1 };
	struct event item;
	bool first;
	bool last;
	bool found;

	first = event_deque_push_first(&deque, two);
	last = event_deque_push_last(&deque, two);

	assert(!first && !last);
	assert(event_deque_is_full(&deque));
	found = event_deque_get_first(&deque, &item);
	assert(found);
	assert(item.id == 1);
	found = event_deque_get_last(&deque, &item);
	assert(found);
	assert(item.id == 1);
}

/* Prepend 2 and 1 to [3]. Slots [3, 1, 2] must read as [1, 2, 3]. */
static void test_push_first_wraps_and_indexes_from_the_front(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { &three };
	pointer_deque deque = { .items = items, .capacity = 3, .count = 1 };
	void* item;
	bool pushed;
	bool found;

	pushed = pointer_deque_push_first(&deque, &two);
	assert(pushed);
	pushed = pointer_deque_push_first(&deque, &one);

	assert(pushed);
	assert(items[0] == &three && items[1] == &one && items[2] == &two);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == &one);
	found = pointer_deque_get_last(&deque, &item);
	assert(found);
	assert(item == &three);
	found = pointer_deque_get_at(&deque, 0, &item);
	assert(found);
	assert(item == &one);
	found = pointer_deque_get_at(&deque, 1, &item);
	assert(found);
	assert(item == &two);
	found = pointer_deque_get_at(&deque, 2, &item);
	assert(found);
	assert(item == &three);
	found = pointer_deque_get_at(&deque, 3, &item);
	assert(!found);
	assert(item == &three);
}

/* Append 3 across the boundary, then pop [1, 2, 3] from both ends to leave [2]. */
static void test_push_last_and_pop_last_use_the_wrapped_slot(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { NULL, &one, &two };
	pointer_deque deque = { .items = items, .capacity = 3, .count = 2, .head = 1 };
	void* item;
	bool pushed;
	void* last;
	void* first;
	bool success;
	bool found;

	pushed = pointer_deque_push_last(&deque, &three);
	assert(pushed);
	assert(items[0] == &three);
	found = pointer_deque_get_last(&deque, &item);
	assert(found);
	assert(item == &three);

	success = pointer_deque_pop_last(&deque, &last);
	assert(success);
	success = pointer_deque_pop_first(&deque, &first);

	assert(success);
	assert(last == &three && first == &one);
	assert(pointer_deque_get_count(&deque) == 1);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == &two);
	found = pointer_deque_get_last(&deque, &item);
	assert(found);
	assert(item == &two);
}

/* Alternate ends to build [3] -> [2, 3] -> [2, 3, 4] -> [1, 2, 3, 4] in slots [3, 4, 1, 2]. */
static void test_alternating_pushes_preserve_wrapped_slots(void) {
	pointer_deque deque;
	void* items[4] = {0};
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* item;
	bool initialized;
	bool pushed;
	bool found;

	initialized = pointer_deque_init(&deque, items, 4);
	assert(initialized);

	pushed = pointer_deque_push_last(&deque, &three);

	assert(pushed);
	assert(deque.count == 1 && deque.head == 0);
	assert(items[0] == &three);

	pushed = pointer_deque_push_first(&deque, &two);

	assert(pushed);
	assert(deque.count == 2 && deque.head == 3);
	assert(items[3] == &two && items[0] == &three);

	pushed = pointer_deque_push_last(&deque, &four);

	assert(pushed);
	assert(deque.count == 3 && deque.head == 3);
	assert(items[3] == &two && items[0] == &three && items[1] == &four);

	pushed = pointer_deque_push_first(&deque, &one);

	assert(pushed);
	assert(deque.count == 4 && deque.head == 2);
	assert(items[2] == &one && items[3] == &two);
	assert(items[0] == &three && items[1] == &four);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == &one);
	found = pointer_deque_get_last(&deque, &item);
	assert(found);
	assert(item == &four);
}

/* Prepending twice wraps the front. Removing both ends of [1, 2, 3] leaves [2]. */
static void test_mixed_pops_leave_middle_entry_at_the_front(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event items[3] = { three };
	event_deque deque = { .items = items, .capacity = 3, .count = 1 };
	struct event first;
	struct event last;
	struct event item;
	bool pushed;
	bool success;
	bool found;

	pushed = event_deque_push_first(&deque, two);
	assert(pushed);
	pushed = event_deque_push_first(&deque, one);
	assert(pushed);
	found = event_deque_get_at(&deque, 1, &item);
	assert(found);
	assert(item.id == 2);

	success = event_deque_pop_first(&deque, &first);
	assert(success);
	success = event_deque_pop_last(&deque, &last);

	assert(success);
	assert(first.id == 1 && last.id == 3);
	assert(event_deque_get_count(&deque) == 1);
	found = event_deque_get_first(&deque, &item);
	assert(found);
	assert(item.id == 2);
	found = event_deque_get_last(&deque, &item);
	assert(found);
	assert(item.id == 2);
}

/* Pop 1 from [1, 2] at the final physical slot. The new front is 2 at slot zero. */
static void test_pop_first_wraps_the_head_to_zero(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &two, &one };
	pointer_deque deque = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	void* popped;
	void* item;
	bool success;
	bool found;

	success = pointer_deque_pop_first(&deque, &popped);

	assert(success);
	assert(popped == &one);
	assert(deque.head == 0);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == &two);
	found = pointer_deque_get_at(&deque, 1, &item);
	assert(!found);
	assert(item == &two);
}

/* Pop 1 from [1, 2] across the physical boundary, then append 3 to get [2, 3]. */
static void test_pop_first_wraps_and_frees_the_last_slot(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event items[2] = { two, one };
	event_deque deque = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	struct event popped;
	struct event item;
	bool pushed;
	bool success;
	bool found;

	success = event_deque_pop_first(&deque, &popped);
	assert(success);
	assert(popped.id == 1);
	pushed = event_deque_push_last(&deque, three);

	assert(pushed);
	found = event_deque_get_first(&deque, &item);
	assert(found);
	assert(item.id == 2);
	found = event_deque_get_last(&deque, &item);
	assert(found);
	assert(item.id == 3);
}

/* Clearing wrapped [2, 1] discards both entries without writing the array. */
static void test_clear_preserves_storage_and_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	pointer_deque deque = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	void* item = &one;
	bool found;

	pointer_deque_clear(&deque);

	assert(pointer_deque_is_empty(&deque));
	assert(pointer_deque_get_capacity(&deque) == 2);
	assert(items[0] == &one && items[1] == &two);
	found = pointer_deque_get_at(&deque, 0, &item);
	assert(!found);
	assert(item == &one);
}

/* Clear [1] to [] without modifying the slot, then reuse it for 2. */
static void test_clear_allows_reuse(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[1] = { one };
	event_deque deque = { .items = items, .capacity = 1, .count = 1 };
	struct event item;
	bool pushed;
	bool found;

	event_deque_clear(&deque);

	assert(event_deque_is_empty(&deque));
	assert(event_deque_get_capacity(&deque) == 1);
	assert(items[0].id == 1);
	pushed = event_deque_push_last(&deque, two);
	assert(pushed);
	found = event_deque_get_first(&deque, &item);
	assert(found);
	assert(item.id == 2);
}

/* Traversal yields [2, 1, 1] across the boundary and leaves all entries in place. */
static void test_iterator_visits_wrapped_duplicates_from_front_to_back(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one, &one, &two };
	pointer_deque deque = { .items = items, .capacity = 3, .count = 3, .head = 2 };
	pointer_deque_iter iter;
	void** entry;
	void* item;
	bool found;

	pointer_deque_get_iter(&deque, &iter);

	entry = pointer_deque_iter_next(&iter);
	assert(entry == &items[2]);
	entry = pointer_deque_iter_next(&iter);
	assert(entry == &items[0]);
	entry = pointer_deque_iter_next(&iter);
	assert(entry == &items[1]);
	entry = pointer_deque_iter_next(&iter);
	assert(entry == NULL);
	entry = pointer_deque_iter_next(&iter);
	assert(entry == NULL);
	assert(pointer_deque_get_count(&deque) == 3);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == &two);
}

/* Change [1, 2] to [NULL, 1] through the iterator as it wraps to slot zero. */
static void test_iterator_wraps_after_writing_null_to_front_slot(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &two, &one };
	pointer_deque deque = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	pointer_deque_iter iter;
	void** slot;
	void* item;
	bool found;

	pointer_deque_get_iter(&deque, &iter);
	slot = pointer_deque_iter_next(&iter);
	assert(slot == &items[1]);

	*slot = NULL;
	slot = pointer_deque_iter_next(&iter);
	assert(slot == &items[0]);
	*slot = &one;

	slot = pointer_deque_iter_next(&iter);
	assert(slot == NULL);
	assert(pointer_deque_get_count(&deque) == 2);
	found = pointer_deque_get_first(&deque, &item);
	assert(found);
	assert(item == NULL);
	found = pointer_deque_get_last(&deque, &item);
	assert(found);
	assert(item == &one);
}

/* Slots [2, 1, 1] with head 2 must yield [1, 2, 1], including both copies of 1. */
static void test_foreach_visits_wrapped_duplicates_from_front_to_back(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[3] = { two, { 0 }, one };
	event_deque deque = { .items = items, .capacity = 3, .count = 2, .head = 2 };
	struct event* event;
	struct event visited[3];
	size_t count = 0;
	bool pushed;

	pushed = event_deque_push_last(&deque, one);
	assert(pushed);

	LWC_FOREACH(event_deque, &deque, event) {
		assert(count < 3);
		visited[count++] = *event;
	}

	assert(count == 3);
	assert(visited[0].id == 1 && visited[1].id == 2 && visited[2].id == 1);
	assert(event_deque_get_count(&deque) == 3);
}

int main(void) {
	test_init_starts_empty_without_writing_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_empty_pops_ignore_unused_slots();
	test_empty_deque_has_no_endpoints();
	test_getters_reject_null_output();
	test_push_accepts_null_at_both_ends();
	test_pop_discards_both_ends_without_outputs();
	test_single_slot_rejects_overflow_and_allows_reuse();
	test_full_deque_rejects_both_pushes();
	test_push_first_wraps_and_indexes_from_the_front();
	test_push_last_and_pop_last_use_the_wrapped_slot();
	test_alternating_pushes_preserve_wrapped_slots();
	test_mixed_pops_leave_middle_entry_at_the_front();
	test_pop_first_wraps_the_head_to_zero();
	test_pop_first_wraps_and_frees_the_last_slot();
	test_clear_preserves_storage_and_capacity();
	test_clear_allows_reuse();
	test_iterator_visits_wrapped_duplicates_from_front_to_back();
	test_iterator_wraps_after_writing_null_to_front_slot();
	test_foreach_visits_wrapped_duplicates_from_front_to_back();

	return 0;
}
