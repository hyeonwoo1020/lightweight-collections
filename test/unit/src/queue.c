/**
 * @file
 * @brief Checks FIFO order and circular slot reuse with fixed inputs.
 */
#include <lwc/queue.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_QUEUE(pointer_queue, void*)
#include <lwc/template.h>

/* A void* queue accepts different object types. Pop [number, letter] in FIFO order. */
static void test_void_queue_preserves_pointers_to_different_object_types(void) {
	pointer_queue queue;
	void* items[2];
	int number = 1;
	char letter = 'a';
	bool initialized;
	bool pushed;
	void* first;
	void* second;
	bool success;

	initialized = pointer_queue_init(&queue, items, 2);
	assert(initialized);
	pushed = pointer_queue_push(&queue, &number);
	assert(pushed);
	pushed = pointer_queue_push(&queue, &letter);
	assert(pushed);

	success = pointer_queue_pop(&queue, &first);
	assert(success);
	success = pointer_queue_pop(&queue, &second);

	assert(success);
	assert(first == &number);
	assert(second == &letter);
}

/* Initializing [] preserves the supplied slots and makes all three available. */
static void test_init_starts_empty_without_writing_slots(void) {
	pointer_queue queue;
	int old = 7;
	void* items[3] = { &old, &old, &old };
	void* item = &old;
	bool initialized;
	bool found;

	initialized = pointer_queue_init(&queue, items, 3);

	assert(initialized);
	assert(pointer_queue_get_capacity(&queue) == 3);
	assert(pointer_queue_get_count(&queue) == 0);
	assert(pointer_queue_is_empty(&queue));
	assert(!pointer_queue_is_full(&queue));
	found = pointer_queue_get_first(&queue, &item);
	assert(!found);
	assert(item == &old);
	found = pointer_queue_get_last(&queue, &item);
	assert(!found);
	assert(item == &old);
	assert(items[0] == &old && items[1] == &old && items[2] == &old);
}

/* A missing array must leave the existing queue [1] intact. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	pointer_queue queue = { .items = items, .capacity = 1, .count = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_queue_init(&queue, NULL, 3);

	assert(!initialized);
	assert(pointer_queue_get_capacity(&queue) == 1);
	found = pointer_queue_get_first(&queue, &item);
	assert(found);
	assert(item == &one);
}

/* Zero capacity must preserve the current head in the second slot. */
static void test_init_rejects_zero_capacity(void) {
	int two = 2;
	void* items[2] = { NULL, &two };
	pointer_queue queue = { .items = items, .capacity = 2, .count = 1, .head = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_queue_init(&queue, items, 0);

	assert(!initialized);
	assert(pointer_queue_get_capacity(&queue) == 2);
	found = pointer_queue_get_first(&queue, &item);
	assert(found);
	assert(item == &two);
}

/* Visit both slots of [NULL, 1] even though the first pointer is NULL. */
static void test_foreach_continues_after_null_pointer(void) {
	int one = 1;
	void* items[2] = { &one, &one };
	pointer_queue queue = { .items = items, .capacity = 2 };
	void** slot;
	void** visited[2];
	size_t count = 0;
	bool pushed;

	pushed = pointer_queue_push(&queue, NULL);
	assert(pushed);
	pushed = pointer_queue_push(&queue, &one);
	assert(pushed);

	LWC_FOREACH(pointer_queue, &queue, slot) {
		assert(count < 2);
		visited[count++] = slot;
	}

	assert(count == 2);
	assert(visited[0] == &items[0]);
	assert(*visited[0] == NULL);
	assert(visited[1] == &items[1]);
	assert(*visited[1] == &one);
}

/* A one-slot queue holds [1], rejects 2 and can hold [2] after a pop. */
static void test_full_queue_preserves_only_entry_until_popped(void) {
	pointer_queue queue;
	void* items[1];
	int one = 1;
	int two = 2;
	void* item;
	bool initialized;
	bool pushed;
	void* popped;
	bool success;
	bool found;

	initialized = pointer_queue_init(&queue, items, 1);
	assert(initialized);
	pushed = pointer_queue_push(&queue, &one);
	assert(pushed);
	assert(pointer_queue_is_full(&queue));

	pushed = pointer_queue_push(&queue, &two);

	assert(!pushed);
	assert(pointer_queue_get_count(&queue) == 1);
	found = pointer_queue_get_first(&queue, &item);
	assert(found);
	assert(item == &one);
	found = pointer_queue_get_last(&queue, &item);
	assert(found);
	assert(item == &one);

	success = pointer_queue_pop(&queue, &popped);
	assert(success);
	assert(popped == &one);
	assert(pointer_queue_is_empty(&queue));
	pushed = pointer_queue_push(&queue, &two);
	assert(pushed);
	found = pointer_queue_get_first(&queue, &item);
	assert(found);
	assert(item == &two);
}

/* Fill [1, 2, 3], pop 1 and push 4. Slots [4, 2, 3] must drain as [2, 3, 4]. */
static void test_push_reuses_front_slot_and_pop_wraps_in_fifo_order(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* items[3] = {0};
	pointer_queue queue;
	void* popped;
	void* item;
	bool initialized;
	bool pushed;
	bool success;
	bool found;

	initialized = pointer_queue_init(&queue, items, 3);
	assert(initialized);

	pushed = pointer_queue_push(&queue, &one);

	assert(pushed);
	assert(queue.head == 0 && queue.count == 1);
	assert(items[0] == &one);

	pushed = pointer_queue_push(&queue, &two);

	assert(pushed);
	assert(queue.head == 0 && queue.count == 2);
	assert(items[0] == &one && items[1] == &two);

	pushed = pointer_queue_push(&queue, &three);

	assert(pushed);
	assert(queue.head == 0 && queue.count == 3);
	assert(items[0] == &one && items[1] == &two && items[2] == &three);

	success = pointer_queue_pop(&queue, &popped);

	assert(success);
	assert(popped == &one);
	assert(queue.head == 1 && queue.count == 2);
	assert(items[1] == &two && items[2] == &three);

	pushed = pointer_queue_push(&queue, &four);

	assert(pushed);
	assert(queue.head == 1 && queue.count == 3);
	assert(items[0] == &four && items[1] == &two && items[2] == &three);
	assert(pointer_queue_is_full(&queue));
	found = pointer_queue_get_first(&queue, &item);
	assert(found);
	assert(item == &two);
	found = pointer_queue_get_last(&queue, &item);
	assert(found);
	assert(item == &four);

	success = pointer_queue_pop(&queue, &popped);
	assert(success);
	assert(popped == &two);
	success = pointer_queue_pop(&queue, &popped);
	assert(success);
	assert(popped == &three);
	success = pointer_queue_pop(&queue, &popped);
	assert(success);
	assert(popped == &four);
	assert(pointer_queue_is_empty(&queue));
}

/* Clearing [2, 1] leaves old slots untouched. Popping [] ignores them. */
static void test_clear_discards_wrapped_entries_and_preserves_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	pointer_queue queue = { .items = items, .capacity = 2, .count = 2, .head = 1 };
	void* popped = &one;
	void* item;
	bool pushed;
	bool success;
	bool found;

	pointer_queue_clear(&queue);
	success = pointer_queue_pop(&queue, &popped);

	assert(!success);
	assert(popped == &one);
	assert(pointer_queue_is_empty(&queue));
	assert(pointer_queue_get_capacity(&queue) == 2);
	assert(items[0] == &one && items[1] == &two);

	pushed = pointer_queue_push(&queue, &one);
	assert(pushed);
	found = pointer_queue_get_first(&queue, &item);
	assert(found);
	assert(item == &one);
}

/* Traversal yields [2, 1, 1] across the boundary and leaves all entries in place. */
static void test_iterator_visits_wrapped_duplicates_in_pop_order(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one, &one, &two };
	pointer_queue queue = { .items = items, .capacity = 3, .count = 3, .head = 2 };
	pointer_queue_iter iter;
	void** entry;
	void* item;
	bool found;

	pointer_queue_get_iter(&queue, &iter);

	entry = pointer_queue_iter_next(&iter);
	assert(entry == &items[2]);
	entry = pointer_queue_iter_next(&iter);
	assert(entry == &items[0]);
	entry = pointer_queue_iter_next(&iter);
	assert(entry == &items[1]);
	entry = pointer_queue_iter_next(&iter);
	assert(entry == NULL);
	entry = pointer_queue_iter_next(&iter);
	assert(entry == NULL);
	assert(pointer_queue_get_count(&queue) == 3);
	found = pointer_queue_get_first(&queue, &item);
	assert(found);
	assert(item == &two);
}

/* A stored NULL is a valid first entry and must be copied to the output. */
static void test_get_first_succeeds_for_null_pointer(void) {
	int old = 7;
	void* items[1] = { NULL };
	pointer_queue queue = { .items = items, .capacity = 1, .count = 1 };
	void* item = &old;
	bool found;

	found = pointer_queue_get_first(&queue, &item);

	assert(found);
	assert(item == NULL);
	assert(pointer_queue_get_count(&queue) == 1);
}

int main(void) {
	test_get_first_succeeds_for_null_pointer();
	test_void_queue_preserves_pointers_to_different_object_types();
	test_init_starts_empty_without_writing_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_foreach_continues_after_null_pointer();
	test_full_queue_preserves_only_entry_until_popped();
	test_push_reuses_front_slot_and_pop_wraps_in_fifo_order();
	test_clear_discards_wrapped_entries_and_preserves_capacity();
	test_iterator_visits_wrapped_duplicates_in_pop_order();
	return 0;
}
