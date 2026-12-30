#include <lwc/hashset.h>

#include <stdio.h>
#include <string.h>

struct item {
	unsigned int key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>

static void example_uint_key(void) {
	item_set set;
	struct lwc_hashset_node* buckets[3];
	struct item one = { .key = 1 };
	struct item four = { .key = 4 };
	struct item* item;

	item_set_init(&set, buckets, 3);

	/* Both 1 % 3 and 4 % 3 select bucket 1. */
	item_set_insert(&set, &one);
	item_set_insert(&set, &four);

	item = item_set_find(&set, 1);
	if(item != NULL) {
		item_set_remove(&set, item);
		printf("Removed key %u\n", item->key);
	}

	LWC_FOREACH(item_set, &set, item) {
		printf("Remaining key %u\n", item->key);
	}
}

/* Lookup takes the key by value, so wrap the array in a struct. */
struct binary_key {
	unsigned char bytes[12];
};

struct binary_item {
	struct binary_key key;
	int value;
	struct lwc_hashset_node node;
};

/* Zero bytes are part of the key. Hash all 12 bytes. */
static size_t hash_binary_key(struct binary_key key) {
	size_t hash = 5381;
	size_t i;

	for(i = 0; i < sizeof(key.bytes); i++) {
		hash = (size_t)(hash * 33u + key.bytes[i]);
	}

	return hash;
}

static bool equal_binary_key(struct binary_key a, struct binary_key b) {
	return memcmp(a.bytes, b.bytes, sizeof(a.bytes)) == 0;
}

#define LWC_TEMPLATE LWC_HASHSET(binary_set, struct binary_item, node, \
	LWC_KEY_HASHED(struct binary_key, key, hash_binary_key, equal_binary_key))
#include <lwc/template.h>

static void example_binary_key(void) {
	binary_set set;
	struct lwc_hashset_node* buckets[2];
	struct binary_item one = { .key.bytes = { 0x41, [11] = 1 }, .value = 10 };
	struct binary_item three = { .key.bytes = { 0x41, [11] = 3 }, .value = 30 };
	struct binary_key lookup = { .bytes = { 0x41, [11] = 1 } };
	struct binary_item* item;

	binary_set_init(&set, buckets, 2);

	/* The ten middle bytes are zero. Only the last byte differs. */
	binary_set_insert(&set, &one);
	binary_set_insert(&set, &three);

	/* A separate key with the same bytes finds the original item. */
	item = binary_set_find(&set, lookup);
	if(item != NULL)
		printf("Found value %d using a 12-byte key\n", item->value);
}

int main(void) {
	example_uint_key();
	example_binary_key();

	return 0;
}
