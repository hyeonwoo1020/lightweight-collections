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
	int* items[CAPACITY];
	int* expected[CAPACITY];
	int values[CAPACITY] = { 1, 2, 3, 4, 5 };
	int* item;
	size_t count = 0;
	size_t i;
	int step;
	int operation;
	bool initialized;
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
			item = &values[rand() % CAPACITY];
			pushed = int_stack_push(&stack, item);
			assert(pushed == (count < CAPACITY));

			if(count < CAPACITY) {
				expected[count] = item;
				count++;
			}
		} else {
			item = int_stack_pop(&stack);
			assert(item == (count == 0 ? NULL : expected[count - 1]));

			if(count > 0)
				count--;
		}

		assert(int_stack_get_count(&stack) == count);
		assert(int_stack_get_top(&stack) == (count == 0 ? NULL : expected[count - 1]));

		int_stack_get_iter(&stack, &iter);
		for(i = 0; i < count; i++) {
			assert(items[i] == expected[i]);
			item = int_stack_iter_next(&iter);
			assert(item == expected[count - 1 - i]);
		}

		item = int_stack_iter_next(&iter);
		assert(item == NULL);
	}

	return 0;
}
