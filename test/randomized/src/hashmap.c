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

#define LWC_TEMPLATE LWC_HASHMAP(int_map, int, LWC_KEY_INT(key))
#include <lwc/template.h>

/* Check each key by lookup and ensure traversal yields every live mapping once. */
static void check_map(const int_map* map, int* const* expected, size_t count) {
	bool seen[KEY_COUNT] = { false };
	const int_map_entry* entry;
	int key;

	assert(int_map_get_count(map) == count);
	assert(int_map_is_empty(map) == (count == 0));
	assert(int_map_is_full(map) == (count == CAPACITY));
	LWC_FOREACH(int_map, map, entry) {
		key = entry->key;
		assert(key >= 0 && key < KEY_COUNT);
		assert(!seen[key]);
		assert(entry->value != NULL);
		assert(entry->value == expected[key]);
		seen[key] = true;
	}

	for(key = 0; key < KEY_COUNT; key++) {
		assert(seen[key] == (expected[key] != NULL));
		assert(int_map_find(map, key) == expected[key]);
	}
}

/* Share four values across keys and repeatedly fill, empty and reuse slots. */
int main(void) {
	int_map map;
	int_map_bucket buckets[BUCKET_COUNT];
	int_map_entry entries[CAPACITY];
	int values[4] = { 10, 20, 30, 40 };
	int* expected[KEY_COUNT] = { NULL };
	size_t count = 0;
	int* value;
	int* removed;
	int key;
	int action;
	int step;
	bool initialized;
	bool inserted;

	initialized = int_map_init(&map, buckets, BUCKET_COUNT, entries, CAPACITY);
	assert(initialized);
	srand(42);
	for(step = 0; step < 10000; step++) {
		key = rand() % KEY_COUNT;
		action = rand() % 64;
		if(action == 0) {
			int_map_clear(&map);
			for(key = 0; key < KEY_COUNT; key++) {
				expected[key] = NULL;
			}

			count = 0;
		} else if(action < 32) {
			removed = int_map_remove(&map, key);
			assert(removed == expected[key]);
			if(removed != NULL) {
				expected[key] = NULL;
				count--;
			}
		} else {
			value = &values[rand() % 4];
			inserted = int_map_insert(&map, key, value);
			assert(inserted == (expected[key] == NULL && count < CAPACITY));
			if(inserted) {
				expected[key] = value;
				count++;
			}
		}

		check_map(&map, expected, count);
	}

	return 0;
}
