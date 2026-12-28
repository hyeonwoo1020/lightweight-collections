/**
 * @file
 * @brief Compares a circular queue with a linear array.
 */
#include <lwc/queue.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

#define LWC_TEMPLATE LWC_QUEUE(int_queue, int)
#include <lwc/template.h>

/* Check FIFO order after each push, pop or clear. */
int main(void) {
	enum { CAPACITY = 5 };
	int_queue queue;
	int_queue_iter iter;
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

	initialized = int_queue_init(&queue, items, CAPACITY);
	assert(initialized);

	srand(42);
	for(step = 0; step < 10000; step++) {
		operation = rand() % 32;
		if(operation == 0) {
			int_queue_clear(&queue);
			head = 0;
			count = 0;
		} else if(operation <= 16) {
			item = rand() % CAPACITY;
			pushed = int_queue_push(&queue, item);
			assert(pushed == (count < CAPACITY));

			if(count < CAPACITY) {
				expected[count] = item;
				count++;
			}
		} else {
			removed = int_queue_pop(&queue, &item);
			assert(removed == (count > 0));

			if(count > 0) {
				assert(item == expected[0]);
				head = (head + 1) % CAPACITY;
				count--;
				for(i = 0; i < count; i++) {
					expected[i] = expected[i + 1];
				}
			}
		}

		assert(queue.head == head);
		assert(int_queue_get_count(&queue) == count);
		item = -1;
		found = int_queue_get_first(&queue, &item);
		assert(found == (count > 0));
		assert(item == (count == 0 ? -1 : expected[0]));
		item = -1;
		found = int_queue_get_last(&queue, &item);
		assert(found == (count > 0));
		assert(item == (count == 0 ? -1 : expected[count - 1]));

		int_queue_get_iter(&queue, &iter);
		for(i = 0; i < count; i++) {
			assert(items[(head + i) % CAPACITY] == expected[i]);
			slot = int_queue_iter_next(&iter);
			assert(slot == &items[(head + i) % CAPACITY]);
		}

		slot = int_queue_iter_next(&iter);
		assert(slot == NULL);
	}

	return 0;
}
