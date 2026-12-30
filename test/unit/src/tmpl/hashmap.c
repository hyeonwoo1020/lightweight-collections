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

#define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item*, LWC_KEY_UINT(key))
#include <lwc/template.h>

/* The map includes the set header for its bucket nodes. Only the map is generated. */
#ifdef LWC_TMPL_GENERATE
#error "A collection header must clear LWC_TMPL_GENERATE before including dependencies"
#endif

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
	struct item* result;
	bool initialized;
	bool inserted;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);

	initialized = item_map_init(&map, NULL, 1, entries, 1);

	assert(!initialized);
	found = item_map_find(&map, 1, &result);
	assert(found);
	assert(result == &item);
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
	struct item* result;
	bool initialized;
	bool inserted;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 3, &item);
	assert(inserted);

	initialized = item_map_init(&map, buckets, 1, entries, 0);

	assert(!initialized);
	assert(item_map_get_capacity(&map) == 1);
	found = item_map_find(&map, 3, &result);
	assert(found);
	assert(result == &item);
}

/* Changing the value object's only field leaves its external key 42 intact. */
static void test_find_uses_external_key_after_value_changes(void) {
	item_map map;
	item_map_bucket buckets[2];
	item_map_entry entries[1];
	struct item item = { 10 };
	struct item* result;
	bool initialized;
	bool inserted;
	bool found;

	initialized = item_map_init(&map, buckets, 2, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 42, &item);
	assert(inserted);

	item.data = 99;

	found = item_map_find(&map, 42, &result);
	assert(found);
	assert(result == &item);
	assert(result->data == 99);
	assert(!item_map_contains(&map, 99));
	assert(item_map_get_count(&map) == 1);
	assert(!item_map_is_empty(&map));
}

/* In the chain [4, 1], the tail key stores NULL and key 7 shares the bucket but is absent. */
static void test_contains_distinguishes_null_value_from_missing_key_in_chain(void) {
	item_map map;
	item_map_bucket buckets[3];
	item_map_entry entries[2];
	struct item four = { 40 };
	bool initialized;
	bool inserted;

	initialized = item_map_init(&map, buckets, 3, entries, 2);
	assert(initialized);
	assert(!item_map_contains(&map, 1));

	inserted = item_map_insert(&map, 1, NULL);
	assert(inserted);
	inserted = item_map_insert(&map, 4, &four);
	assert(inserted);

	assert(item_map_contains(&map, 4));
	assert(item_map_contains(&map, 1));
	assert(!item_map_contains(&map, 7));
}

/* A stored NULL occupies the only slot and can be found by its key. */
static void test_find_succeeds_for_stored_null(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item other = { 20 };
	struct item* result = &other;
	bool initialized;
	bool inserted;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, NULL);
	assert(inserted);

	found = item_map_find(&map, 1, &result);

	assert(found);
	assert(result == NULL);
	assert(item_map_is_full(&map));
}

/* A missing key leaves the output intact even when the bucket holds a NULL value. */
static void test_find_missing_key_preserves_output(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item other = { 20 };
	struct item* result = &other;
	bool initialized;
	bool inserted;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, NULL);
	assert(inserted);

	found = item_map_find(&map, 2, &result);

	assert(!found);
	assert(result == &other);
}

/* A lookup without an output must fail and preserve the mapping. */
static void test_find_rejects_null_output(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item item = { 10 };
	bool initialized;
	bool inserted;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);

	found = item_map_find(&map, 1, NULL);

	assert(!found);
	assert(item_map_contains(&map, 1));
	assert(entries[0].value == &item);
}

/* Removing the only key must copy its NULL value and empty the bucket. */
static void test_remove_succeeds_for_stored_null(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item other = { 20 };
	struct item* result = &other;
	bool initialized;
	bool inserted;
	bool removed;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, NULL);
	assert(inserted);

	removed = item_map_remove(&map, 1, &result);

	assert(removed);
	assert(result == NULL);
	assert(!item_map_contains(&map, 1));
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
	struct item* result;
	bool initialized;
	bool inserted;
	bool found;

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
	found = item_map_find(&map, 1, &result);
	assert(found);
	assert(result == &one);
	found = item_map_find(&map, 4, &result);
	assert(found);
	assert(result == &four);
	assert(!item_map_contains(&map, 7));
}

/* With one slot, a second key fails even though its bucket is empty. */
static void test_insert_stops_at_entry_capacity(void) {
	item_map map;
	item_map_bucket buckets[2];
	item_map_entry entries[1];
	struct item item = { 10 };
	struct item* result;
	bool initialized;
	bool inserted;
	bool found;

	initialized = item_map_init(&map, buckets, 2, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);

	inserted = item_map_insert(&map, 2, &item);

	assert(!inserted);
	assert(item_map_is_full(&map));
	found = item_map_find(&map, 1, &result);
	assert(found);
	assert(result == &item);
	assert(!item_map_contains(&map, 2));
}

/* A missing key in the same bucket must not consume the free slot or change [1]. */
static void test_update_rejects_missing_key_with_space_available(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[2];
	struct item one = { 10 };
	struct item two = { 20 };
	bool initialized;
	bool inserted;
	bool updated;

	initialized = item_map_init(&map, buckets, 1, entries, 2);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &one);
	assert(inserted);

	updated = item_map_update(&map, 2, &two);

	assert(!updated);
	assert(item_map_get_count(&map) == 1);
	assert(!item_map_contains(&map, 2));
	assert(entries[0].key == 1 && entries[0].value == &one);
}

/* Updating the tail of the full chain [4, 1] must keep both entries in place. */
static void test_update_preserves_full_chain_and_active_iterator(void) {
	item_map map;
	item_map_bucket buckets[3];
	item_map_entry entries[2];
	struct item shared = { 10 };
	struct item replacement = { 20 };
	item_map_iter iter;
	const item_map_entry* entry;
	bool initialized;
	bool inserted;
	bool updated;

	initialized = item_map_init(&map, buckets, 3, entries, 2);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &shared);
	assert(inserted);
	inserted = item_map_insert(&map, 4, &shared);
	assert(inserted);
	assert(item_map_is_full(&map));
	item_map_get_iter(&map, &iter);
	entry = item_map_iter_next(&iter);
	assert(entry == &entries[1] && entry->key == 4);

	updated = item_map_update(&map, 1, &replacement);

	assert(updated);
	assert(item_map_get_count(&map) == 2);
	assert(buckets[1] == &entries[1].node);
	assert(entries[1].node.next == &entries[0].node);
	assert(entry->value == &shared);
	entry = item_map_iter_next(&iter);
	assert(entry == &entries[0] && entry->key == 1);
	assert(entry->value == &replacement);
	entry = item_map_iter_next(&iter);
	assert(entry == NULL);
}

/* Replacing a pointer with NULL and back must keep the key present throughout. */
static void test_update_accepts_null_as_new_and_existing_value(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item item = { 10 };
	struct item* result = &item;
	bool initialized;
	bool inserted;
	bool updated;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);

	updated = item_map_update(&map, 1, NULL);
	assert(updated);
	found = item_map_find(&map, 1, &result);
	assert(found);
	assert(result == NULL);

	updated = item_map_update(&map, 1, &item);
	assert(updated);
	found = item_map_find(&map, 1, &result);
	assert(found);
	assert(result == &item);
}

/* Removing 1 from [4, 1] leaves [4] pointing to the same object. */
static void test_remove_preserves_other_key_for_shared_value(void) {
	item_map map;
	item_map_bucket buckets[3];
	item_map_entry entries[2];
	struct item item = { 10 };
	struct item* removed;
	struct item* result;
	bool initialized;
	bool inserted;
	bool success;
	bool found;

	initialized = item_map_init(&map, buckets, 3, entries, 2);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);
	inserted = item_map_insert(&map, 4, &item);
	assert(inserted);

	success = item_map_remove(&map, 1, &removed);

	assert(success);
	assert(removed == &item);
	assert(!item_map_contains(&map, 1));
	found = item_map_find(&map, 4, &result);
	assert(found);
	assert(result == &item);
	assert(item_map_get_count(&map) == 1);
	assert(!item_map_is_full(&map));
}

/* A missing key in the same bucket leaves [1] and the output unchanged. */
static void test_remove_missing_key_preserves_output(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[1];
	struct item item = { 10 };
	struct item other = { 20 };
	struct item* removed = &other;
	struct item* result;
	bool initialized;
	bool inserted;
	bool success;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &item);
	assert(inserted);

	success = item_map_remove(&map, 2, &removed);

	assert(!success);
	assert(removed == &other);
	found = item_map_find(&map, 1, &result);
	assert(found);
	assert(result == &item);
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
	struct item* result;
	bool initialized;
	bool inserted;
	bool success;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 3);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &first);
	assert(inserted);
	inserted = item_map_insert(&map, 2, &second);
	assert(inserted);
	inserted = item_map_insert(&map, 3, &third);
	assert(inserted);
	success = item_map_remove(&map, 2, &removed);
	assert(success);
	assert(removed == &second);
	success = item_map_remove(&map, 1, &removed);
	assert(success);
	assert(removed == &first);

	inserted = item_map_insert(&map, 4, &first);
	assert(inserted);
	inserted = item_map_insert(&map, 5, &second);

	assert(inserted);
	assert(item_map_is_full(&map));
	found = item_map_find(&map, 3, &result);
	assert(found);
	assert(result == &third);
	found = item_map_find(&map, 4, &result);
	assert(found);
	assert(result == &first);
	found = item_map_find(&map, 5, &result);
	assert(found);
	assert(result == &second);
}

/* Clearing [1] with one removed slot must allow a fresh chain [4, 3]. */
static void test_clear_restores_all_slots_after_removal(void) {
	item_map map;
	item_map_bucket buckets[1];
	item_map_entry entries[2];
	struct item first = { 10 };
	struct item second = { 20 };
	struct item* removed;
	struct item* result;
	bool initialized;
	bool inserted;
	bool success;
	bool found;

	initialized = item_map_init(&map, buckets, 1, entries, 2);
	assert(initialized);
	inserted = item_map_insert(&map, 1, &first);
	assert(inserted);
	inserted = item_map_insert(&map, 2, &second);
	assert(inserted);
	success = item_map_remove(&map, 2, &removed);
	assert(success);
	assert(removed == &second);

	item_map_clear(&map);

	assert(item_map_is_empty(&map));
	assert(!item_map_contains(&map, 1));
	assert(buckets[0] == NULL);
	inserted = item_map_insert(&map, 3, &first);
	assert(inserted);
	inserted = item_map_insert(&map, 4, &second);
	assert(inserted);
	found = item_map_find(&map, 3, &result);
	assert(found);
	assert(result == &first);
	found = item_map_find(&map, 4, &result);
	assert(found);
	assert(result == &second);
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
	bool success;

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
	success = item_map_remove(&map, entry->key, &removed);
	assert(success);
	assert(removed == &three);

	entry = item_map_iter_next(&iter);
	assert(entry != NULL && entry->key == 1 && entry->value == &one);
	entry = item_map_iter_next(&iter);
	assert(entry == NULL);
}

#define LWC_TEMPLATE LWC_HASHMAP(count_map, int, LWC_KEY_STR(key))
#include <lwc/template.h>

/* An equal string in a different buffer updates the count without replacing the key pointer. */
static void test_update_preserves_original_string_key(void) {
	count_map map;
	count_map_bucket buckets[1];
	count_map_entry entries[1];
	char original[] = "apple";
	char equivalent[] = "apple";
	bool initialized;
	bool inserted;
	bool updated;

	initialized = count_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = count_map_insert(&map, original, 4);
	assert(inserted);

	updated = count_map_update(&map, equivalent, 0);

	assert(updated);
	assert(entries[0].key == original);
	assert(entries[0].value == 0);
}

/* A zero count is present until its key is removed without requesting the value. */
static void test_remove_discards_zero_count_and_releases_slot(void) {
	count_map map;
	count_map_bucket buckets[1];
	count_map_entry entries[1];
	int count = 7;
	bool initialized;
	bool inserted;
	bool found;
	bool removed;

	initialized = count_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = count_map_insert(&map, "apple", 0);
	assert(inserted);
	assert(count_map_contains(&map, "apple"));
	found = count_map_find(&map, "apple", &count);
	assert(found);
	assert(count == 0);

	removed = count_map_remove(&map, "apple", NULL);

	assert(removed);
	assert(!count_map_contains(&map, "apple"));
	inserted = count_map_insert(&map, "pear", 4);
	assert(inserted);
	assert(entries[0].value == 4);
}

#define LWC_TEMPLATE LWC_HASHMAP(name_map, void*, LWC_KEY_STR(name))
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
	void* result;
	bool initialized;
	bool inserted;
	bool found;

	initialized = name_map_init(&map, buckets, 1, entries, 2);
	assert(initialized);
	inserted = name_map_insert(&map, original, &value);
	assert(inserted);

	inserted = name_map_insert(&map, duplicate, &other);

	assert(!inserted);
	assert(entries[0].name == original);
	found = name_map_find(&map, duplicate, &result);
	assert(found);
	assert(result == &value);
	assert(!name_map_contains(&map, "Cat"));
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
	int result;
	int removed_value = 0;
	bool initialized;
	bool inserted;
	bool found;
	bool removed;

	initialized = point_map_init(&map, buckets, 2, entries, 1);
	assert(initialized);
	inserted = point_map_insert(&map, key, 10);
	assert(inserted);

	key.y = 3;

	assert(!point_map_contains(&map, key));
	assert(point_map_contains(&map, original));
	found = point_map_find(&map, original, &result);
	assert(found);
	assert(result == 10);

	removed = point_map_remove(&map, original, &removed_value);

	assert(removed);
	assert(removed_value == 10);
	assert(!point_map_contains(&map, original));
}

#define LWC_TEMPLATE LWC_HASHMAP(position_map, struct point, LWC_KEY_UINT(id))
#include <lwc/template.h>

/* Replacing (1, 2) with (3, 4) must copy both coordinates independently of the source. */
static void test_update_copies_struct_value(void) {
	position_map map;
	position_map_bucket buckets[1];
	position_map_entry entries[1];
	struct point original = { 1, 2 };
	struct point replacement = { 3, 4 };
	bool initialized;
	bool inserted;
	bool updated;

	initialized = position_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = position_map_insert(&map, 7, original);
	assert(inserted);

	updated = position_map_update(&map, 7, replacement);
	replacement.x = 9;

	assert(updated);
	assert(entries[0].value.x == 3 && entries[0].value.y == 4);
}

/* Editing the source and lookup result must leave the stored point (1, 2) intact. */
static void test_struct_value_is_copied_on_insert_find_and_remove(void) {
	position_map map;
	position_map_bucket buckets[1];
	position_map_entry entries[1];
	struct point source = { 1, 2 };
	struct point result;
	struct point removed_value;
	bool initialized;
	bool inserted;
	bool found;
	bool removed;

	initialized = position_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = position_map_insert(&map, 7, source);
	assert(inserted);
	source.x = 9;

	found = position_map_find(&map, 7, &result);
	assert(found);
	assert(result.x == 1 && result.y == 2);
	result.y = 8;

	removed = position_map_remove(&map, 7, &removed_value);

	assert(removed);
	assert(removed_value.x == 1 && removed_value.y == 2);
	assert(position_map_is_empty(&map));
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
	test_contains_distinguishes_null_value_from_missing_key_in_chain();
	test_find_succeeds_for_stored_null();
	test_find_missing_key_preserves_output();
	test_find_rejects_null_output();
	test_remove_succeeds_for_stored_null();
	test_insert_rejects_duplicate_at_tail_of_chain();
	test_insert_stops_at_entry_capacity();
	test_update_rejects_missing_key_with_space_available();
	test_update_preserves_full_chain_and_active_iterator();
	test_update_accepts_null_as_new_and_existing_value();
	test_remove_preserves_other_key_for_shared_value();
	test_remove_missing_key_preserves_output();
	test_insert_reuses_multiple_removed_slots();
	test_clear_restores_all_slots_after_removal();
	test_iter_next_visits_pairs_after_removing_current_entry();
	test_update_preserves_original_string_key();
	test_remove_discards_zero_count_and_releases_slot();
	test_string_keys_compare_contents_and_preserve_original_pointer();
	test_custom_struct_key_is_copied_and_compared_by_value();
	test_update_copies_struct_value();
	test_struct_value_is_copied_on_insert_find_and_remove();

	return 0;
}
