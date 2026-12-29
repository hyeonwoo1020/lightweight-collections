/**
 * @file
 * @brief Checks each range set against one flag per integer.
 */
#include <lwc/rangeset.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { VALUES = 99, WORDS = (VALUES + 31) / 32 };

#if defined(TEST_RANGESET_BITMAP) || defined(TEST_RANGESET_DYNAMIC) || defined(TEST_RANGESET_DYNAMIC_BOUNDS)
enum { SLOTS = (VALUES + 1) / 2 };
#else
enum { SLOTS = 4 };
#endif

#ifndef TEST_RANGESET
#define TEST_RANGESET LWC_RANGESET
#endif
#define LWC_TEMPLATE TEST_RANGESET(int_set, int)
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
	int_set_range found;
	size_t count = 0;
	int i;
	bool complete = true;
	bool success;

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
		success = int_set_find(set, i - 1, &found);
		assert(success);
		assert(found.first == range->first && found.last == range->last);
		assert(int_set_contains_range(set, range->first, range->last));
		count++;
	}

	assert(count == count_ranges(present));
}

/* Only bitmap insertion may keep partial changes when the slots run out. */
int main(void) {
	int_set set;
#if defined(TEST_RANGESET_BITMAP)
	uint32_t items[WORDS];
#elif defined(TEST_RANGESET_RBTREE) || defined(TEST_RANGESET_AVLTREE)
	int_set_node items[SLOTS];
#elif !defined(TEST_RANGESET_DYNAMIC) && !defined(TEST_RANGESET_DYNAMIC_BOUNDS)
	int_set_range items[SLOTS];
#endif
	bool present[VALUES] = { false };
	bool next[VALUES];
	int step;
	int first;
	int last;
	int i;
	int operation;
	uint32_t bitmap[WORDS];
	int bit;
	bool fits;
	bool success;

#if defined(TEST_RANGESET_DYNAMIC_BOUNDS)
	success = int_set_init(&set, 0, VALUES - 1);
#elif defined(TEST_RANGESET_DYNAMIC)
	success = int_set_init(&set, 1, 0, VALUES - 1);
#else
	success = int_set_init(&set, items, sizeof(items) / sizeof(items[0]), 0, VALUES - 1);
#endif
	assert(success);

	srand(42);
	for(step = 0; step < 10000; step++) {
		first = rand() % VALUES;
		last = first;
		if(rand() % 2 == 0)
			last += rand() % (VALUES - first);

		operation = rand() % 3;
		for(i = 0; i < WORDS; i++) {
			bitmap[i] = ((uint32_t)rand() << 16) ^ (uint32_t)rand();
		}

		memcpy(next, present, sizeof(next));
		for(i = first; i <= last; i++) {
			if(operation == 2) {
				bit = i - first;
				if(((bitmap[bit / 32] >> (bit % 32)) & 1U) != 0)
					next[i] = true;
			} else {
				next[i] = operation == 1;
			}
		}

		fits = count_ranges(next) <= SLOTS;
		if(operation == 2) {
			success = int_set_insert_bitmap(&set, first, bitmap, (size_t)(last - first + 1));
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

#if defined(TEST_RANGESET_DYNAMIC) || defined(TEST_RANGESET_DYNAMIC_BOUNDS)
	int_set_fini(&set);
#endif
	return 0;
}
