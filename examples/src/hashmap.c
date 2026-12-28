#include <lwc/hashmap.h>

#include <stdbool.h>
#include <stdio.h>

#define LWC_TEMPLATE LWC_HASHMAP(count_map, int, LWC_KEY_STR(key))
#include <lwc/template.h>

static bool examples_int(void) {
	count_map counts;
	count_map_bucket buckets[3];
	count_map_entry entries[2];
	int count;

	if(!count_map_init(&counts, buckets, 3, entries, 2))
		return false;

	if(!count_map_insert(&counts, "apple", 0))
		return false;

	if(!count_map_insert(&counts, "pear", 4))
		return false;

	/* A zero count is a stored value. */
	if(!count_map_find(&counts, "apple", &count))
		return false;

	printf("Apples: %d\n", count);

	/* Both slots are occupied, but an existing count can still change. */
	if(!count_map_update(&counts, "pear", 6))
		return false;

	if(!count_map_remove(&counts, "pear", &count))
		return false;

	printf("Removed %d pears\n", count);
	if(!count_map_contains(&counts, "pear"))
		printf("No entry for pear\n");

	return true;
}

struct item {
	const char* name;
};

#define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item*, LWC_KEY_UINT(key))
#include <lwc/template.h>

static bool examples_struct_pointer(void) {
	item_map map;
	item_map_bucket buckets[3];
	item_map_entry entries[2];
	struct item sensor = { "sensor" };
	struct item motor = { "motor" };
	struct item* item;
	const item_map_entry* entry;

	if(!item_map_init(&map, buckets, 3, entries, 2))
		return false;

	/* Two keys in bucket 0 refer to the same object. */
	if(!item_map_insert(&map, 42, &sensor))
		return false;

	if(!item_map_insert(&map, 45, &sensor))
		return false;

	/* Discard one mapping and reuse its slot. The other key still refers to the sensor. */
	if(!item_map_remove(&map, 42, NULL))
		return false;

	if(!item_map_insert(&map, 7, NULL))
		return false;

	/* Assign the motor to the key reserved with a NULL value. */
	if(!item_map_update(&map, 7, &motor))
		return false;

	if(item_map_find(&map, 45, &item) && item != NULL)
		printf("Found %s for key 45\n", item->name);

	LWC_FOREACH(item_map, &map, entry) {
		printf("%u -> %s\n", entry->key, entry->value->name);
	}

	return true;
}

int main(void) {
	if(!examples_int())
		return 1;

	if(!examples_struct_pointer())
		return 1;

	return 0;
}
