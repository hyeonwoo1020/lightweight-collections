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
	bool initialized;

	initialized = event_buffer_init(&buffer, NULL, 2);

	assert(!initialized);
	assert(event_buffer_get_capacity(&buffer) == 1);
	assert(event_buffer_get_first(&buffer)->id == 1);
}

/* Zero capacity must preserve the current buffer [2, 1]. */
static void test_init_rejects_zero_capacity(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[2] = { one, two };
	event_buffer buffer = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	bool initialized;

	initialized = event_buffer_init(&buffer, items, 0);

	assert(!initialized);
	assert(event_buffer_get_capacity(&buffer) == 2);
	assert(event_buffer_get_first(&buffer)->id == 2);
	assert(event_buffer_get_last(&buffer)->id == 1);
}

/* Replace [1] with [2], then empty the buffer without requesting either output. */
static void test_overwrite_and_pop_discard_values_without_outputs(void) {
	struct event items[1] = { { 1 } };
	struct event two = { .id = 2 };
	event_buffer buffer = { .items = items, .capacity = 1, .count = 1 };
	bool overwritten;
	bool popped;

	overwritten = event_buffer_push(&buffer, two, NULL);

	assert(overwritten);
	assert(event_buffer_get_first(&buffer) == &items[0]);
	assert(items[0].id == 2);

	popped = event_buffer_pop(&buffer, NULL);

	assert(popped);
	assert(event_buffer_is_empty(&buffer));
}

/* A one-slot buffer replaces [1] with [2] and returns the original value. */
static void test_push_replaces_single_entry(void) {
	event_buffer buffer;
	struct event items[1];
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event evicted = { .id = 7 };
	bool initialized;
	bool overwritten;

	initialized = event_buffer_init(&buffer, items, 1);
	assert(initialized);
	overwritten = event_buffer_push(&buffer, one, &evicted);
	assert(!overwritten);
	assert(evicted.id == 7);

	overwritten = event_buffer_push(&buffer, two, &evicted);

	assert(overwritten);
	assert(evicted.id == 1);
	assert(event_buffer_get_count(&buffer) == 1);
	assert(event_buffer_get_first(&buffer)->id == 2);
	assert(event_buffer_get_last(&buffer)->id == 2);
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
	bool initialized;
	bool overwritten;

	initialized = event_buffer_init(&buffer, items, 2);
	assert(initialized);
	overwritten = event_buffer_push(&buffer, one, &evicted);
	assert(!overwritten);
	assert(evicted.id == 7);
	overwritten = event_buffer_push(&buffer, two, &evicted);
	assert(!overwritten);
	assert(evicted.id == 7);

	overwritten = event_buffer_push(&buffer, three, &evicted);

	assert(overwritten);
	assert(evicted.id == 1);
	assert(event_buffer_get_at(&buffer, 0)->id == 2);
	assert(event_buffer_get_at(&buffer, 1)->id == 3);
	assert(event_buffer_get_at(&buffer, 2) == NULL);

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
static void test_push_after_pop_wraps_without_eviction(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event items[2] = { one, two };
	event_buffer buffer = { .items = items, .capacity = 2, .count = 2 };
	struct event popped;
	struct event evicted = { .id = 7 };
	bool success;
	bool overwritten;

	success = event_buffer_pop(&buffer, &popped);
	assert(success);
	assert(popped.id == 1);

	overwritten = event_buffer_push(&buffer, three, &evicted);

	assert(!overwritten);
	assert(evicted.id == 7);
	assert(event_buffer_get_last(&buffer)->id == 3);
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
	bool success;

	event_buffer_clear(&buffer);
	success = event_buffer_pop(&buffer, &popped);

	assert(!success);
	assert(popped.id == 7);
	assert(event_buffer_get_first(&buffer) == NULL);
	assert(event_buffer_get_last(&buffer) == NULL);
	assert(event_buffer_get_capacity(&buffer) == 2);
	assert(event_buffer_is_empty(&buffer));
	assert(items[0].id == 1 && items[1].id == 1);
	assert(one.id == 1);
}

int main(void) {
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_overwrite_and_pop_discard_values_without_outputs();
	test_push_replaces_single_entry();
	test_foreach_visits_retained_events_oldest_first();
	test_push_after_pop_wraps_without_eviction();
	test_clear_discards_duplicates_without_modifying_the_item();
	return 0;
}
