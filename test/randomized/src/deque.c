/**
 * @file
 * @brief Compares both ends of a circular deque with a linear array.
 */
#include <lwc/deque.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

#define LWC_TEMPLATE LWC_DEQUE(int_deque, int)
#include <lwc/template.h>

/* Check logical indices and iteration after mixed pushes, pops and clears. */
int main(void) {
	enum { CAPACITY = 5 };
	int_deque deque;
	int_deque_iter iter;
	int* items[CAPACITY];
	int* expected[CAPACITY];
	int values[CAPACITY] = { 1, 2, 3, 4, 5 };
	int* item;
	size_t head = 0;
	size_t count = 0;
	size_t i;
	int step;
	int operation;
	bool initialized;
	bool pushed;

	initialized = int_deque_init(&deque, items, CAPACITY);
	assert(initialized);

	srand(42);
	for(step = 0; step < 10000; step++) {
		operation = rand() % 33;
		if(operation == 0) {
			int_deque_clear(&deque);
			head = 0;
			count = 0;
		} else if(operation <= 8) {
			item = &values[rand() % CAPACITY];
			pushed = int_deque_push_first(&deque, item);
			assert(pushed == (count < CAPACITY));

			if(count < CAPACITY) {
				for(i = count; i > 0; i--) {
					expected[i] = expected[i - 1];
				}

				head = (head + CAPACITY - 1) % CAPACITY;
				expected[0] = item;
				count++;
			}
		} else if(operation <= 16) {
			item = &values[rand() % CAPACITY];
			pushed = int_deque_push_last(&deque, item);
			assert(pushed == (count < CAPACITY));

			if(count < CAPACITY)
				expected[count++] = item;
		} else if(operation <= 24) {
			item = int_deque_pop_first(&deque);
			assert(item == (count == 0 ? NULL : expected[0]));

			if(count > 0) {
				head = (head + 1) % CAPACITY;
				count--;
				for(i = 0; i < count; i++) {
					expected[i] = expected[i + 1];
				}
			}
		} else {
			item = int_deque_pop_last(&deque);
			assert(item == (count == 0 ? NULL : expected[count - 1]));

			if(count > 0)
				count--;
		}

		assert(deque.head == head);
		assert(int_deque_get_count(&deque) == count);
		assert(int_deque_is_empty(&deque) == (count == 0));
		assert(int_deque_is_full(&deque) == (count == CAPACITY));
		assert(int_deque_get_first(&deque) == (count == 0 ? NULL : expected[0]));
		assert(int_deque_get_last(&deque) == (count == 0 ? NULL : expected[count - 1]));
		assert(int_deque_get_at(&deque, count) == NULL);

		int_deque_get_iter(&deque, &iter);
		for(i = 0; i < count; i++) {
			assert(items[(head + i) % CAPACITY] == expected[i]);
			assert(int_deque_get_at(&deque, i) == expected[i]);
			item = int_deque_iter_next(&iter);
			assert(item == expected[i]);
		}

		item = int_deque_iter_next(&iter);
		assert(item == NULL);
	}

	return 0;
}
