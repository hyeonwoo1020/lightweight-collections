#include <lwc/hashmap.h>

#include <stdio.h>

struct item {
	int value;
};

#define LWC_TEMPLATE LWC_HASHMAP_DYNAMIC(item_map, struct item*, LWC_KEY_UINT(key))
#include <lwc/template.h>

int main(void) {
	item_map map;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item* item;
	const item_map_entry* entry;
	size_t buckets;
	size_t capacity;
	int result = 1;

	if(!item_map_init(&map, 2))
		return 1;

	if(!item_map_insert(&map, 42, &one))
		goto cleanup;

	if(!item_map_insert(&map, 45, &one))
		goto cleanup;

	/* A third key grows both arrays. The first two keys still share one item. */
	buckets = item_map_get_bucket_count(&map);
	capacity = item_map_get_capacity(&map);
	if(!item_map_insert(&map, 7, &two))
		goto cleanup;

	printf("Buckets: %zu -> %zu\n", buckets, item_map_get_bucket_count(&map));
	printf("Entry capacity: %zu -> %zu\n", capacity, item_map_get_capacity(&map));

	/* Start a new traversal after growth because the entries have moved. */
	LWC_FOREACH(item_map, &map, entry) {
		item = entry->value;
		printf("%u -> %d\n", entry->key, item->value);
	}

	result = 0;

cleanup:
	item_map_fini(&map);
	return result;
}
