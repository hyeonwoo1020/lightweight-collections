#include <lwc/hashmap.h>

#include <stdio.h>

struct item {
	const char* name;
};

#define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item, LWC_KEY_UINT(key))
#include <lwc/template.h>

int main(void) {
	item_map map;
	item_map_bucket buckets[3];
	item_map_entry entries[2];
	struct item sensor = { "sensor" };
	struct item motor = { "motor" };
	struct item* item;
	const item_map_entry* entry;

	if(!item_map_init(&map, buckets, 3, entries, 2))
		return 1;

	/* Two keys in bucket 0 refer to the same object. */
	if(!item_map_insert(&map, 42, &sensor))
		return 1;

	if(!item_map_insert(&map, 45, &sensor))
		return 1;

	/* Removing one key frees a slot and leaves the other mapping intact. */
	item_map_remove(&map, 42);
	if(!item_map_insert(&map, 7, &motor))
		return 1;

	item = item_map_find(&map, 45);
	if(item != NULL)
		printf("Found %s for key 45\n", item->name);

	LWC_FOREACH(item_map, &map, entry) {
		printf("%u -> %s\n", entry->key, entry->value->name);
	}

	return 0;
}
