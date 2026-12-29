/**
 * @file
 * @brief Checks ring buffer overwrites and traversal with fixed inputs.
 */
#include <lwc/ringbuffer.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(pointer_buffer, void*)
#include <lwc/template.h>

/* Initializing [] preserves the supplied slots and makes all three available. */
static void test_init_starts_empty_without_writing_slots(void) {
	pointer_buffer buffer;
	int old = 7;
	void* items[3] = { &old, &old, &old };
	void* item = &old;
	bool initialized;
	bool found;

	initialized = pointer_buffer_init(&buffer, items, 3);

	assert(initialized);
	assert(pointer_buffer_get_capacity(&buffer) == 3);
	assert(pointer_buffer_get_count(&buffer) == 0);
	assert(pointer_buffer_is_empty(&buffer));
	assert(!pointer_buffer_is_full(&buffer));
	found = pointer_buffer_get_first(&buffer, &item);
	assert(!found);
	assert(item == &old);
	found = pointer_buffer_get_last(&buffer, &item);
	assert(!found);
	assert(item == &old);
	found = pointer_buffer_get_at(&buffer, 0, &item);
	assert(!found);
	assert(item == &old);
	assert(items[0] == &old && items[1] == &old && items[2] == &old);
}

/* A missing array must leave the existing buffer [1] intact. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	pointer_buffer buffer = { .items = items, .capacity = 1, .count = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_buffer_init(&buffer, NULL, 3);

	assert(!initialized);
	assert(pointer_buffer_get_capacity(&buffer) == 1);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &one);
}

/* Zero capacity must preserve the current head in the second slot. */
static void test_init_rejects_zero_capacity(void) {
	int two = 2;
	void* items[2] = { NULL, &two };
	pointer_buffer buffer = { .items = items, .capacity = 2, .count = 1, .head = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_buffer_init(&buffer, items, 0);

	assert(!initialized);
	assert(pointer_buffer_get_capacity(&buffer) == 2);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &two);
}

/* Append NULL to [1] across the array boundary to fill [1, NULL]. */
static void test_push_stores_null_in_wrapped_slot(void) {
	int one = 1;
	void* items[2] = { &one, &one };
	pointer_buffer buffer = { .items = items, .capacity = 2, .count = 1, .head = 1 };
	void* item;
	bool overwritten;
	bool found;

	overwritten = pointer_buffer_push(&buffer, NULL, NULL);

	assert(!overwritten);
	assert(pointer_buffer_is_full(&buffer));
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &one);
	found = pointer_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item == NULL);
	assert(items[1] == &one && items[0] == NULL);
}

/* Pushing 3 into wrapped [1, 2] discards 1 and wraps the head to slot zero for [2, 3]. */
static void test_push_overwrites_wrapped_head_without_output(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[2] = { &two, &one };
	pointer_buffer buffer = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	bool overwritten;

	overwritten = pointer_buffer_push(&buffer, &three, NULL);

	assert(overwritten);
	assert(buffer.head == 0 && buffer.count == 2);
	assert(items[0] == &two && items[1] == &three);
}

/* Pushing NULL into [1] then pushing 1 evicts first 1 and then NULL. */
static void test_push_stores_and_evicts_null_pointer(void) {
	int one = 1;
	void* items[1] = { &one };
	pointer_buffer buffer = { .items = items, .capacity = 1, .count = 1 };
	void* evicted;
	void* item = &one;
	bool overwritten;
	bool found;

	overwritten = pointer_buffer_push(&buffer, NULL, &evicted);

	assert(overwritten);
	assert(evicted == &one);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == NULL);
	assert(items[0] == NULL);

	overwritten = pointer_buffer_push(&buffer, &one, &evicted);

	assert(overwritten);
	assert(evicted == NULL);
	assert(items[0] == &one);
}

/* Both pushes fit without eviction, even the one that fills [1, 2]. */
static void test_push_preserves_output_until_full(void) {
	pointer_buffer buffer;
	void* items[2] = {0};
	int one = 1;
	int two = 2;
	void* item = &one;
	bool initialized;
	void* evicted = &one;
	bool overwritten;
	bool found;

	initialized = pointer_buffer_init(&buffer, items, 2);
	assert(initialized);

	overwritten = pointer_buffer_push(&buffer, &one, &evicted);

	assert(!overwritten);
	assert(evicted == &one);
	assert(buffer.head == 0 && buffer.count == 1);
	assert(items[0] == &one);
	assert(!pointer_buffer_is_empty(&buffer));
	assert(!pointer_buffer_is_full(&buffer));
	found = pointer_buffer_get_at(&buffer, 1, &item);
	assert(!found);
	assert(item == &one);

	overwritten = pointer_buffer_push(&buffer, &two, &evicted);

	assert(!overwritten);
	assert(evicted == &one);
	assert(buffer.head == 0);
	assert(items[0] == &one && items[1] == &two);
	assert(pointer_buffer_is_full(&buffer));
	assert(pointer_buffer_get_count(&buffer) == 2);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &one);
	found = pointer_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item == &two);
}

/* Replacing [1] with [2] returns 1 and leaves the only slot occupied. */
static void test_push_overwrites_the_only_slot(void) {
	int one = 1;
	int two = 2;
	void* items[1] = { &one };
	pointer_buffer buffer = { .items = items, .capacity = 1, .count = 1 };
	void* evicted;
	void* item;
	bool overwritten;
	bool found;

	overwritten = pointer_buffer_push(&buffer, &two, &evicted);

	assert(overwritten);
	assert(evicted == &one);
	assert(pointer_buffer_get_count(&buffer) == 1);
	assert(pointer_buffer_is_full(&buffer));
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &two);
	found = pointer_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item == &two);
}

/* [1, 2, 3] becomes [2, 3, 4] and then [3, 4, 5] without shifting entries. */
static void test_repeated_pushes_evict_in_order_and_keep_logical_indices(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	int five = 5;
	void* items[3] = { &one, &two, &three };
	pointer_buffer buffer = { .items = items, .capacity = 3, .count = 3 };
	void* evicted;
	void* item;
	bool overwritten;
	bool found;

	overwritten = pointer_buffer_push(&buffer, &four, &evicted);

	assert(overwritten);
	assert(evicted == &one);
	assert(buffer.head == 1 && buffer.count == 3);
	assert(items[0] == &four && items[1] == &two && items[2] == &three);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &two);
	found = pointer_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item == &four);

	overwritten = pointer_buffer_push(&buffer, &five, &evicted);

	assert(overwritten);
	assert(evicted == &two);
	assert(buffer.head == 2);
	assert(items[0] == &four && items[1] == &five && items[2] == &three);
	assert(pointer_buffer_get_count(&buffer) == 3);
	assert(pointer_buffer_is_full(&buffer));
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &three);
	found = pointer_buffer_get_at(&buffer, 0, &item);
	assert(found);
	assert(item == &three);
	found = pointer_buffer_get_at(&buffer, 1, &item);
	assert(found);
	assert(item == &four);
	found = pointer_buffer_get_at(&buffer, 2, &item);
	assert(found);
	assert(item == &five);
	found = pointer_buffer_get_at(&buffer, 3, &item);
	assert(!found);
	assert(item == &five);
	found = pointer_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item == &five);
}

/* Pop 1 from [1, 2], reuse its slot for 3, then drain [2, 3] across the boundary. */
static void test_push_after_pop_reuses_free_slot_without_evicting(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[2] = { &one, &two };
	pointer_buffer buffer = { .items = items, .capacity = 2, .count = 2 };
	void* popped;
	void* evicted = &one;
	void* item;
	bool success;
	bool overwritten;
	bool found;

	success = pointer_buffer_pop(&buffer, &popped);
	assert(success);
	assert(popped == &one);
	assert(!pointer_buffer_is_full(&buffer));

	overwritten = pointer_buffer_push(&buffer, &three, &evicted);

	assert(!overwritten);
	assert(evicted == &one);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &two);
	found = pointer_buffer_get_last(&buffer, &item);
	assert(found);
	assert(item == &three);

	success = pointer_buffer_pop(&buffer, &popped);
	assert(success);
	assert(popped == &two);
	success = pointer_buffer_pop(&buffer, &popped);
	assert(success);
	assert(popped == &three);
	assert(pointer_buffer_is_empty(&buffer));
}

/* Popping [] must leave the count at zero. */
static void test_pop_preserves_output_when_empty(void) {
	void* items[1];
	pointer_buffer buffer = { .items = items, .capacity = 1 };
	int old = 7;
	void* popped = &old;
	bool success;

	success = pointer_buffer_pop(&buffer, &popped);

	assert(!success);
	assert(popped == &old);
	assert(pointer_buffer_get_count(&buffer) == 0);
}

/* Clearing [2, 1] preserves the slots. Pushing 3 then starts a new history [3]. */
static void test_clear_discards_wrapped_entries_and_preserves_capacity(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[2] = { &one, &two };
	pointer_buffer buffer = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	void* evicted = &one;
	void* item = &one;
	bool overwritten;
	bool found;

	pointer_buffer_clear(&buffer);

	assert(pointer_buffer_is_empty(&buffer));
	assert(pointer_buffer_get_capacity(&buffer) == 2);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(!found);
	assert(item == &one);
	found = pointer_buffer_get_last(&buffer, &item);
	assert(!found);
	assert(item == &one);
	assert(items[0] == &one && items[1] == &two);

	overwritten = pointer_buffer_push(&buffer, &three, &evicted);
	assert(!overwritten);
	assert(evicted == &one);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &three);
}

/* Traversal yields [2, 1, 1] across the boundary and leaves all entries in place. */
static void test_iterator_visits_wrapped_duplicates_in_pop_order(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one, &one, &two };
	pointer_buffer buffer = { .items = items, .capacity = 3, .count = 3, .head = 2 };
	pointer_buffer_iter iter;
	void** entry;
	void* item;
	bool found;

	pointer_buffer_get_iter(&buffer, &iter);

	entry = pointer_buffer_iter_next(&iter);
	assert(entry == &items[2]);
	entry = pointer_buffer_iter_next(&iter);
	assert(entry == &items[0]);
	entry = pointer_buffer_iter_next(&iter);
	assert(entry == &items[1]);
	entry = pointer_buffer_iter_next(&iter);
	assert(entry == NULL);
	entry = pointer_buffer_iter_next(&iter);
	assert(entry == NULL);
	assert(pointer_buffer_get_count(&buffer) == 3);
	found = pointer_buffer_get_first(&buffer, &item);
	assert(found);
	assert(item == &two);
}

int main(void) {
	test_init_starts_empty_without_writing_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_push_stores_null_in_wrapped_slot();
	test_push_overwrites_wrapped_head_without_output();
	test_push_stores_and_evicts_null_pointer();
	test_push_preserves_output_until_full();
	test_push_overwrites_the_only_slot();
	test_repeated_pushes_evict_in_order_and_keep_logical_indices();
	test_push_after_pop_reuses_free_slot_without_evicting();
	test_pop_preserves_output_when_empty();
	test_clear_discards_wrapped_entries_and_preserves_capacity();
	test_iterator_visits_wrapped_duplicates_in_pop_order();
	return 0;
}
