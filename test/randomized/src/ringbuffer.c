/**
 * @file
 * @brief Compares void and int ring buffers with a linear array of recent entries.
 */
#include <lwc/ringbuffer.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(pointer_buffer, void)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(int_buffer, int)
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
	int* removed;
	void* result;
	int* typed_result;
	size_t head = 0;
	size_t count = 0;
	size_t i;
	int step;
	int operation;
	bool initialized;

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
		} else if(operation <= 22) {
			item = operation == 1 ? NULL : &values[rand() % CAPACITY];
			result = pointer_buffer_push(&buffer, item);
			typed_result = int_buffer_push(&typed, item);

			removed = NULL;
			if(item != NULL) {
				if(count == CAPACITY) {
					removed = expected[0];
					head = (head + 1) % CAPACITY;
					count--;
					memmove(expected, expected + 1, count * sizeof(*expected));
				}

				expected[count++] = item;
			}

			assert(result == removed);
			assert(typed_result == removed);
		} else {
			result = pointer_buffer_pop(&buffer);
			typed_result = int_buffer_pop(&typed);
			removed = count == 0 ? NULL : expected[0];
			assert(result == removed);
			assert(typed_result == removed);

			if(count > 0) {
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
		assert(pointer_buffer_get_first(&buffer) == (count == 0 ? NULL : expected[0]));
		assert(int_buffer_get_first(&typed) == (count == 0 ? NULL : expected[0]));
		assert(pointer_buffer_get_last(&buffer) == (count == 0 ? NULL : expected[count - 1]));
		assert(int_buffer_get_last(&typed) == (count == 0 ? NULL : expected[count - 1]));
		assert(pointer_buffer_get_at(&buffer, count) == NULL);
		assert(int_buffer_get_at(&typed, count) == NULL);

		pointer_buffer_get_iter(&buffer, &iter);
		int_buffer_get_iter(&typed, &typed_iter);
		for(i = 0; i < count; i++) {
			assert(items[(head + i) % CAPACITY] == expected[i]);
			assert(typed_items[(head + i) % CAPACITY] == expected[i]);
			assert(pointer_buffer_get_at(&buffer, i) == expected[i]);
			assert(int_buffer_get_at(&typed, i) == expected[i]);
			result = pointer_buffer_iter_next(&iter);
			typed_result = int_buffer_iter_next(&typed_iter);
			assert(result == expected[i]);
			assert(typed_result == expected[i]);
		}

		result = pointer_buffer_iter_next(&iter);
		typed_result = int_buffer_iter_next(&typed_iter);
		assert(result == NULL);
		assert(typed_result == NULL);
	}

	return 0;
}
