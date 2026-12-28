/**
 * @file
 * @brief Checks typed lookups with different key types and node offsets.
 */
#include <lwc/hashset.h>

/* Keep assertions active even when the build defines NDEBUG. */
#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <string.h>

struct item {
	unsigned int id;
	const char* name;
	struct lwc_hashset_node id_node;
	struct lwc_hashset_node name_node;
};

static size_t hash_id(unsigned int id) {
	return (size_t)id;
}

static bool equal_id(unsigned int a, unsigned int b) {
	return a == b;
}

/* Force equal-length names into the same bucket. */
static size_t hash_name(const char* name) {
	return strlen(name);
}

static bool equal_name(const char* a, const char* b) {
	return strcmp(a, b) == 0;
}

#define LWC_TEMPLATE LWC_HASHSET(id_set, struct item, id_node, \
	LWC_KEY_HASHED(unsigned int, id, hash_id, equal_id))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHSET(name_set, struct item, name_node, \
	LWC_KEY_HASHED(const char*, name, hash_name, equal_name))
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a hash set"
#endif

/* The wrapper propagates initialization failure for a zero bucket count. */
static void test_init_rejects_zero_buckets(void) {
	id_set set;
	struct lwc_hashset_node* buckets[1];
	bool initialized;

	initialized = id_set_init(&set, buckets, 0);

	assert(!initialized);
}

/* Lookup by value returns the original item containing the non-leading node. */
static void test_find_returns_enclosing_item_or_null(void) {
	id_set set;
	struct lwc_hashset_node* buckets[3];
	struct item one = { .id = 1 };
	bool initialized;
	bool inserted;

	initialized = id_set_init(&set, buckets, 3);
	assert(initialized);
	inserted = id_set_insert(&set, &one);
	assert(inserted);

	assert(!id_set_is_empty(&set));
	assert(id_set_get_count(&set) == 1);
	assert(id_set_find(&set, 1) == &one);
	assert(id_set_find(&set, 2) == NULL);
}

/* In [4, 1], find 1 behind 4 and reject the missing key 7 in the same bucket. */
static void test_find_compares_keys_along_chain(void) {
	id_set set;
	struct lwc_hashset_node* buckets[3];
	struct item one = { .id = 1 };
	struct item four = { .id = 4 };
	bool initialized;
	bool inserted;

	initialized = id_set_init(&set, buckets, 3);
	assert(initialized);
	inserted = id_set_insert(&set, &one);
	assert(inserted);
	inserted = id_set_insert(&set, &four);
	assert(inserted);

	assert(id_set_find(&set, 1) == &one);
	assert(id_set_find(&set, 7) == NULL);
}

/* Inserting 1, 3, 2, 5 grows the odd chain [1] -> [3, 1] -> [5, 3, 1] alongside [2]. */
static void test_interleaved_insertions_preserve_both_bucket_chains(void) {
	id_set set;
	struct lwc_hashset_node* buckets[2];
	struct item one = { .id = 1 };
	struct item two = { .id = 2 };
	struct item three = { .id = 3 };
	struct item five = { .id = 5 };
	bool initialized;
	bool inserted;

	initialized = id_set_init(&set, buckets, 2);
	assert(initialized);

	inserted = id_set_insert(&set, &one);

	assert(inserted);
	assert(id_set_get_count(&set) == 1);
	assert(buckets[0] == NULL && buckets[1] == &one.id_node);
	assert(one.id_node.prev_next == &buckets[1] && one.id_node.next == NULL);

	inserted = id_set_insert(&set, &three);

	assert(inserted);
	assert(id_set_get_count(&set) == 2);
	assert(buckets[0] == NULL && buckets[1] == &three.id_node);
	assert(three.id_node.prev_next == &buckets[1] && three.id_node.next == &one.id_node);
	assert(one.id_node.prev_next == &three.id_node.next && one.id_node.next == NULL);

	inserted = id_set_insert(&set, &two);

	assert(inserted);
	assert(id_set_get_count(&set) == 3);
	assert(buckets[0] == &two.id_node && buckets[1] == &three.id_node);
	assert(two.id_node.prev_next == &buckets[0] && two.id_node.next == NULL);
	assert(three.id_node.prev_next == &buckets[1] && three.id_node.next == &one.id_node);
	assert(one.id_node.prev_next == &three.id_node.next && one.id_node.next == NULL);

	inserted = id_set_insert(&set, &five);

	assert(inserted);
	assert(id_set_get_count(&set) == 4);
	assert(buckets[0] == &two.id_node && buckets[1] == &five.id_node);
	assert(two.id_node.prev_next == &buckets[0] && two.id_node.next == NULL);
	assert(five.id_node.prev_next == &buckets[1] && five.id_node.next == &three.id_node);
	assert(three.id_node.prev_next == &five.id_node.next && three.id_node.next == &one.id_node);
	assert(one.id_node.prev_next == &three.id_node.next && one.id_node.next == NULL);
}

/* Reject another 1 behind 4 without changing [4, 1] or the candidate node. */
static void test_insert_rejects_duplicate_at_tail(void) {
	id_set set;
	struct lwc_hashset_node* buckets[3];
	struct item one = { .id = 1 };
	struct item four = { .id = 4 };
	struct item duplicate = { .id = 1 };
	bool initialized;
	bool inserted;

	initialized = id_set_init(&set, buckets, 3);
	assert(initialized);
	inserted = id_set_insert(&set, &one);
	assert(inserted);
	inserted = id_set_insert(&set, &four);
	assert(inserted);

	inserted = id_set_insert(&set, &duplicate);

	assert(!inserted);
	assert(id_set_get_count(&set) == 2);
	assert(buckets[1] == &four.id_node);
	assert(four.id_node.next == &one.id_node);
	assert(id_set_find(&set, duplicate.id) == &one);
	assert(duplicate.id_node.next == NULL);
	assert(duplicate.id_node.prev_next == NULL);
}

/* Reject a second "cat" stored at a different address and preserve [cat]. */
static void test_insert_rejects_equal_strings_at_different_addresses(void) {
	name_set set;
	struct lwc_hashset_node* buckets[2];
	char original[] = "cat";
	char copy[] = "cat";
	struct item first = { .name = original };
	struct item second = { .name = copy };
	bool initialized;
	bool inserted;

	initialized = name_set_init(&set, buckets, 2);
	assert(initialized);
	inserted = name_set_insert(&set, &first);
	assert(inserted);

	inserted = name_set_insert(&set, &second);

	assert(!inserted);
	assert(name_set_get_count(&set) == 1);
	assert(name_set_find(&set, copy) == &first);
	assert(name_set_find(&set, "dog") == NULL);
}

/* Removing ID 1 from [1] leaves the same item reachable by name in [cat]. */
static void test_remove_preserves_membership_in_other_set(void) {
	id_set ids;
	name_set names;
	struct lwc_hashset_node* id_buckets[2];
	struct lwc_hashset_node* name_buckets[2];
	struct item cat = { .id = 1, .name = "cat" };
	bool initialized;
	bool inserted;

	initialized = id_set_init(&ids, id_buckets, 2);
	assert(initialized);
	initialized = name_set_init(&names, name_buckets, 2);
	assert(initialized);
	inserted = id_set_insert(&ids, &cat);
	assert(inserted);
	inserted = name_set_insert(&names, &cat);
	assert(inserted);

	id_set_remove(&ids, &cat);

	assert(id_set_is_empty(&ids));
	assert(id_set_find(&ids, 1) == NULL);
	assert(name_set_find(&names, "cat") == &cat);
	assert(name_buckets[1] == &cat.name_node);
}

/* Clearing [1] permits inserting the same item under its new key 2. */
static void test_clear_allows_reuse_with_new_key(void) {
	id_set set;
	struct lwc_hashset_node* buckets[3];
	struct item item = { .id = 1 };
	bool initialized;
	bool inserted;

	initialized = id_set_init(&set, buckets, 3);
	assert(initialized);
	inserted = id_set_insert(&set, &item);
	assert(inserted);
	id_set_clear(&set);

	item.id = 2;
	inserted = id_set_insert(&set, &item);

	assert(inserted);
	assert(id_set_get_count(&set) == 1);
	assert(id_set_find(&set, 1) == NULL);
	assert(id_set_find(&set, 2) == &item);
}

/* The iterator returns the item in [1] and then NULL. */
static void test_iter_returns_item_then_null(void) {
	id_set set;
	id_set_iter iter;
	struct lwc_hashset_node* buckets[2];
	struct item one = { .id = 1 };
	struct item* item;
	bool initialized;
	bool inserted;

	initialized = id_set_init(&set, buckets, 2);
	assert(initialized);
	inserted = id_set_insert(&set, &one);
	assert(inserted);
	id_set_get_iter(&set, &iter);

	item = id_set_iter_next(&iter);
	assert(item == &one);
	item = id_set_iter_next(&iter);
	assert(item == NULL);
}

/* Remove dog during traversal of [dog, cat]. The iterator must still reach cat. */
static void test_foreach_removes_current_item_in_collision_chain(void) {
	name_set set;
	struct lwc_hashset_node* buckets[2];
	struct item cat = { .name = "cat" };
	struct item dog = { .name = "dog" };
	struct item* item;
	struct item* last = NULL;
	size_t visits = 0;
	bool initialized;
	bool inserted;

	initialized = name_set_init(&set, buckets, 2);
	assert(initialized);
	inserted = name_set_insert(&set, &cat);
	assert(inserted);
	inserted = name_set_insert(&set, &dog);
	assert(inserted);

	LWC_FOREACH(name_set, &set, item) {
		if(item == &dog)
			name_set_remove(&set, item);

		last = item;
		visits++;
	}

	assert(visits == 2);
	assert(last == &cat);
	assert(item == NULL);
	assert(name_set_get_count(&set) == 1);
	assert(name_set_find(&set, "cat") == &cat);
	assert(name_set_find(&set, "dog") == NULL);
}

/* Clearing the name set changes [cat] to [] and discards the old key. */
static void test_clear_removes_string_keys(void) {
	name_set set;
	struct lwc_hashset_node* buckets[2];
	struct item cat = { .name = "cat" };
	bool initialized;
	bool inserted;

	initialized = name_set_init(&set, buckets, 2);
	assert(initialized);
	inserted = name_set_insert(&set, &cat);
	assert(inserted);

	name_set_clear(&set);

	assert(name_set_is_empty(&set));
	assert(name_set_get_count(&set) == 0);
	assert(name_set_find(&set, "cat") == NULL);
}

int main(void) {
	test_init_rejects_zero_buckets();
	test_find_returns_enclosing_item_or_null();
	test_find_compares_keys_along_chain();
	test_interleaved_insertions_preserve_both_bucket_chains();
	test_insert_rejects_duplicate_at_tail();
	test_insert_rejects_equal_strings_at_different_addresses();
	test_remove_preserves_membership_in_other_set();
	test_clear_allows_reuse_with_new_key();
	test_iter_returns_item_then_null();
	test_foreach_removes_current_item_in_collision_chain();
	test_clear_removes_string_keys();

	return 0;
}
