/**
 * @file
 * @brief Checks bitmap updates against an unpacked array of flags.
 */
#include <lwc/bitmap.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

enum { CHANNELS = 37 };

#define LWC_TEMPLATE LWC_BITMAP(channel_flags, CHANNELS)
#include <lwc/template.h>

/* Compare every bit and the population after each individual or bulk change. */
int main(void) {
	channel_flags bits = LWC_BITMAP_TMPL_INITIALIZER;
	bool expected[CHANNELS] = { false };
	size_t index;
	size_t count;
	size_t i;
	int step;
	int operation;
	bool success;

	srand(42);
	for(step = 0; step < 10000; step++) {
		operation = rand() % 32;
		index = (size_t)rand() % CHANNELS;
		if(operation == 0) {
			channel_flags_clear(&bits);
			for(i = 0; i < CHANNELS; i++) {
				expected[i] = false;
			}
		} else if(operation == 1) {
			channel_flags_fill(&bits);
			for(i = 0; i < CHANNELS; i++) {
				expected[i] = true;
			}
		} else if(operation < 12) {
			success = channel_flags_set(&bits, index);
			assert(success);
			expected[index] = true;
		} else if(operation < 22) {
			success = channel_flags_unset(&bits, index);
			assert(success);
			expected[index] = false;
		} else {
			success = channel_flags_flip(&bits, index);
			assert(success);
			expected[index] = !expected[index];
		}

		count = 0;
		for(i = 0; i < CHANNELS; i++) {
			assert(channel_flags_test(&bits, i) == expected[i]);
			if(expected[i])
				count++;
		}

		assert(channel_flags_get_count(&bits) == count);
		assert(channel_flags_is_empty(&bits) == (count == 0));
		assert(channel_flags_is_full(&bits) == (count == CHANNELS));
	}

	return 0;
}
