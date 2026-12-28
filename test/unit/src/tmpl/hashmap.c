/**
 * @file
 * @brief Checks external keys, bucket chains and reusable map entries.
 */
#include <lwc/hashmap.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

struct item {
	int data;
};

#define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item, LWC_KEY_UINT(key))
#include <lwc/template.h>

/* Initialization empties both buckets without writing to the unused entry. */
static void test_init_clears_buckets_and_keeps_entry_storage_untouched(void) {
	item_map map;
	item_map_entry entries[1] = { { .key = 9 } };
	item_map_bucket buckets[2] = { &entries[0].node, &entries[0].node };
	bool initialized;

	initialized = item_map_init(&map, buckets, 2, entries, 1);

	assert(initialized);
	assert(buckets[0] == NULL);
	assert(buckets[1] == NULL);
	assert(entries[0].key == 9);
	assert(item_map_get_capacity(&map) == 1);
	assert(item_map_get_count(&map) == 0);
	assert(item_map_is_empty(&map));
	assert(!item_map_is_full(&map));
}

/* A missing bucket array cannot replace the live mapping for key 1. */
static void test_init_rejects_null_buckets_without_losing_mapping(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item item = { 10 };
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);

	initialized = item_map_init(&map, NULL, 1, entries, 1);

	assert(!initialized);
	assert(item_map_find(&map, 1) == &item);
}

/* A zero bucket count leaves the supplied bucket head untouched. */
static void test_init_rejects_zero_buckets(void) {
	item_map map;
	item_map_entry entries[1];
	item_map_bucket buckets[1] = { &entries[0].node };
	bool initialized;

	initialized = item_map_init(&map, buckets, 0, entries, 1);

	assert(!initialized);
	assert(buckets[0] == &entries[0].node);
}

/* A missing entry array must be detected before clearing the bucket. */
static void test_init_rejects_null_entries(void) {
	item_map map;
	item_map_entry entry;
	item_map_bucket buckets[1] = { &entry.node };
	bool initialized;

	initialized = item_map_init(&map, buckets, 1, NULL, 1);

	assert(!initialized);
	assert(buckets[0] == &entry.node);
}

/* Reinitializing with zero slots must preserve the live chain [3]. */
static void test_init_rejects_zero_capacity_without_clearing_map(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item item = { 30 };
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 3, &item);
	assert(inserted);

	initialized = item_map_init(&map, buckets, 1, entries, 0);

	assert(!initialized);
	assert(item_map_get_capacity(&map) == 1);
	assert(item_map_find(&map, 3) == &item);
}

/* Changing the value object's only field leaves its external key 42 intact. */
static void test_find_uses_external_key_after_value_changes(void) {
	item_map map;
	item_map_bucket buckets[2];
	item_map_entry entries[1];
	struct item item = { 10 };
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 2, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 42, &item);
	assert(inserted);

	item.data = 99;

	assert(item_map_find(&map, 42) == &item);
	assert(item_map_find(&map, 99) == NULL);
	assert(item_map_get_count(&map) == 1);
	assert(!item_map_is_empty(&map));
}

/* Rejecting NULL leaves the only slot available and the bucket empty. */
static void test_insert_rejects_null_value(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);

	inserted = item_map_insert(&map, 1, NULL);

	assert(!inserted);
	assert(item_map_is_empty(&map));
	assert(buckets[0] == NULL);
}

/* Reject another 1 behind 4 in [4, 1] without replacing its value or consuming a slot. */
static void test_insert_rejects_duplicate_at_tail_of_chain(void) {
	item_map map;
	item_map_bucket buckets[3];
	item_map_entry entries[3];
	struct item one = { 10 };
	struct item four = { 40 };
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 3, entries, 3);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &one);
	assert(inserted);
	inserted = item_map_insert(&map, 4, &four);
	assert(inserted);

	inserted = item_map_insert(&map, 1, &four);

	assert(!inserted);
	assert(item_map_get_count(&map) == 2);
	assert(!item_map_is_full(&map));
	assert(item_map_find(&map, 1) == &one);
	assert(item_map_find(&map, 4) == &four);
	assert(item_map_find(&map, 7) == NULL);
}

/* With one slot, a second key fails even though its bucket is empty. */
static void test_insert_stops_at_entry_capacity(void) {
	item_map map;
	item_map_bucket buckets[2];
	item_map_entry entries[1];
	struct item item = { 10 };
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 2, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);

	inserted = item_map_insert(&map, 2, &item);

	assert(!inserted);
	assert(item_map_is_full(&map));
	assert(item_map_find(&map, 1) == &item);
	assert(item_map_find(&map, 2) == NULL);
}

/* Removing 1 from [4, 1] leaves [4] pointing to the same object. */
static void test_remove_preserves_other_key_for_shared_value(void) {
	item_map map;
	item_map_bucket buckets[3];
	item_map_entry entries[2];
	struct item item = { 10 };
	struct item* removed;
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 3, entries, 2);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);
	inserted = item_map_insert(&map, 4, &item);
	assert(inserted);

	removed = item_map_remove(&map, 1);

	assert(removed == &item);
	assert(item_map_find(&map, 1) == NULL);
	assert(item_map_find(&map, 4) == &item);
	assert(item_map_get_count(&map) == 1);
	assert(!item_map_is_full(&map));
}

/* A missing key in the same bucket leaves [1] unchanged. */
static void test_remove_missing_key_returns_null(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item item = { 10 };
	struct item* removed;
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);

	removed = item_map_remove(&map, 2);

	assert(removed == NULL);
	assert(item_map_find(&map, 1) == &item);
	assert(item_map_is_full(&map));
}

/* Reuse both holes in [3, 2, 1] -> [3] -> [5, 4, 3] without overwriting 3. */
static void test_insert_reuses_multiple_removed_slots(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[3];
	struct item first = { 10 };
	struct item second = { 20 };
	struct item third = { 30 };
	struct item* removed;
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 1, entries, 3);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &first);
	assert(inserted);
	inserted = item_map_insert(&map, 2, &second);
	assert(inserted);
	inserted = item_map_insert(&map, 3, &third);
	assert(inserted);
	removed = item_map_remove(&map, 2);
	assert(removed == &second);
	removed = item_map_remove(&map, 1);
	assert(removed == &first);

	inserted = item_map_insert(&map, 4, &first);
	assert(inserted);
	inserted = item_map_insert(&map, 5, &second);

	assert(inserted);
	assert(item_map_is_full(&map));
	assert(item_map_find(&map, 3) == &third);
	assert(item_map_find(&map, 4) == &first);
	assert(item_map_find(&map, 5) == &second);
}

/* Clearing [1] with one removed slot must allow a fresh chain [4, 3]. */
static void test_clear_restores_all_slots_after_removal(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[2];
	struct item first = { 10 };
	struct item second = { 20 };
	struct item* removed;
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 1, entries, 2);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &first);
	assert(inserted);
	inserted = item_map_insert(&map, 2, &second);
	assert(inserted);
	removed = item_map_remove(&map, 2);
	assert(removed == &second);

	item_map_clear(&map);

	assert(item_map_is_empty(&map));
	assert(item_map_find(&map, 1) == NULL);
	assert(buckets[0] == NULL);
	inserted = item_map_insert(&map, 3, &first);
	assert(inserted);
	inserted = item_map_insert(&map, 4, &second);
	assert(inserted);
	assert(item_map_find(&map, 3) == &first);
	assert(item_map_find(&map, 4) == &second);
}

/* Visit [2] then [3, 1]. Removing 3 during traversal must still yield 1. */
static void test_iter_next_visits_pairs_after_removing_current_entry(void) {
	item_map map;
	item_map_bucket buckets[2];
	item_map_entry entries[3];
	struct item one = { 10 };
	struct item two = { 20 };
	struct item three = { 30 };
	struct item* removed;
	item_map_iter iter;
	const item_map_entry* entry;
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 2, entries, 3);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &one);
	assert(inserted);
	inserted = item_map_insert(&map, 2, &two);
	assert(inserted);
	inserted = item_map_insert(&map, 3, &three);
	assert(inserted);

	item_map_get_iter(&map, &iter);
	entry = item_map_iter_next(&iter);
	assert(entry != NULL && entry->key == 2 && entry->value == &two);
	entry = item_map_iter_next(&iter);
	assert(entry != NULL && entry->key == 3 && entry->value == &three);
	removed = item_map_remove(&map, entry->key);
	assert(removed == &three);

	entry = item_map_iter_next(&iter);
	assert(entry != NULL && entry->key == 1 && entry->value == &one);
	entry = item_map_iter_next(&iter);
	assert(entry == NULL);
}

#define LWC_TEMPLATE LWC_HASHMAP(name_map, void, LWC_KEY_STR(name))
#include <lwc/template.h>

/* Distinct buffers containing "cat" refer to one key in the generated name field. */
static void test_string_keys_compare_contents_and_preserve_original_pointer(void) {
	name_map map;
	name_map_bucket buckets[1];
	name_map_entry entries[2];
	char original[] = "cat";
	char duplicate[] = "cat";
	int value = 1;
	int other = 2;
	bool initialized;
	bool inserted;

	initialized = name_map_init(&map, buckets, 1, entries, 2);
	assert(initialized);
	inserted = name_map_insert(&map, original, &value);
	assert(inserted);

	inserted = name_map_insert(&map, duplicate, &other);

	assert(!inserted);
	assert(entries[0].name == original);
	assert(name_map_find(&map, duplicate) == &value);
	assert(name_map_find(&map, "Cat") == NULL);
}

struct point {
	int x;
	int y;
};

static size_t hash_point(struct point point) {
	return (size_t)point.x;
}

static bool equal_point(struct point a, struct point b) {
	return a.x == b.x && a.y == b.y;
}

#define LWC_TEMPLATE LWC_HASHMAP(point_map, int, LWC_KEY_HASHED(struct point, key, hash_point, equal_point))
#include <lwc/template.h>

/* Changing (1, 2) to (1, 3) after insertion cannot change the stored key. */
static void test_custom_struct_key_is_copied_and_compared_by_value(void) {
	point_map map;
	point_map_bucket buckets[2];
	point_map_entry entries[1];
	struct point key = { 1, 2 };
	struct point original = { 1, 2 };
	int value = 10;
	int* removed;
	bool initialized;
	bool inserted;

	initialized = point_map_init(&map, buckets, 2, entries, 1);
	assert(initialized);
	inserted = point_map_insert(&map, key, &value);
	assert(inserted);

	key.y = 3;

	assert(point_map_find(&map, key) == NULL);
	assert(point_map_find(&map, original) == &value);
	removed = point_map_remove(&map, original);
	assert(removed == &value);
}

#if defined(LWC_TEMPLATE) || defined(LWC_TMPL_HASHMAP) || defined(LWC_KEY_MEMBER) || \
	defined(LWC_HASH_FN) || defined(LWC_MATCH_FN) || defined(LWC_MATCH_VALUE)
#error "Hash map helpers leaked from a template"
#endif

int main(void) {
	test_init_clears_buckets_and_keeps_entry_storage_untouched();
	test_init_rejects_null_buckets_without_losing_mapping();
	test_init_rejects_zero_buckets();
	test_init_rejects_null_entries();
	test_init_rejects_zero_capacity_without_clearing_map();
	test_find_uses_external_key_after_value_changes();
	test_insert_rejects_null_value();
	test_insert_rejects_duplicate_at_tail_of_chain();
	test_insert_stops_at_entry_capacity();
	test_remove_preserves_other_key_for_shared_value();
	test_remove_missing_key_returns_null();
	test_insert_reuses_multiple_removed_slots();
	test_clear_restores_all_slots_after_removal();
	test_iter_next_visits_pairs_after_removing_current_entry();
	test_string_keys_compare_contents_and_preserve_original_pointer();
	test_custom_struct_key_is_copied_and_compared_by_value();

	return 0;
}
