/**
 * @file
 * @brief Compares indexed list operations with an array of expected pointers.
 */
#include <lwc/arraylist.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(int_list, int)
#include <lwc/template.h>

/* Check the contiguous entries after insertions, replacements and both removal modes. */
int main(void) {
	enum { CAPACITY = 5 };
	int_list list;
	int_list_iter iter;
	int* items[CAPACITY];
	int* expected[CAPACITY];
	int values[CAPACITY] = { 1, 2, 3, 4, 5 };
	int* item;
	size_t count = 0;
	size_t index;
	size_t i;
	int step;
	int operation;
	bool initialized;
	bool inserted;
	bool replaced;

	initialized = int_list_init(&list, items, CAPACITY);
	assert(initialized);

	srand(42);
	for(step = 0; step < 10000; step++) {
		operation = rand() % 41;
		index = (size_t)rand() % (count + 2);
		if(operation == 0) {
			int_list_clear(&list);
			count = 0;
		} else if(operation <= 16) {
			item = &values[rand() % CAPACITY];
			inserted = int_list_insert_at(&list, index, item);
			assert(inserted == (index <= count && count < CAPACITY));

			if(index <= count && count < CAPACITY) {
				for(i = count; i > index; i--) {
					expected[i] = expected[i - 1];
				}

				expected[index] = item;
				count++;
			}
		} else if(operation <= 24) {
			item = &values[rand() % CAPACITY];
			replaced = int_list_set_at(&list, index, item);
			assert(replaced == (index < count));

			if(index < count)
				expected[index] = item;
		} else if(operation <= 32) {
			item = int_list_remove_at(&list, index);
			assert(item == (index < count ? expected[index] : NULL));

			if(index < count) {
				count--;
				for(i = index; i < count; i++) {
					expected[i] = expected[i + 1];
				}
			}
		} else {
			item = int_list_swap_remove_at(&list, index);
			assert(item == (index < count ? expected[index] : NULL));

			if(index < count) {
				expected[index] = expected[count - 1];
				count--;
			}
		}

		assert(int_list_get_count(&list) == count);
		assert(int_list_is_empty(&list) == (count == 0));
		assert(int_list_is_full(&list) == (count == CAPACITY));
		assert(int_list_get_first(&list) == (count == 0 ? NULL : expected[0]));
		assert(int_list_get_last(&list) == (count == 0 ? NULL : expected[count - 1]));
		assert(int_list_get_at(&list, count) == NULL);

		int_list_get_iter(&list, &iter);
		for(i = 0; i < count; i++) {
			assert(items[i] == expected[i]);
			assert(int_list_get_at(&list, i) == expected[i]);
			item = int_list_iter_next(&iter);
			assert(item == expected[i]);
		}

		item = int_list_iter_next(&iter);
		assert(item == NULL);
	}

	return 0;
}
