/**
 * @file
 * @brief Checks typed deque operations with caller-owned item pointers.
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

/* The deque must reject a missing pointer array. */
static void test_init_rejects_null_array(void) {
	event_deque deque;
	bool initialized;

	initialized = event_deque_init(&deque, NULL, 1);

	assert(!initialized);
}

/* The deque must reject zero capacity even when storage is available. */
static void test_init_rejects_zero_capacity(void) {
	event_deque deque;
	void* items[1];
	bool initialized;

	initialized = event_deque_init(&deque, items, 0);

	assert(!initialized);
}

/* An empty deque returns NULL for all lookups and pops. */
static void test_empty_deque_has_no_endpoints(void) {
	event_deque deque;
	void* items[1];
	struct event* first;
	struct event* last;
	bool initialized;

	initialized = event_deque_init(&deque, items, 1);
	assert(initialized);

	first = event_deque_pop_first(&deque);
	last = event_deque_pop_last(&deque);

	assert(first == NULL && last == NULL);
	assert(event_deque_is_empty(&deque));
	assert(event_deque_get_first(&deque) == NULL);
	assert(event_deque_get_last(&deque) == NULL);
	assert(event_deque_get_at(&deque, 0) == NULL);
}

/* Neither end may store a NULL pointer, even with a free slot. */
static void test_push_rejects_null_at_both_ends(void) {
	void* items[1] = { NULL };
	event_deque deque = { .deque = { .items = items, .capacity = 1 } };
	bool first;
	bool last;

	first = event_deque_push_first(&deque, NULL);
	last = event_deque_push_last(&deque, NULL);

	assert(!first && !last);
	assert(event_deque_is_empty(&deque));
	assert(items[0] == NULL);
}

/* Pushing at either end of a full [1] must preserve the only entry. */
static void test_full_deque_rejects_both_pushes(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	void* items[1] = { &one };
	event_deque deque = { .deque = { .items = items, .capacity = 1, .count = 1 } };
	bool first;
	bool last;

	first = event_deque_push_first(&deque, &two);
	last = event_deque_push_last(&deque, &two);

	assert(!first && !last);
	assert(event_deque_is_full(&deque));
	assert(event_deque_get_first(&deque) == &one);
	assert(event_deque_get_last(&deque) == &one);
}

/* Prepending twice wraps the front. Removing both ends of [1, 2, 3] leaves [2]. */
static void test_mixed_pops_leave_middle_entry_at_the_front(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	void* items[3] = { &three };
	event_deque deque = { .deque = { .items = items, .capacity = 3, .count = 1 } };
	struct event* first;
	struct event* last;
	bool pushed;

	pushed = event_deque_push_first(&deque, &two);
	assert(pushed);
	pushed = event_deque_push_first(&deque, &one);
	assert(pushed);
	assert(event_deque_get_at(&deque, 1) == &two);

	first = event_deque_pop_first(&deque);
	last = event_deque_pop_last(&deque);

	assert(first == &one && last == &three);
	assert(event_deque_get_count(&deque) == 1);
	assert(event_deque_get_first(&deque) == &two);
	assert(event_deque_get_last(&deque) == &two);
}

/* Pop 1 from [1, 2] across the physical boundary, then append 3 to get [2, 3]. */
static void test_pop_first_wraps_and_frees_the_last_slot(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	void* items[2] = { &two, &one };
	event_deque deque = { .deque = { .items = items, .capacity = 2, .count = 2, .head = 1 } };
	struct event* popped;
	bool pushed;

	popped = event_deque_pop_first(&deque);
	assert(popped == &one);
	pushed = event_deque_push_last(&deque, &three);

	assert(pushed);
	assert(event_deque_get_first(&deque) == &two);
	assert(event_deque_get_last(&deque) == &three);
}

/* Slots [2, 1, 1] with head 2 must yield [1, 2, 1], including both copies of 1. */
static void test_foreach_visits_wrapped_duplicates_from_front_to_back(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	void* items[3] = { &two, NULL, &one };
	event_deque deque = { .deque = { .items = items, .capacity = 3, .count = 2, .head = 2 } };
	struct event* event;
	struct event* visited[3];
	size_t count = 0;
	bool pushed;

	pushed = event_deque_push_last(&deque, &one);
	assert(pushed);

	LWC_FOREACH(event_deque, &deque, event) {
		assert(count < 3);
		visited[count++] = event;
	}

	assert(count == 3);
	assert(visited[0] == &one && visited[1] == &two && visited[2] == &one);
	assert(event_deque_get_count(&deque) == 3);
}

/* Clear [1] to [] without modifying the slot, then reuse it for 2. */
static void test_clear_allows_reuse(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	void* items[1] = { &one };
	event_deque deque = { .deque = { .items = items, .capacity = 1, .count = 1 } };
	bool pushed;

	event_deque_clear(&deque);

	assert(event_deque_is_empty(&deque));
	assert(event_deque_get_capacity(&deque) == 1);
	assert(items[0] == &one);
	pushed = event_deque_push_last(&deque, &two);
	assert(pushed);
	assert(event_deque_get_first(&deque) == &two);
}

int main(void) {
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_empty_deque_has_no_endpoints();
	test_push_rejects_null_at_both_ends();
	test_full_deque_rejects_both_pushes();
	test_mixed_pops_leave_middle_entry_at_the_front();
	test_pop_first_wraps_and_frees_the_last_slot();
	test_foreach_visits_wrapped_duplicates_from_front_to_back();
	test_clear_allows_reuse();
	return 0;
}
