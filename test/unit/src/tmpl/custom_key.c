/**
 * @file
 * @brief Checks one custom key definition shared by a hash set and a tree.
 */
#include <lwc/hashset.h>
#include <lwc/rbtree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <string.h>

struct binary_key {
	unsigned char bytes[2];
};

struct item {
	struct binary_key key;
	struct lwc_hashset_node hash_node;
	struct lwc_rbtree_node tree_node;
};

static int compare_key(struct binary_key a, struct binary_key b) {
	return memcmp(a.bytes, b.bytes, sizeof(a.bytes));
}

static size_t hash_key(struct binary_key key) {
	return (size_t)key.bytes[0] * 31u + key.bytes[1];
}

#define BINARY_KEY LWC_KEY_CUSTOM(struct binary_key, key, compare_key, hash_key)

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, hash_node, BINARY_KEY)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, tree_node, BINARY_KEY)
#include <lwc/template.h>

/* Insert 1 then 3 after a zero byte. Bucket 1 holds [3, 1], the tree [1, 3]. */
static void test_shared_key_distinguishes_collisions_and_orders_items(void) {
	item_set set;
	item_tree tree;
	struct lwc_hashset_node* buckets[2];
	struct item one = { .key.bytes = { 0, 1 } };
	struct item three = { .key.bytes = { 0, 3 } };
	struct binary_key two = { .bytes = { 0, 2 } };
	bool initialized;
	bool inserted;

	initialized = item_set_init(&set, buckets, 2);
	assert(initialized);
	item_tree_init(&tree);
	inserted = item_set_insert(&set, &one);
	assert(inserted);
	inserted = item_tree_insert(&tree, &one);
	assert(inserted);

	inserted = item_set_insert(&set, &three);
	assert(inserted);
	inserted = item_tree_insert(&tree, &three);
	assert(inserted);

	assert(buckets[1] == &three.hash_node);
	assert(three.hash_node.next == &one.hash_node);
	assert(item_set_find(&set, one.key) == &one);
	assert(item_set_find(&set, three.key) == &three);
	assert(item_tree_get_first(&tree) == &one);
	assert(item_tree_get_next(&one) == &three);
	assert(item_tree_find_less(&tree, three.key) == &one);
	assert(item_tree_find_less_equal(&tree, two) == &one);
	assert(item_tree_find_greater_equal(&tree, two) == &three);
	assert(item_tree_find_greater(&tree, one.key) == &three);
}

/* A second {0, 1} compares equal in both indexes. Each keeps the original. */
static void test_shared_key_rejects_duplicate_in_both_indexes(void) {
	item_set set;
	item_tree tree;
	struct lwc_hashset_node* buckets[2];
	struct item original = { .key.bytes = { 0, 1 } };
	struct item duplicate = { .key.bytes = { 0, 1 } };
	bool initialized;
	bool inserted;

	initialized = item_set_init(&set, buckets, 2);
	assert(initialized);
	item_tree_init(&tree);
	inserted = item_set_insert(&set, &original);
	assert(inserted);
	inserted = item_tree_insert(&tree, &original);
	assert(inserted);

	inserted = item_set_insert(&set, &duplicate);
	assert(!inserted);
	inserted = item_tree_insert(&tree, &duplicate);
	assert(!inserted);

	assert(item_set_get_count(&set) == 1);
	assert(item_tree_get_count(&tree) == 1);
	assert(item_set_find(&set, duplicate.key) == &original);
	assert(item_tree_find(&tree, duplicate.key) == &original);
}

int main(void) {
	test_shared_key_distinguishes_collisions_and_orders_items();
	test_shared_key_rejects_duplicate_in_both_indexes();

	return 0;
}
