#include <lwc/hashset.h>

#include <stdio.h>

struct item {
	unsigned int key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET_DYNAMIC(item_set, struct item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>

int main(void) {
	item_set set;
	struct item one = { .key = 1 };
	struct item two = { .key = 2 };
	struct item three = { .key = 3 };
	struct item* item;
	size_t buckets;
	int result = 1;

	if(!item_set_init(&set, 2))
		return 1;

	/* With two buckets, keys 1 and 3 both use bucket 1. */
	if(!item_set_insert(&set, &one))
		goto cleanup;

	if(!item_set_insert(&set, &three))
		goto cleanup;

	/* Inserting key 2 doubles the bucket count and moves key 3 to bucket 3. */
	buckets = item_set_get_bucket_count(&set);
	if(!item_set_insert(&set, &two))
		goto cleanup;

	printf("Buckets: %zu -> %zu\n", buckets, item_set_get_bucket_count(&set));
	item = item_set_find(&set, 3);
	if(item != &three)
		goto cleanup;

	printf("Found the original item with key %u after rehashing\n", item->key);
	result = 0;

cleanup:
	item_set_fini(&set);
	return result;
}
