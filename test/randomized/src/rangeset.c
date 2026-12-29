/**
 * @file
 * @brief Checks a fixed-capacity range set against one flag per integer.
 */
#include <lwc/rangeset.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { VALUES = 24, SLOTS = 4 };

#define LWC_TEMPLATE LWC_RANGESET(int_set, int)
#include <lwc/template.h>

/* Count the starts of consecutive runs to predict whether an update fits. */
static size_t count_ranges(const bool* present) {
	size_t count = 0;
	int i;

	for(i = 0; i < VALUES; i++) {
		if(present[i] && (i == 0 || !present[i - 1]))
			count++;
	}

	return count;
}

/* Keep every union range containing an old value. Discard only the highest
 * entirely new ranges until the remaining union fits. */
static void trim_bitmap_union(bool* next, const bool* present) {
	size_t excess = count_ranges(next) - SLOTS;
	int end = VALUES;
	int first;
	int i;
	bool existing;

	while(excess > 0) {
		while(end > 0 && !next[end - 1]) {
			end--;
		}

		assert(end > 0);
		first = end;
		existing = false;
		while(first > 0 && next[first - 1]) {
			first--;
			if(present[first])
				existing = true;
		}

		if(!existing) {
			for(i = first; i < end; i++) {
				next[i] = false;
			}

			excess--;
		}

		end = first;
	}
}

/* Compare membership, complete coverage and each maximal range in order. */
static void check_set(const int_set* set, const bool* present) {
	const int_set_range* range;
	int i;
	bool complete = true;

	for(i = 0; i < VALUES; i++) {
		assert(int_set_contains(set, i) == present[i]);
		if(!present[i])
			complete = false;
	}

	assert(int_set_is_complete(set) == complete);
	i = 0;
	LWC_FOREACH(int_set, set, range) {
		while(i < VALUES && !present[i]) {
			i++;
		}

		assert(i < VALUES && range->first == i);
		while(i < VALUES && present[i]) {
			i++;
		}

		assert(range->last == i - 1);
	}

	assert(set->count == count_ranges(present));
}

/* Only bitmap insertion may keep partial changes when the four slots run out. */
int main(void) {
	int_set set;
	int_set_range items[SLOTS];
	bool present[VALUES] = { false };
	bool next[VALUES];
	int step;
	int first;
	int last;
	int i;
	int operation;
	uint32_t bitmap;
	bool fits;
	bool success;

	success = int_set_init(&set, items, SLOTS, 0, VALUES - 1);
	assert(success);

	srand(42);
	for(step = 0; step < 10000; step++) {
		first = rand() % VALUES;
		last = first;
		if(rand() % 2 == 0)
			last += rand() % (VALUES - first);

		operation = rand() % 3;
		bitmap = (uint32_t)rand();
		memcpy(next, present, sizeof(next));
		for(i = first; i <= last; i++) {
			if(operation == 2) {
				if(((bitmap >> (i - first)) & 1U) != 0)
					next[i] = true;
			} else {
				next[i] = operation == 1;
			}
		}

		fits = count_ranges(next) <= SLOTS;
		if(operation == 2) {
			success = int_set_insert_bitmap(&set, first, &bitmap, (size_t)(last - first + 1));
			if(!fits)
				trim_bitmap_union(next, present);
		} else if(operation == 1) {
			success = int_set_insert_range(&set, first, last);
		} else {
			success = int_set_remove_range(&set, first, last);
		}

		assert(success == fits);
		if(fits || operation == 2)
			memcpy(present, next, sizeof(present));

		check_set(&set, present);
	}

	return 0;
}
