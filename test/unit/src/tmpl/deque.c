/**
 * @file
 * @brief Checks typed deque operations with structure values.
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

/* The deque must reject a missing array. */
static void test_init_rejects_null_array(void) {
	event_deque deque;
	bool initialized;

	initialized = event_deque_init(&deque, NULL, 1);

	assert(!initialized);
}

/* The deque must reject zero capacity even when storage is available. */
static void test_init_rejects_zero_capacity(void) {
	event_deque deque;
	struct event items[1];
	bool initialized;

	initialized = event_deque_init(&deque, items, 0);

	assert(!initialized);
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

int main(void) {
	test_getters_reject_null_output();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_empty_deque_has_no_endpoints();
	test_pop_discards_both_ends_without_outputs();
	test_full_deque_rejects_both_pushes();
	test_mixed_pops_leave_middle_entry_at_the_front();
	test_pop_first_wraps_and_frees_the_last_slot();
	test_foreach_visits_wrapped_duplicates_from_front_to_back();
	test_clear_allows_reuse();
	return 0;
}
