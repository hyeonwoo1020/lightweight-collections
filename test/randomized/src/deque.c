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
	int items[CAPACITY];
	int expected[CAPACITY];
	int item;
	int* slot;
	size_t head = 0;
	size_t count = 0;
	size_t i;
	int step;
	int operation;
	bool initialized;
	bool found;
	bool removed;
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
			item = rand() % CAPACITY;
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
			item = rand() % CAPACITY;
			pushed = int_deque_push_last(&deque, item);
			assert(pushed == (count < CAPACITY));

			if(count < CAPACITY)
				expected[count++] = item;
		} else if(operation <= 24) {
			removed = int_deque_pop_first(&deque, &item);
			assert(removed == (count > 0));

			if(count > 0) {
				assert(item == expected[0]);
				head = (head + 1) % CAPACITY;
				count--;
				for(i = 0; i < count; i++) {
					expected[i] = expected[i + 1];
				}
			}
		} else {
			removed = int_deque_pop_last(&deque, &item);
			assert(removed == (count > 0));

			if(count > 0) {
				assert(item == expected[count - 1]);
				count--;
			}
		}

		assert(deque.head == head);
		assert(int_deque_get_count(&deque) == count);
		assert(int_deque_is_empty(&deque) == (count == 0));
		assert(int_deque_is_full(&deque) == (count == CAPACITY));
		item = -1;
		found = int_deque_get_first(&deque, &item);
		assert(found == (count > 0));
		assert(item == (count == 0 ? -1 : expected[0]));
		item = -1;
		found = int_deque_get_last(&deque, &item);
		assert(found == (count > 0));
		assert(item == (count == 0 ? -1 : expected[count - 1]));
		found = int_deque_get_at(&deque, count, &item);
		assert(!found);

		int_deque_get_iter(&deque, &iter);
		for(i = 0; i < count; i++) {
			assert(items[(head + i) % CAPACITY] == expected[i]);
			found = int_deque_get_at(&deque, i, &item);
			assert(found);
			assert(item == expected[i]);
			slot = int_deque_iter_next(&iter);
			assert(slot == &items[(head + i) % CAPACITY]);
		}

		slot = int_deque_iter_next(&iter);
		assert(slot == NULL);
	}

	return 0;
}
