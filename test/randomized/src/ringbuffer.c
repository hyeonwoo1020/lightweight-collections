/**
 * @file
 * @brief Compares void* and int* ring buffers with a linear array of recent entries.
 */
#include <lwc/ringbuffer.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(pointer_buffer, void*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(int_buffer, int*)
#include <lwc/template.h>

/* Check returned pointers, logical indices and traversal after each operation. */
int main(void) {
	enum { CAPACITY = 5 };
	pointer_buffer buffer;
	pointer_buffer_iter iter;
	int_buffer typed;
	int_buffer_iter typed_iter;
	void* items[CAPACITY];
	int* typed_items[CAPACITY];
	int* expected[CAPACITY];
	int values[CAPACITY] = { 1, 2, 3, 4, 5 };
	int* item;
	void* result;
	int* typed_result;
	void** slot;
	int** typed_slot;
	size_t head = 0;
	size_t count = 0;
	size_t i;
	int step;
	int operation;
	bool initialized;
	bool found;
	bool had_room;
	bool typed_had_room;
	bool removed;
	bool typed_removed;

	initialized = pointer_buffer_init(&buffer, items, CAPACITY);
	assert(initialized);
	initialized = int_buffer_init(&typed, typed_items, CAPACITY);
	assert(initialized);

	srand(42);
	for(step = 0; step < 10000; step++) {
		operation = rand() % 32;
		if(operation == 0) {
			pointer_buffer_clear(&buffer);
			int_buffer_clear(&typed);
			head = 0;
			count = 0;
		} else if(operation <= 11) {
			item = operation == 1 ? NULL : &values[rand() % CAPACITY];
			had_room = pointer_buffer_push(&buffer, item);
			typed_had_room = int_buffer_push(&typed, item);

			assert(had_room == (count < CAPACITY));
			assert(typed_had_room == had_room);
			if(count < CAPACITY)
				expected[count++] = item;
		} else if(operation <= 22) {
			item = operation == 12 ? NULL : &values[rand() % CAPACITY];
			had_room = pointer_buffer_push_force(&buffer, item, &result);
			typed_had_room = int_buffer_push_force(&typed, item, &typed_result);

			assert(had_room == (count < CAPACITY));
			assert(typed_had_room == had_room);
			if(count == CAPACITY) {
				assert(result == expected[0]);
				assert(typed_result == expected[0]);
				head = (head + 1) % CAPACITY;
				count--;
				memmove(expected, expected + 1, count * sizeof(*expected));
			}

			expected[count++] = item;
		} else {
			removed = pointer_buffer_pop(&buffer, &result);
			typed_removed = int_buffer_pop(&typed, &typed_result);

			assert(removed == (count > 0));
			assert(typed_removed == removed);
			if(count > 0) {
				assert(result == expected[0]);
				assert(typed_result == expected[0]);
				head = (head + 1) % CAPACITY;
				count--;
				memmove(expected, expected + 1, count * sizeof(*expected));
			}
		}

		assert(buffer.head == head && typed.head == head);
		assert(pointer_buffer_get_count(&buffer) == count);
		assert(int_buffer_get_count(&typed) == count);
		assert(pointer_buffer_is_full(&buffer) == (count == CAPACITY));
		assert(int_buffer_is_full(&typed) == (count == CAPACITY));
		result = NULL;
		found = pointer_buffer_get_first(&buffer, &result);
		assert(found == (count > 0));
		assert(result == (count == 0 ? NULL : expected[0]));
		typed_result = NULL;
		found = int_buffer_get_first(&typed, &typed_result);
		assert(found == (count > 0));
		assert(typed_result == (count == 0 ? NULL : expected[0]));
		result = NULL;
		found = pointer_buffer_get_last(&buffer, &result);
		assert(found == (count > 0));
		assert(result == (count == 0 ? NULL : expected[count - 1]));
		typed_result = NULL;
		found = int_buffer_get_last(&typed, &typed_result);
		assert(found == (count > 0));
		assert(typed_result == (count == 0 ? NULL : expected[count - 1]));
		found = pointer_buffer_get_at(&buffer, count, &result);
		assert(!found);
		found = int_buffer_get_at(&typed, count, &typed_result);
		assert(!found);

		pointer_buffer_get_iter(&buffer, &iter);
		int_buffer_get_iter(&typed, &typed_iter);
		for(i = 0; i < count; i++) {
			assert(items[(head + i) % CAPACITY] == expected[i]);
			assert(typed_items[(head + i) % CAPACITY] == expected[i]);
			found = pointer_buffer_get_at(&buffer, i, &result);
			assert(found);
			assert(result == expected[i]);
			found = int_buffer_get_at(&typed, i, &typed_result);
			assert(found);
			assert(typed_result == expected[i]);
			slot = pointer_buffer_iter_next(&iter);
			typed_slot = int_buffer_iter_next(&typed_iter);
			assert(slot == &items[(head + i) % CAPACITY]);
			assert(typed_slot == &typed_items[(head + i) % CAPACITY]);
		}

		slot = pointer_buffer_iter_next(&iter);
		typed_slot = int_buffer_iter_next(&typed_iter);
		assert(slot == NULL);
		assert(typed_slot == NULL);
	}

	return 0;
}
