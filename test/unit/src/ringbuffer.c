/**
 * @file
 * @brief Checks ring buffer overwrites and traversal with fixed inputs.
 */
#include <lwc/ringbuffer.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initializing [] preserves the supplied slots and makes all three available. */
static void test_init_starts_empty_without_writing_slots(void) {
	struct lwc_ringbuffer buffer;
	int old = 7;
	void* items[3] = { &old, &old, &old };
	bool initialized;

	initialized = lwc_ringbuffer_init(&buffer, items, 3);

	assert(initialized);
	assert(lwc_ringbuffer_get_capacity(&buffer) == 3);
	assert(lwc_ringbuffer_get_count(&buffer) == 0);
	assert(lwc_ringbuffer_is_empty(&buffer));
	assert(!lwc_ringbuffer_is_full(&buffer));
	assert(lwc_ringbuffer_get_first(&buffer) == NULL);
	assert(lwc_ringbuffer_get_last(&buffer) == NULL);
	assert(lwc_ringbuffer_get_at(&buffer, 0) == NULL);
	assert(items[0] == &old && items[1] == &old && items[2] == &old);
}

/* A missing array must leave the existing buffer [1] intact. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 1, .count = 1 };
	bool initialized;

	initialized = lwc_ringbuffer_init(&buffer, NULL, 3);

	assert(!initialized);
	assert(lwc_ringbuffer_get_capacity(&buffer) == 1);
	assert(lwc_ringbuffer_get_first(&buffer) == &one);
}

/* Zero capacity must preserve the current head in the second slot. */
static void test_init_rejects_zero_capacity(void) {
	int two = 2;
	void* items[2] = { NULL, &two };
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 2, .count = 1, .head = 1 };
	bool initialized;

	initialized = lwc_ringbuffer_init(&buffer, items, 0);

	assert(!initialized);
	assert(lwc_ringbuffer_get_capacity(&buffer) == 2);
	assert(lwc_ringbuffer_get_first(&buffer) == &two);
}

/* Pushing NULL into [1, 2] must leave both entries in place. */
static void test_null_push_does_not_evict_from_full_buffer(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 2, .count = 2 };
	void* evicted;

	evicted = lwc_ringbuffer_push(&buffer, NULL);

	assert(evicted == NULL);
	assert(lwc_ringbuffer_get_count(&buffer) == 2);
	assert(lwc_ringbuffer_get_first(&buffer) == &one);
	assert(lwc_ringbuffer_get_last(&buffer) == &two);
}

/* Both pushes fit without eviction, even the one that fills [1, 2]. */
static void test_push_returns_null_until_all_slots_are_used(void) {
	struct lwc_ringbuffer buffer;
	void* items[2];
	int one = 1;
	int two = 2;
	bool initialized;
	void* evicted;

	initialized = lwc_ringbuffer_init(&buffer, items, 2);
	assert(initialized);

	evicted = lwc_ringbuffer_push(&buffer, &one);

	assert(evicted == NULL);
	assert(!lwc_ringbuffer_is_empty(&buffer));
	assert(!lwc_ringbuffer_is_full(&buffer));
	assert(lwc_ringbuffer_get_at(&buffer, 1) == NULL);

	evicted = lwc_ringbuffer_push(&buffer, &two);

	assert(evicted == NULL);
	assert(lwc_ringbuffer_is_full(&buffer));
	assert(lwc_ringbuffer_get_count(&buffer) == 2);
	assert(lwc_ringbuffer_get_first(&buffer) == &one);
	assert(lwc_ringbuffer_get_last(&buffer) == &two);
}

/* Replacing [1] with [2] returns 1 and leaves the only slot occupied. */
static void test_push_overwrites_the_only_slot(void) {
	int one = 1;
	int two = 2;
	void* items[1] = { &one };
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 1, .count = 1 };
	void* evicted;

	evicted = lwc_ringbuffer_push(&buffer, &two);

	assert(evicted == &one);
	assert(lwc_ringbuffer_get_count(&buffer) == 1);
	assert(lwc_ringbuffer_is_full(&buffer));
	assert(lwc_ringbuffer_get_first(&buffer) == &two);
	assert(lwc_ringbuffer_get_last(&buffer) == &two);
}

/* [1, 2, 3] becomes [2, 3, 4] and then [3, 4, 5] without shifting entries. */
static void test_repeated_pushes_evict_in_order_and_keep_logical_indices(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	int five = 5;
	void* items[3] = { &one, &two, &three };
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 3, .count = 3 };
	void* evicted;

	evicted = lwc_ringbuffer_push(&buffer, &four);
	assert(evicted == &one);

	evicted = lwc_ringbuffer_push(&buffer, &five);

	assert(evicted == &two);
	assert(items[0] == &four && items[1] == &five && items[2] == &three);
	assert(lwc_ringbuffer_get_count(&buffer) == 3);
	assert(lwc_ringbuffer_is_full(&buffer));
	assert(lwc_ringbuffer_get_first(&buffer) == &three);
	assert(lwc_ringbuffer_get_at(&buffer, 0) == &three);
	assert(lwc_ringbuffer_get_at(&buffer, 1) == &four);
	assert(lwc_ringbuffer_get_at(&buffer, 2) == &five);
	assert(lwc_ringbuffer_get_at(&buffer, 3) == NULL);
	assert(lwc_ringbuffer_get_last(&buffer) == &five);
}

/* Pop 1 from [1, 2], reuse its slot for 3, then drain [2, 3] across the boundary. */
static void test_push_after_pop_reuses_free_slot_without_evicting(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[2] = { &one, &two };
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 2, .count = 2 };
	void* popped;
	void* evicted;

	popped = lwc_ringbuffer_pop(&buffer);
	assert(popped == &one);
	assert(items[0] == NULL);
	assert(!lwc_ringbuffer_is_full(&buffer));

	evicted = lwc_ringbuffer_push(&buffer, &three);

	assert(evicted == NULL);
	assert(lwc_ringbuffer_get_first(&buffer) == &two);
	assert(lwc_ringbuffer_get_last(&buffer) == &three);

	popped = lwc_ringbuffer_pop(&buffer);
	assert(popped == &two);
	popped = lwc_ringbuffer_pop(&buffer);
	assert(popped == &three);
	assert(lwc_ringbuffer_is_empty(&buffer));
}

/* Popping [] must leave the count at zero. */
static void test_pop_returns_null_when_empty(void) {
	void* items[1];
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 1 };
	void* popped;

	popped = lwc_ringbuffer_pop(&buffer);

	assert(popped == NULL);
	assert(lwc_ringbuffer_get_count(&buffer) == 0);
}

/* Clearing [2, 1] preserves the slots. Pushing 3 then starts a new history [3]. */
static void test_clear_discards_wrapped_entries_and_preserves_capacity(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[2] = { &one, &two };
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	void* evicted;

	lwc_ringbuffer_clear(&buffer);

	assert(lwc_ringbuffer_is_empty(&buffer));
	assert(lwc_ringbuffer_get_capacity(&buffer) == 2);
	assert(lwc_ringbuffer_get_first(&buffer) == NULL);
	assert(lwc_ringbuffer_get_last(&buffer) == NULL);
	assert(items[0] == &one && items[1] == &two);

	evicted = lwc_ringbuffer_push(&buffer, &three);
	assert(evicted == NULL);
	assert(lwc_ringbuffer_get_first(&buffer) == &three);
}

/* Traversal yields [2, 1, 1] across the boundary and leaves all entries in place. */
static void test_iterator_visits_wrapped_duplicates_in_pop_order(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one, &one, &two };
	struct lwc_ringbuffer buffer = { .items = items, .capacity = 3, .count = 3, .head = 2 };
	struct lwc_ringbuffer_iter iter;
	void* entry;

	lwc_ringbuffer_get_iter(&buffer, &iter);

	entry = lwc_ringbuffer_iter_next(&iter);
	assert(entry == &two);
	entry = lwc_ringbuffer_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_ringbuffer_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_ringbuffer_iter_next(&iter);
	assert(entry == NULL);
	entry = lwc_ringbuffer_iter_next(&iter);
	assert(entry == NULL);
	assert(lwc_ringbuffer_get_count(&buffer) == 3);
	assert(lwc_ringbuffer_get_first(&buffer) == &two);
}

int main(void) {
	test_init_starts_empty_without_writing_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_null_push_does_not_evict_from_full_buffer();
	test_push_returns_null_until_all_slots_are_used();
	test_push_overwrites_the_only_slot();
	test_repeated_pushes_evict_in_order_and_keep_logical_indices();
	test_push_after_pop_reuses_free_slot_without_evicting();
	test_pop_returns_null_when_empty();
	test_clear_discards_wrapped_entries_and_preserves_capacity();
	test_iterator_visits_wrapped_duplicates_in_pop_order();
	return 0;
}
