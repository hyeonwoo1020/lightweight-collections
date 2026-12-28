/**
 * @file
 * @brief Checks a bounded hash map against an array indexed by key.
 */
#include <lwc/hashmap.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

enum { KEY_COUNT = 19, CAPACITY = 7, BUCKET_COUNT = 3 };

#define LWC_TEMPLATE LWC_HASHMAP(int_map, int*, LWC_KEY_INT(key))
#include <lwc/template.h>

struct expected_entry {
	bool present;
	int* value;
};

/* Check each key by lookup and ensure traversal yields every live mapping once. */
static void check_map(const int_map* map, const struct expected_entry* expected, size_t count) {
	bool seen[KEY_COUNT] = { false };
	const int_map_entry* entry;
	int sentinel = -1;
	int* value;
	int key;
	bool found;

	assert(int_map_get_count(map) == count);
	assert(int_map_is_empty(map) == (count == 0));
	assert(int_map_is_full(map) == (count == CAPACITY));
	LWC_FOREACH(int_map, map, entry) {
		key = entry->key;
		assert(key >= 0 && key < KEY_COUNT);
		assert(!seen[key]);
		assert(expected[key].present);
		assert(entry->value == expected[key].value);
		seen[key] = true;
	}

	for(key = 0; key < KEY_COUNT; key++) {
		assert(seen[key] == expected[key].present);
		assert(int_map_contains(map, key) == expected[key].present);
		value = &sentinel;
		found = int_map_find(map, key, &value);
		assert(found == expected[key].present);
		assert(value == (found ? expected[key].value : &sentinel));
	}
}

/* Store shared pointers and NULL while repeatedly filling, emptying and reusing slots. */
int main(void) {
	int_map map;
	int_map_bucket buckets[BUCKET_COUNT];
	int_map_entry entries[CAPACITY];
	int values[4] = { 10, 20, 30, 40 };
	struct expected_entry expected[KEY_COUNT] = { { false, NULL } };
	size_t count = 0;
	int sentinel = -1;
	int* value;
	int key;
	int action;
	int step;
	bool initialized;
	bool inserted;
	bool updated;
	bool removed;

	initialized = int_map_init(&map, buckets, BUCKET_COUNT, entries, CAPACITY);
	assert(initialized);
	srand(42);
	for(step = 0; step < 10000; step++) {
		key = rand() % KEY_COUNT;
		action = rand() % 64;
		if(action == 0) {
			int_map_clear(&map);
			for(key = 0; key < KEY_COUNT; key++) {
				expected[key].present = false;
			}

			count = 0;
		} else if(action < 24) {
			value = &sentinel;
			removed = int_map_remove(&map, key, &value);
			assert(removed == expected[key].present);
			assert(value == (removed ? expected[key].value : &sentinel));
			if(removed) {
				expected[key].present = false;
				count--;
			}
		} else if(action < 40) {
			value = action == 24 ? NULL : &values[rand() % 4];
			updated = int_map_update(&map, key, value);
			assert(updated == expected[key].present);
			if(updated)
				expected[key].value = value;
		} else {
			value = action == 40 ? NULL : &values[rand() % 4];
			inserted = int_map_insert(&map, key, value);
			assert(inserted == (!expected[key].present && count < CAPACITY));
			if(inserted) {
				expected[key].present = true;
				expected[key].value = value;
				count++;
			}
		}

		check_map(&map, expected, count);
	}

	return 0;
}
