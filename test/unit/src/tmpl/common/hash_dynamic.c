/**
 * @file
 * @brief Checks automatic rehashing, storage ownership and allocation failures.
 */
#include <lwc/allocator.h>
#include <lwc/hashmap.h>
#include <lwc/hashset.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

struct item {
	unsigned int id;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET_DYNAMIC(item_set, struct item, node, LWC_KEY_UINT(id))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHMAP_DYNAMIC(int_map, int, LWC_KEY_UINT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHMAP_DYNAMIC(name_map, const int*, LWC_KEY_STR(name))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHSET(fixed_set, struct item, node, LWC_KEY_UINT(id))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHMAP(fixed_map, int, LWC_KEY_UINT(key))
#include <lwc/template.h>

static size_t requests;
static size_t fail_request;
static size_t releases;

static void* allocate(size_t size) {
	requests++;
	if(requests == fail_request)
		return NULL;

	return malloc(size);
}

static void deallocate(void* ptr) {
	assert(ptr != NULL);
	releases++;
	free(ptr);
}

/* Fixed tables still accept caller storage, with independent bucket and entry counts. */
static void test_fixed_tables_keep_their_storage_contract(void) {
	fixed_set set;
	struct lwc_hashset_node* set_buckets[2];
	fixed_map map;
	fixed_map_bucket buckets[3];
	fixed_map_entry entries[1];
	size_t before = requests;
	bool success;

	success = fixed_set_init(&set, set_buckets, 2);
	assert(success);
	success = fixed_map_init(&map, buckets, 3, entries, 1);

	assert(success);
	assert(fixed_set_get_bucket_count(&set) == 2);
	assert(fixed_map_get_bucket_count(&map) == 3);
	assert(fixed_map_get_capacity(&map) == 1);
	assert(requests == before);
	assert(sizeof(set) == sizeof(item_set));
	assert(sizeof(map) == sizeof(int_map));
}

/* Zero buckets cannot hold a table and must not request any memory. */
static void test_set_init_rejects_zero_buckets(void) {
	item_set set = LWC_HASHSET_TMPL_INITIALIZER;
	size_t before = requests;
	bool initialized;

	initialized = item_set_init(&set, 0);

	assert(!initialized);
	assert(requests == before);
	assert(set.table.buckets == NULL);
}

/* An overflowing bucket array must fail before the allocator sees a wrapped size. */
static void test_set_init_rejects_bucket_size_overflow(void) {
	item_set set = LWC_HASHSET_TMPL_INITIALIZER;
	size_t before = requests;
	bool initialized;

	initialized = item_set_init(&set, SIZE_MAX / sizeof(*set.table.buckets) + 1);

	assert(!initialized);
	assert(requests == before);
	assert(set.table.buckets == NULL);
}

/* A set with no buckets rejects insertion before computing a bucket index. */
static void test_set_rejects_insert_before_init(void) {
	item_set set = LWC_HASHSET_TMPL_INITIALIZER;
	struct item one = { .id = 1 };
	bool inserted;

	inserted = item_set_insert(&set, &one);

	assert(!inserted);
	assert(one.node.prev_next == NULL);
	assert(item_set_is_empty(&set));
}

/* A duplicate in [1] must preserve the original item and avoid rehashing. */
static void test_set_duplicate_skips_growth(void) {
	item_set set;
	struct item one = { .id = 1 };
	struct item other = { .id = 1 };
	size_t before;
	bool success;

	success = item_set_init(&set, 1);
	assert(success);
	success = item_set_insert(&set, &one);
	assert(success);
	before = requests;

	success = item_set_insert(&set, &other);

	assert(!success);
	assert(requests == before);
	assert(item_set_get_bucket_count(&set) == 1);
	assert(item_set_find(&set, 1) == &one);
	assert(other.node.prev_next == NULL);
	item_set_fini(&set);
}

/* Doubling three buckets splits [7, 4, 1] into [7, 1] and [4], then prepends 10 to [4]. */
static void test_set_growth_splits_chains_and_repairs_links(void) {
	item_set set;
	struct item one = { .id = 1 };
	struct item four = { .id = 4 };
	struct item seven = { .id = 7 };
	struct item ten = { .id = 10 };
	bool success;

	success = item_set_init(&set, 3);
	assert(success);
	success = item_set_insert(&set, &one);
	assert(success);
	success = item_set_insert(&set, &four);
	assert(success);
	success = item_set_insert(&set, &seven);
	assert(success);
	assert(item_set_get_bucket_count(&set) == 3);

	success = item_set_insert(&set, &ten);

	assert(success);
	assert(item_set_get_bucket_count(&set) == 6);
	assert(item_set_get_count(&set) == 4);
	assert(set.table.buckets[1] == &seven.node);
	assert(seven.node.prev_next == &set.table.buckets[1]);
	assert(seven.node.next == &one.node);
	assert(one.node.prev_next == &seven.node.next);
	assert(one.node.next == NULL);
	assert(set.table.buckets[4] == &ten.node);
	assert(ten.node.next == &four.node);
	assert(four.node.prev_next == &ten.node.next);
	assert(four.node.next == NULL);
	assert(item_set_find(&set, 1) == &one);
	assert(item_set_find(&set, 4) == &four);
	assert(item_set_find(&set, 7) == &seven);
	assert(item_set_find(&set, 10) == &ten);
	item_set_fini(&set);
}

/* A failed rehash of [1] keeps the original bucket and leaves 2 unlinked. */
static void test_set_growth_failure_preserves_both_nodes(void) {
	item_set set;
	struct item one = { .id = 1 };
	struct item two = { .id = 2 };
	struct lwc_hashset_node** buckets;
	size_t before = releases;
	bool success;

	success = item_set_init(&set, 1);
	assert(success);
	success = item_set_insert(&set, &one);
	assert(success);
	buckets = set.table.buckets;

	fail_request = requests + 1;
	success = item_set_insert(&set, &two);

	assert(!success);
	assert(releases == before);
	assert(set.table.buckets == buckets);
	assert(item_set_get_count(&set) == 1);
	assert(item_set_get_bucket_count(&set) == 1);
	assert(buckets[0] == &one.node);
	assert(one.node.prev_next == buckets);
	assert(one.node.next == NULL);
	assert(two.node.prev_next == NULL);
	assert(two.node.next == NULL);
	item_set_fini(&set);
}

/* After growth, remove the head of [2, 0] during traversal and continue to 0. */
static void test_set_remove_during_iteration_keeps_buckets(void) {
	item_set set;
	struct item zero = { .id = 0 };
	struct item two = { .id = 2 };
	item_set_iter iter;
	struct item* current;
	struct lwc_hashset_node** buckets;
	bool success;

	success = item_set_init(&set, 1);
	assert(success);
	success = item_set_insert(&set, &zero);
	assert(success);
	success = item_set_insert(&set, &two);
	assert(success);
	buckets = set.table.buckets;
	item_set_get_iter(&set, &iter);
	current = item_set_iter_next(&iter);
	assert(current == &two);

	item_set_remove(&set, current);

	current = item_set_iter_next(&iter);
	assert(current == &zero);
	assert(zero.node.prev_next == buckets);
	assert(set.table.buckets == buckets);
	assert(item_set_get_bucket_count(&set) == 2);
	item_set_fini(&set);
}

/* Clearing [1] reuses the bucket array and finalizing twice releases it just once. */
static void test_set_clear_and_fini_own_only_buckets(void) {
	item_set set;
	struct item one = { .id = 1 };
	struct lwc_hashset_node** buckets;
	size_t before = releases;
	bool success;

	success = item_set_init(&set, 1);
	assert(success);
	success = item_set_insert(&set, &one);
	assert(success);
	buckets = set.table.buckets;

	item_set_clear(&set);

	assert(set.table.buckets == buckets);
	assert(item_set_is_empty(&set));
	assert(releases == before);
	success = item_set_insert(&set, &one);
	assert(success);
	item_set_fini(&set);
	item_set_fini(&set);
	assert(releases == before + 1);
	assert(set.table.buckets == NULL);
	assert(set.table.bucket_count == 0);
	assert(set.table.count == 0);
	assert(one.id == 1);
}

/* Exercise the doubling guard without allocating a table larger than the address space. */
static void test_bucket_count_overflow_stops_growth(void) {
	item_set set = LWC_HASHSET_TMPL_INITIALIZER;
	size_t before = requests;
	bool grown;

	set.table.bucket_count = SIZE_MAX / 2 + 1;

	grown = item_set_grow(&set);

	assert(!grown);
	assert(requests == before);
}

/* An entry array can overflow even when the bucket array fits. */
static void test_map_init_validates_both_sizes_before_allocation(void) {
	int_map map = LWC_HASHMAP_TMPL_INITIALIZER;
	size_t before = requests;
	bool initialized;

	initialized = int_map_init(&map, SIZE_MAX / sizeof(int_map_entry) + 1);

	assert(!initialized);
	assert(requests == before);
	assert(map.entries == NULL);
	assert(map.table.buckets == NULL);
}

/* If the second allocation fails, release the temporary buckets and leave the map empty. */
static void test_map_init_releases_buckets_on_entry_failure(void) {
	int_map map = LWC_HASHMAP_TMPL_INITIALIZER;
	size_t before = releases;
	bool initialized;

	fail_request = requests + 2;
	initialized = int_map_init(&map, 2);

	assert(!initialized);
	assert(releases == before + 1);
	assert(map.entries == NULL);
	assert(map.capacity == 0);
	assert(map.table.buckets == NULL);
	assert(map.table.bucket_count == 0);
}

/* A finalized map rejects insertion without indexing a missing bucket array. */
static void test_map_rejects_insert_after_fini(void) {
	int_map map;
	bool success;

	success = int_map_init(&map, 1);
	assert(success);
	int_map_fini(&map);

	success = int_map_insert(&map, 1, 10);

	assert(!success);
	assert(int_map_is_empty(&map));
}

/* A duplicate cannot replace 10 with 20 or expand a full map. */
static void test_map_duplicate_preserves_value_without_growth(void) {
	int_map map;
	size_t before;
	bool success;

	success = int_map_init(&map, 1);
	assert(success);
	success = int_map_insert(&map, 1, 10);
	assert(success);
	before = requests;

	success = int_map_insert(&map, 1, 20);

	assert(!success);
	assert(requests == before);
	assert(int_map_get_capacity(&map) == 1);
	assert(map.entries[0].value == 10);
	int_map_fini(&map);
}

/* Splitting [7, 4, 1] gives [7, 1] and [10, 4] with links into the new arrays. */
static void test_map_growth_preserves_order_and_values(void) {
	int_map map;
	int_map_iter iter;
	const int_map_entry* entry;
	int value;
	bool success;

	success = int_map_init(&map, 3);
	assert(success);
	success = int_map_insert(&map, 1, 10);
	assert(success);
	success = int_map_insert(&map, 4, 40);
	assert(success);
	success = int_map_insert(&map, 7, 70);
	assert(success);
	assert(int_map_is_full(&map));

	success = int_map_insert(&map, 10, 100);

	assert(success);
	assert(int_map_get_count(&map) == 4);
	assert(int_map_get_capacity(&map) == 6);
	assert(int_map_get_bucket_count(&map) == 6);
	assert(!int_map_is_full(&map));
	assert(map.free_head == NULL);
	int_map_get_iter(&map, &iter);
	entry = int_map_iter_next(&iter);
	assert(entry != NULL);
	assert(entry->key == 7 && entry->value == 70);
	entry = int_map_iter_next(&iter);
	assert(entry != NULL);
	assert(entry->key == 1 && entry->value == 10);
	entry = int_map_iter_next(&iter);
	assert(entry != NULL);
	assert(entry->key == 10 && entry->value == 100);
	entry = int_map_iter_next(&iter);
	assert(entry != NULL);
	assert(entry->key == 4 && entry->value == 40);
	success = int_map_find(&map, 10, &value);
	assert(success);
	assert(value == 100);
	int_map_fini(&map);
}

/* Failing the new entry allocation preserves [1] and the active iterator. */
static void test_map_growth_failure_releases_only_new_buckets(void) {
	int_map map;
	int_map_bucket* buckets;
	int_map_entry* entries;
	int_map_iter iter;
	const int_map_entry* entry;
	size_t before = releases;
	bool success;

	success = int_map_init(&map, 1);
	assert(success);
	success = int_map_insert(&map, 1, 10);
	assert(success);
	buckets = map.table.buckets;
	entries = map.entries;
	int_map_get_iter(&map, &iter);

	fail_request = requests + 2;
	success = int_map_insert(&map, 2, 20);

	assert(!success);
	assert(releases == before + 1);
	assert(map.entries == entries);
	assert(map.table.buckets == buckets);
	assert(map.capacity == 1);
	assert(map.table.bucket_count == 1);
	assert(map.table.count == 1);
	entry = int_map_iter_next(&iter);
	assert(entry == entries);
	assert(entry->key == 1);
	assert(entry->value == 10);
	assert(entry->node.prev_next == buckets);
	int_map_fini(&map);
}

/* Remove 0 from [2, 0], reuse the hole for 4, then grow again to add 1. */
static void test_map_reuses_hole_before_next_growth(void) {
	int_map map;
	size_t before;
	bool success;

	success = int_map_init(&map, 1);
	assert(success);
	success = int_map_insert(&map, 0, 10);
	assert(success);
	success = int_map_insert(&map, 2, 20);
	assert(success);
	before = requests;

	success = int_map_remove(&map, 0, NULL);
	assert(success);
	assert(int_map_get_capacity(&map) == 2);
	success = int_map_insert(&map, 4, 40);

	assert(success);
	assert(requests == before);
	assert(map.free_head == NULL);
	success = int_map_insert(&map, 1, 10);
	assert(success);
	assert(int_map_get_capacity(&map) == 4);
	assert(int_map_get_bucket_count(&map) == 4);
	assert(!int_map_contains(&map, 0));
	assert(int_map_contains(&map, 2));
	assert(int_map_contains(&map, 4));
	assert(int_map_contains(&map, 1));
	int_map_fini(&map);
}

/* Clearing a grown map retains both arrays. Finalization releases both exactly once. */
static void test_map_clear_retains_storage_until_fini(void) {
	int_map map;
	int_map_bucket* buckets;
	int_map_entry* entries;
	size_t before;
	bool success;

	success = int_map_init(&map, 1);
	assert(success);
	success = int_map_insert(&map, 1, 10);
	assert(success);
	success = int_map_insert(&map, 2, 20);
	assert(success);
	before = releases;
	buckets = map.table.buckets;
	entries = map.entries;

	int_map_clear(&map);

	assert(int_map_is_empty(&map));
	assert(int_map_get_capacity(&map) == 2);
	assert(int_map_get_bucket_count(&map) == 2);
	assert(map.entries == entries);
	assert(map.table.buckets == buckets);
	assert(releases == before);
	int_map_fini(&map);
	int_map_fini(&map);
	assert(releases == before + 2);
	assert(map.entries == NULL);
	assert(map.table.buckets == NULL);
	assert(map.capacity == 0);
}

/* Rehashing keeps string keys usable by content and preserves NULL and non-NULL values. */
static void test_map_growth_preserves_string_keys_and_pointer_values(void) {
	name_map map;
	char first[] = "one";
	char lookup[] = "one";
	const int number = 1;
	const int* value;
	bool success;

	success = name_map_init(&map, 1);
	assert(success);
	success = name_map_insert(&map, first, &number);
	assert(success);

	success = name_map_insert(&map, "two", NULL);

	assert(success);
	success = name_map_find(&map, lookup, &value);
	assert(success);
	assert(value == &number);
	success = name_map_find(&map, "two", &value);
	assert(success);
	assert(value == NULL);
	name_map_fini(&map);
}

int main(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_allocator custom = { allocate, deallocate };
	bool success;

	success = lwc_set_allocator(&custom);
	assert(success);

	test_fixed_tables_keep_their_storage_contract();
	test_set_init_rejects_zero_buckets();
	test_set_init_rejects_bucket_size_overflow();
	test_set_rejects_insert_before_init();
	test_set_duplicate_skips_growth();
	test_set_growth_splits_chains_and_repairs_links();
	test_set_growth_failure_preserves_both_nodes();
	test_set_remove_during_iteration_keeps_buckets();
	test_set_clear_and_fini_own_only_buckets();
	test_bucket_count_overflow_stops_growth();
	test_map_init_validates_both_sizes_before_allocation();
	test_map_init_releases_buckets_on_entry_failure();
	test_map_rejects_insert_after_fini();
	test_map_duplicate_preserves_value_without_growth();
	test_map_growth_preserves_order_and_values();
	test_map_growth_failure_releases_only_new_buckets();
	test_map_reuses_hole_before_next_growth();
	test_map_clear_retains_storage_until_fini();
	test_map_growth_preserves_string_keys_and_pointer_values();

	success = lwc_set_allocator(&original);
	assert(success);
	return 0;
}
