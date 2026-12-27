/**
 * @file
 * @brief Checks FIFO order and circular slot reuse with fixed inputs.
 */
#include <lwc/queue.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initializing [] preserves the supplied slots and makes all three available. */
static void test_init_starts_empty_without_writing_slots(void) {
	struct lwc_queue queue;
	int old = 7;
	void* items[3] = { &old, &old, &old };
	bool initialized;

	initialized = lwc_queue_init(&queue, items, 3);

	assert(initialized);
	assert(lwc_queue_get_capacity(&queue) == 3);
	assert(lwc_queue_get_count(&queue) == 0);
	assert(lwc_queue_is_empty(&queue));
	assert(!lwc_queue_is_full(&queue));
	assert(lwc_queue_get_first(&queue) == NULL);
	assert(lwc_queue_get_last(&queue) == NULL);
	assert(items[0] == &old && items[1] == &old && items[2] == &old);
}

/* A missing array must leave the existing queue [1] intact. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	struct lwc_queue queue = { .items = items, .capacity = 1, .count = 1 };
	bool initialized;

	initialized = lwc_queue_init(&queue, NULL, 3);

	assert(!initialized);
	assert(lwc_queue_get_capacity(&queue) == 1);
	assert(lwc_queue_get_first(&queue) == &one);
}

/* Zero capacity must preserve the current head in the second slot. */
static void test_init_rejects_zero_capacity(void) {
	int two = 2;
	void* items[2] = { NULL, &two };
	struct lwc_queue queue = { .items = items, .capacity = 2, .count = 1, .head = 1 };
	bool initialized;

	initialized = lwc_queue_init(&queue, items, 0);

	assert(!initialized);
	assert(lwc_queue_get_capacity(&queue) == 2);
	assert(lwc_queue_get_first(&queue) == &two);
}

/* A NULL entry would end iteration early. Reject it and preserve [1]. */
static void test_push_rejects_null_item(void) {
	int one = 1;
	void* items[2] = { &one, NULL };
	struct lwc_queue queue = { .items = items, .capacity = 2, .count = 1 };
	bool pushed;

	pushed = lwc_queue_push(&queue, NULL);

	assert(!pushed);
	assert(lwc_queue_get_count(&queue) == 1);
	assert(lwc_queue_get_last(&queue) == &one);
}

/* A one-slot queue holds [1], rejects 2 and can hold [2] after a pop. */
static void test_full_queue_preserves_only_entry_until_popped(void) {
	struct lwc_queue queue;
	void* items[1];
	int one = 1;
	int two = 2;
	bool initialized;
	bool pushed;
	void* popped;

	initialized = lwc_queue_init(&queue, items, 1);
	assert(initialized);
	pushed = lwc_queue_push(&queue, &one);
	assert(pushed);
	assert(lwc_queue_is_full(&queue));

	pushed = lwc_queue_push(&queue, &two);

	assert(!pushed);
	assert(lwc_queue_get_count(&queue) == 1);
	assert(lwc_queue_get_first(&queue) == &one);
	assert(lwc_queue_get_last(&queue) == &one);

	popped = lwc_queue_pop(&queue);
	assert(popped == &one);
	assert(lwc_queue_is_empty(&queue));
	pushed = lwc_queue_push(&queue, &two);
	assert(pushed);
	assert(lwc_queue_get_first(&queue) == &two);
}

/* The physical array becomes [4, 2, 3] while the FIFO order is [2, 3, 4]. */
static void test_push_reuses_front_slot_and_pop_wraps_in_fifo_order(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* items[3] = { &one, &two, &three };
	struct lwc_queue queue = { .items = items, .capacity = 3, .count = 3 };
	void* popped;
	bool pushed;

	popped = lwc_queue_pop(&queue);
	assert(popped == &one);
	pushed = lwc_queue_push(&queue, &four);

	assert(pushed);
	assert(items[0] == &four && items[1] == &two && items[2] == &three);
	assert(lwc_queue_is_full(&queue));
	assert(lwc_queue_get_first(&queue) == &two);
	assert(lwc_queue_get_last(&queue) == &four);

	popped = lwc_queue_pop(&queue);
	assert(popped == &two);
	popped = lwc_queue_pop(&queue);
	assert(popped == &three);
	popped = lwc_queue_pop(&queue);
	assert(popped == &four);
	assert(lwc_queue_is_empty(&queue));
}

/* Clearing [2, 1] leaves old slots untouched. Popping [] ignores them. */
static void test_clear_discards_wrapped_entries_and_preserves_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	struct lwc_queue queue = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	void* popped;
	bool pushed;

	lwc_queue_clear(&queue);
	popped = lwc_queue_pop(&queue);

	assert(popped == NULL);
	assert(lwc_queue_is_empty(&queue));
	assert(lwc_queue_get_capacity(&queue) == 2);
	assert(items[0] == &one && items[1] == &two);

	pushed = lwc_queue_push(&queue, &one);
	assert(pushed);
	assert(lwc_queue_get_first(&queue) == &one);
}

/* Traversal yields [2, 1, 1] across the boundary and leaves all entries in place. */
static void test_iterator_visits_wrapped_duplicates_in_pop_order(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one, &one, &two };
	struct lwc_queue queue = { .items = items, .capacity = 3, .count = 3, .head = 2 };
	struct lwc_queue_iter iter;
	void* entry;

	lwc_queue_get_iter(&queue, &iter);

	entry = lwc_queue_iter_next(&iter);
	assert(entry == &two);
	entry = lwc_queue_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_queue_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_queue_iter_next(&iter);
	assert(entry == NULL);
	entry = lwc_queue_iter_next(&iter);
	assert(entry == NULL);
	assert(lwc_queue_get_count(&queue) == 3);
	assert(lwc_queue_get_first(&queue) == &two);
}

int main(void) {
	test_init_starts_empty_without_writing_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_push_rejects_null_item();
	test_full_queue_preserves_only_entry_until_popped();
	test_push_reuses_front_slot_and_pop_wraps_in_fifo_order();
	test_clear_discards_wrapped_entries_and_preserves_capacity();
	test_iterator_visits_wrapped_duplicates_in_pop_order();
	return 0;
}
