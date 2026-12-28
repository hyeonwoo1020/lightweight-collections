/**
 * @file
 * @brief Checks contiguous stack storage and top-to-bottom traversal.
 */
#include <lwc/stack.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

#define LWC_TEMPLATE LWC_STACK(int_stack, int)
#include <lwc/template.h>

/* Check LIFO order after each push, pop or clear. */
int main(void) {
	enum { CAPACITY = 5 };
	int_stack stack;
	int_stack_iter iter;
	int items[CAPACITY];
	int expected[CAPACITY];
	int item;
	int* slot;
	size_t count = 0;
	size_t i;
	int step;
	int operation;
	bool initialized;
	bool found;
	bool removed;
	bool pushed;

	initialized = int_stack_init(&stack, items, CAPACITY);
	assert(initialized);

	srand(42);
	for(step = 0; step < 10000; step++) {
		operation = rand() % 32;
		if(operation == 0) {
			int_stack_clear(&stack);
			count = 0;
		} else if(operation <= 16) {
			item = rand() % CAPACITY;
			pushed = int_stack_push(&stack, item);
			assert(pushed == (count < CAPACITY));

			if(count < CAPACITY) {
				expected[count] = item;
				count++;
			}
		} else {
			removed = int_stack_pop(&stack, &item);
			assert(removed == (count > 0));

			if(count > 0) {
				assert(item == expected[count - 1]);
				count--;
			}
		}

		assert(int_stack_get_count(&stack) == count);
		item = -1;
		found = int_stack_get_top(&stack, &item);
		assert(found == (count > 0));
		assert(item == (count == 0 ? -1 : expected[count - 1]));

		int_stack_get_iter(&stack, &iter);
		for(i = 0; i < count; i++) {
			assert(items[i] == expected[i]);
			slot = int_stack_iter_next(&iter);
			assert(slot == &items[count - 1 - i]);
		}

		slot = int_stack_iter_next(&iter);
		assert(slot == NULL);
	}

	return 0;
}
