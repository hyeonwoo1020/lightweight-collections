/**
 * @file
 * @brief Compares a circular queue with a linear array.
 */
#include <lwc/queue.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

/* Check FIFO order after each push, pop or clear. */
int main(void) {
	enum { CAPACITY = 5 };
	struct lwc_queue queue;
	struct lwc_queue_iter iter;
	void* items[CAPACITY];
	void* expected[CAPACITY];
	int values[CAPACITY] = { 1, 2, 3, 4, 5 };
	void* item;
	size_t count = 0;
	size_t i;
	int step;
	int operation;
	bool initialized;
	bool pushed;

	initialized = lwc_queue_init(&queue, items, CAPACITY);
	assert(initialized);

	srand(42);
	for(step = 0; step < 10000; step++) {
		operation = rand() % 32;
		if(operation == 0) {
			lwc_queue_clear(&queue);
			count = 0;
		} else if(operation <= 16) {
			item = &values[rand() % CAPACITY];
			pushed = lwc_queue_push(&queue, item);
			assert(pushed == (count < CAPACITY));

			if(count < CAPACITY) {
				expected[count] = item;
				count++;
			}
		} else {
			item = lwc_queue_pop(&queue);
			assert(item == (count == 0 ? NULL : expected[0]));

			if(count > 0) {
				count--;
				for(i = 0; i < count; i++) {
					expected[i] = expected[i + 1];
				}
			}
		}

		assert(lwc_queue_get_count(&queue) == count);
		assert(lwc_queue_get_first(&queue) == (count == 0 ? NULL : expected[0]));
		assert(lwc_queue_get_last(&queue) == (count == 0 ? NULL : expected[count - 1]));

		lwc_queue_get_iter(&queue, &iter);
		for(i = 0; i < count; i++) {
			item = lwc_queue_iter_next(&iter);
			assert(item == expected[i]);
		}

		item = lwc_queue_iter_next(&iter);
		assert(item == NULL);
	}

	return 0;
}
