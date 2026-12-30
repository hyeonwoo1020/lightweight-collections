/**
 * @file
 * @brief Checks typed queue operations with structure values.
 */
#include <lwc/queue.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct event {
	int id;
};

#define LWC_TEMPLATE LWC_QUEUE(event_queue, struct event)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a queue"
#endif

#if defined(LWC_TMPL_PUSH_BACK) || defined(LWC_TMPL_POP_FRONT)
#error "Circular array helpers leaked from the queue template"
#endif

#define LWC_TEMPLATE LWC_QUEUE(const_event_queue, const struct event*)
#include <lwc/template.h>

/* A second queue type stores a read-only event in a typed slot. Pop [1] to leave []. */
static void test_queue_preserves_const_event_pointers(void) {
	const_event_queue queue;
	const struct event* items[1];
	const struct event one = { .id = 1 };
	const struct event* popped;
	const struct event* item;
	bool initialized;
	bool pushed;
	bool success;
	bool found;

	initialized = const_event_queue_init(&queue, items, 1);
	assert(initialized);
	pushed = const_event_queue_push(&queue, &one);
	assert(pushed);
	found = const_event_queue_get_first(&queue, &item);
	assert(found);
	assert(item == &one);
	assert(items[0] == &one);

	success = const_event_queue_pop(&queue, &popped);

	assert(success);
	assert(popped == &one);
	assert(const_event_queue_is_empty(&queue));
}

/* The queue must reject a missing array. */
static void test_init_rejects_null_array(void) {
	event_queue queue;
	bool initialized;

	initialized = event_queue_init(&queue, NULL, 1);

	assert(!initialized);
}

/* The queue must reject zero capacity even when storage is available. */
static void test_init_rejects_zero_capacity(void) {
	event_queue queue;
	struct event items[1];
	bool initialized;

	initialized = event_queue_init(&queue, items, 0);

	assert(!initialized);
}

/* A failed pop on [] must preserve the caller's output. */
static void test_pop_preserves_output_when_empty(void) {
	event_queue queue;
	struct event items[1];
	struct event popped = { .id = 7 };
	struct event item = { .id = 99 };
	bool initialized;
	bool success;
	bool found;

	initialized = event_queue_init(&queue, items, 1);
	assert(initialized);

	success = event_queue_pop(&queue, &popped);

	assert(!success);
	assert(popped.id == 7);
	assert(event_queue_is_empty(&queue));
	found = event_queue_get_first(&queue, &item);
	assert(!found);
	assert(item.id == 99);
	found = event_queue_get_last(&queue, &item);
	assert(!found);
	assert(item.id == 99);
}

/* Popping the last physical slot of [2, 3] exposes 3 in slot zero. */
static void test_pop_wraps_to_first_slot(void) {
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event items[2] = { three, two };
	event_queue queue = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	struct event popped;
	struct event item;
	bool success;
	bool found;

	success = event_queue_pop(&queue, &popped);

	assert(success);
	assert(popped.id == 2);
	found = event_queue_get_first(&queue, &item);
	assert(found);
	assert(item.id == 3);
	assert(event_queue_get_count(&queue) == 1);
}

/* Queue [1, 2] rejects 3 when full. Pop 1 and push 3 to visit [2, 3]. */
static void test_queue_foreach_visits_wrapped_entries_oldest_first(void) {
	event_queue queue;
	struct event items[2];
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event* event;
	struct event popped;
	struct event visited[2];
	size_t count = 0;
	struct event item;
	bool initialized;
	bool pushed;
	bool success;
	bool found;

	initialized = event_queue_init(&queue, items, 2);
	assert(initialized);
	pushed = event_queue_push(&queue, one);
	assert(pushed);
	pushed = event_queue_push(&queue, two);
	assert(pushed);
	assert(event_queue_is_full(&queue));
	pushed = event_queue_push(&queue, three);
	assert(!pushed);
	success = event_queue_pop(&queue, &popped);
	assert(success);
	assert(popped.id == 1);
	pushed = event_queue_push(&queue, three);
	assert(pushed);

	LWC_FOREACH(event_queue, &queue, event) {
		assert(count < 2);
		visited[count++] = *event;
	}

	assert(count == 2);
	assert(visited[0].id == 2);
	assert(visited[1].id == 3);
	assert(event_queue_get_count(&queue) == 2);
	found = event_queue_get_first(&queue, &item);
	assert(found);
	assert(item.id == 2);
	found = event_queue_get_last(&queue, &item);
	assert(found);
	assert(item.id == 3);
}

/* Store the same value twice. Clear [1, 1] to [] without modifying the item. */
static void test_clear_drops_all_occurrences_without_changing_the_item(void) {
	event_queue queue;
	struct event items[2];
	struct event one = { .id = 1 };
	bool initialized;
	bool pushed;

	initialized = event_queue_init(&queue, items, 2);
	assert(initialized);
	pushed = event_queue_push(&queue, one);
	assert(pushed);
	pushed = event_queue_push(&queue, one);
	assert(pushed);
	assert(event_queue_get_count(&queue) == 2);

	event_queue_clear(&queue);

	assert(event_queue_is_empty(&queue));
	assert(event_queue_get_capacity(&queue) == 2);
	assert(one.id == 1);
}

/* Store independent copies [1, 2] and discard the first to leave [2]. */
static void test_push_copies_the_event_and_pop_can_discard_it(void) {
	struct event items[2];
	event_queue queue = { .items = items, .capacity = 2 };
	struct event source = { .id = 1 };
	struct event item;
	bool pushed;
	bool popped;
	bool found;

	pushed = event_queue_push(&queue, source);
	assert(pushed);
	source.id = 2;
	pushed = event_queue_push(&queue, source);
	assert(pushed);
	assert(items[0].id == 1 && items[1].id == 2);

	popped = event_queue_pop(&queue, NULL);

	assert(popped);
	assert(event_queue_get_count(&queue) == 1);
	found = event_queue_get_first(&queue, &item);
	assert(found);
	assert(item.id == 2);
}

/* A lookup without an output must fail and leave [1] intact. */
static void test_getters_reject_null_output(void) {
	struct event items[1] = { { 1 } };
	event_queue queue = { .items = items, .capacity = 1, .count = 1 };
	bool first;
	bool last;

	first = event_queue_get_first(&queue, NULL);
	last = event_queue_get_last(&queue, NULL);

	assert(!first);
	assert(!last);
	assert(event_queue_get_count(&queue) == 1);
	assert(items[0].id == 1);
}

int main(void) {
	test_getters_reject_null_output();
	test_queue_preserves_const_event_pointers();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_pop_preserves_output_when_empty();
	test_pop_wraps_to_first_slot();
	test_queue_foreach_visits_wrapped_entries_oldest_first();
	test_clear_drops_all_occurrences_without_changing_the_item();
	test_push_copies_the_event_and_pop_can_discard_it();
	return 0;
}
