/**
 * @file
 * @brief Checks typed ring buffer operations with event values.
 */
#include <lwc/ringbuffer.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct event {
	int id;
};

#define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a ring buffer"
#endif

/* A missing array must leave the existing event in [1]. */
static void test_init_rejects_null_array(void) {
	struct event one = { .id = 1 };
	struct event items[1] = { one };
	event_buffer buffer = { .items = items, .capacity = 1, .count = 1 };
	struct event item;
	bool initialized;
	bool found;

	initialized = event_buffer_init(&buffer, NULL, 2);

	assert(!initialized);
	assert(event_buffer_get_capacity(&buffer) == 1);
	found = event_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item.id == 1);
}

/* Zero capacity must preserve the current buffer [2, 1]. */
static void test_init_rejects_zero_capacity(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[2] = { one, two };
	event_buffer buffer = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	struct event item;
	bool initialized;
	bool found;

	initialized = event_buffer_init(&buffer, items, 0);

	assert(!initialized);
	assert(event_buffer_get_capacity(&buffer) == 2);
	found = event_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item.id == 2);
	found = event_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item.id == 1);
}

/* Inserting 1 into [] fills the only slot with a copy of the event. */
static void test_push_copies_event_into_empty_buffer(void) {
	struct event items[1];
	struct event source = { .id = 1 };
	event_buffer buffer = { .items = items, .capacity = 1 };
	struct event item;
	bool pushed;
	bool found;

	pushed = event_buffer_push(&buffer, source);
	source.id = 2;

	assert(pushed);
	assert(event_buffer_is_full(&buffer));
	found = event_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item.id == 1);
	assert(items[0].id == 1);
}

/* A full one-slot buffer rejects 2 and retains [1]. */
static void test_push_rejects_event_when_full(void) {
	struct event items[1] = { { 1 } };
	struct event two = { .id = 2 };
	event_buffer buffer = { .items = items, .capacity = 1, .count = 1 };
	bool pushed;

	pushed = event_buffer_push(&buffer, two);

	assert(!pushed);
	assert(event_buffer_get_count(&buffer) == 1);
	assert(items[0].id == 1);
}

/* Replace [1] with [2], then empty the buffer without requesting either output. */
static void test_overwrite_and_pop_discard_values_without_outputs(void) {
	struct event items[1] = { { 1 } };
	struct event two = { .id = 2 };
	event_buffer buffer = { .items = items, .capacity = 1, .count = 1 };
	struct event item;
	bool had_room;
	bool popped;
	bool found;

	had_room = event_buffer_push_force(&buffer, two, NULL);

	assert(!had_room);
	found = event_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item.id == 2);
	assert(items[0].id == 2);

	popped = event_buffer_pop(&buffer, NULL);

	assert(popped);
	assert(event_buffer_is_empty(&buffer));
}

/* A one-slot buffer replaces [1] with [2] and returns the original value. */
static void test_push_force_replaces_single_entry(void) {
	event_buffer buffer;
	struct event items[1];
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event evicted = { .id = 7 };
	struct event item;
	bool initialized;
	bool had_room;
	bool found;

	initialized = event_buffer_init(&buffer, items, 1);
	assert(initialized);
	had_room = event_buffer_push_force(&buffer, one, &evicted);
	assert(had_room);
	assert(evicted.id == 7);

	had_room = event_buffer_push_force(&buffer, two, &evicted);

	assert(!had_room);
	assert(evicted.id == 1);
	assert(event_buffer_get_count(&buffer) == 1);
	found = event_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item.id == 2);
	found = event_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item.id == 2);
}

/* Overwriting [1, 2] with 3 makes indexing and traversal visit [2, 3]. */
static void test_foreach_visits_retained_events_oldest_first(void) {
	event_buffer buffer;
	struct event items[2];
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event evicted = { .id = 7 };
	struct event* event;
	struct event visited[2];
	size_t count = 0;
	struct event item;
	bool initialized;
	bool had_room;
	bool found;

	initialized = event_buffer_init(&buffer, items, 2);
	assert(initialized);
	had_room = event_buffer_push_force(&buffer, one, &evicted);
	assert(had_room);
	assert(evicted.id == 7);
	had_room = event_buffer_push_force(&buffer, two, &evicted);
	assert(had_room);
	assert(evicted.id == 7);

	had_room = event_buffer_push_force(&buffer, three, &evicted);

	assert(!had_room);
	assert(evicted.id == 1);
	found = event_buffer_get_at(&buffer, 0, &item);
	assert(found);
	assert(item.id == 2);
	found = event_buffer_get_at(&buffer, 1, &item);
	assert(found);
	assert(item.id == 3);
	found = event_buffer_get_at(&buffer, 2, &item);
	assert(!found);
	assert(item.id == 3);

	LWC_FOREACH(event_buffer, &buffer, event) {
		assert(count < 2);
		visited[count++] = *event;
	}

	assert(count == 2);
	assert(visited[0].id == 2);
	assert(visited[1].id == 3);
	assert(event_buffer_get_count(&buffer) == 2);
}

/* Pop 1 from [1, 2] and append 3 in the freed slot to get [2, 3]. */
static void test_push_force_after_pop_wraps_without_eviction(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event items[2] = { one, two };
	event_buffer buffer = { .items = items, .capacity = 2, .count = 2 };
	struct event popped;
	struct event evicted = { .id = 7 };
	struct event item;
	bool success;
	bool had_room;
	bool found;

	success = event_buffer_pop(&buffer, &popped);
	assert(success);
	assert(popped.id == 1);

	had_room = event_buffer_push_force(&buffer, three, &evicted);

	assert(had_room);
	assert(evicted.id == 7);
	found = event_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item.id == 3);
	success = event_buffer_pop(&buffer, &popped);
	assert(success);
	assert(popped.id == 2);
	success = event_buffer_pop(&buffer, &popped);
	assert(success);
	assert(popped.id == 3);
	assert(event_buffer_is_empty(&buffer));
}

/* Clearing [1, 1] leaves [] and no stale entry can be read or popped. */
static void test_clear_discards_duplicates_without_modifying_the_item(void) {
	struct event one = { .id = 1 };
	struct event items[2] = { one, one };
	event_buffer buffer = { .items = items, .capacity = 2, .count = 2 };
	struct event popped = { .id = 7 };
	struct event item = { .id = 99 };
	bool success;
	bool found;

	event_buffer_clear(&buffer);
	success = event_buffer_pop(&buffer, &popped);

	assert(!success);
	assert(popped.id == 7);
	found = event_buffer_get_first(&buffer, &item);
	assert(!found);
	assert(item.id == 99);
	found = event_buffer_get_last(&buffer, &item);
	assert(!found);
	assert(item.id == 99);
	assert(event_buffer_get_capacity(&buffer) == 2);
	assert(event_buffer_is_empty(&buffer));
	assert(items[0].id == 1 && items[1].id == 1);
	assert(one.id == 1);
}

/* A lookup without an output must fail and leave [1] intact. */
static void test_getters_reject_null_output(void) {
	struct event items[1] = { { 1 } };
	event_buffer buffer = { .items = items, .capacity = 1, .count = 1 };
	bool first;
	bool last;
	bool indexed;

	first = event_buffer_get_first(&buffer, NULL);
	last = event_buffer_get_last(&buffer, NULL);
	indexed = event_buffer_get_at(&buffer, 0, NULL);

	assert(!first);
	assert(!last);
	assert(!indexed);
	assert(event_buffer_get_count(&buffer) == 1);
	assert(items[0].id == 1);
}

int main(void) {
	test_getters_reject_null_output();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_push_copies_event_into_empty_buffer();
	test_push_rejects_event_when_full();
	test_overwrite_and_pop_discard_values_without_outputs();
	test_push_force_replaces_single_entry();
	test_foreach_visits_retained_events_oldest_first();
	test_push_force_after_pop_wraps_without_eviction();
	test_clear_discards_duplicates_without_modifying_the_item();
	return 0;
}
