/**
 * @file
 * @brief Checks string identity, reference lifetimes and table allocations.
 */
/* Check the private hash, entry layout and overflow guards. */
#include "../../../src/lwc_strintern.c"

#include <lwc/allocator.h>
#include <lwc/strintern.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* The initializer alone supplies no buckets, so interning must fail safely. */
static void test_acquire_rejects_table_without_buckets(void) {
	static struct lwc_strintern table = LWC_STRINTERN_INITIALIZER;
	const char* value;

	value = lwc_strintern_acquire(&table, "a");

	assert(value == NULL);
	assert(table.buckets == NULL);
	assert(table.bucket_count == 0);
	assert(lwc_strintern_get_count(&table) == 0);
}

/* Initialization resets all three caller-provided trees and stores their array. */
static void test_init_creates_empty_table(void) {
	struct lwc_strintern table;
	struct lwc_avltree_node old = {0};
	struct lwc_avltree buckets[3] = { { &old, 1 }, { &old, 1 }, { &old, 1 } };
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 3);

	assert(initialized);
	assert(table.buckets == buckets);
	assert(table.bucket_count == 3);
	assert(buckets[0].root == NULL);
	assert(buckets[0].count == 0);
	assert(buckets[1].root == NULL);
	assert(buckets[1].count == 0);
	assert(buckets[2].root == NULL);
	assert(buckets[2].count == 0);
	assert(lwc_strintern_is_empty(&table));
	assert(lwc_strintern_get_count(&table) == 0);
}

/* A NULL array must leave the original one-bucket table unchanged. */
static void test_init_rejects_null_buckets(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);

	initialized = lwc_strintern_init(&table, NULL, 3);

	assert(!initialized);
	assert(table.buckets == buckets);
	assert(table.bucket_count == 1);
	assert(lwc_strintern_is_empty(&table));
}

/* A zero bucket count must leave the table and candidate array untouched. */
static void test_init_rejects_zero_buckets(void) {
	struct lwc_strintern table = LWC_STRINTERN_INITIALIZER;
	struct lwc_avltree_node old = {0};
	struct lwc_avltree buckets[1] = { { &old, 1 } };
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 0);

	assert(!initialized);
	assert(table.buckets == NULL);
	assert(table.bucket_count == 0);
	assert(lwc_strintern_is_empty(&table));
	assert(buckets[0].root == &old);
	assert(buckets[0].count == 1);
}

/* A complete block from an offset must preserve the original djb2 byte order. */
static void test_hash_reads_one_block_at_an_offset(void) {
	const char input[] = "#abcd";

	assert(hash_string(input + 1, 4) == UINT32_C(0x7c93ee4f));
}

/* Both a complete block and its trailing byte must treat high bytes as unsigned. */
static void test_hash_uses_unsigned_bytes_in_block_and_tail(void) {
	const char input[] = "\xff\x80" "Ak" "\xfe";

	assert(hash_string(input, 5) == UINT32_C(0x1a4cbc6e));
}

/* Two trailing bytes extend the hash of "abcd" without reading the suffix. */
static void test_hash_stops_after_two_trailing_bytes(void) {
	assert(hash_string("abcdefg", 6) == UINT32_C(0xf148cb7a));
}

/* "temperature" has 11 bytes. Its hash 0x572360b3 selects bucket 1 of 3.
 * Taking the remainder of the full key would incorrectly select bucket 0. */
static void test_key_packs_length_above_hash(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[3];
	struct lwc_strintern_entry* entry;
	const char* value;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 3);
	assert(initialized);

	value = lwc_strintern_acquire(&table, "temperature");

	assert(value != NULL);
	entry = (void*)buckets[1].root;
	assert(entry != NULL);
	assert(entry->key == UINT64_C(0x0000000b572360b3));
	lwc_strintern_release(&table, value);
}

/* "red" and "dog" occupy buckets 0 and 63. Releasing the last reference
 * to "red" empties only bucket 0 and leaves "dog" in bucket 63. */
static void test_release_updates_only_the_selected_bucket_and_total_count(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[64];
	const char* red;
	const char* dog;
	const char* again;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 64);
	assert(initialized);

	red = lwc_strintern_acquire(&table, "red");
	dog = lwc_strintern_acquire(&table, "dog");
	again = lwc_strintern_acquire(&table, "red");
	assert(red != NULL);
	assert(dog != NULL);
	assert(again == red);
	assert(table.buckets[0].count == 1);
	assert(table.buckets[63].count == 1);
	assert(lwc_strintern_get_count(&table) == 2);

	lwc_strintern_release(&table, again);

	assert(table.buckets[0].count == 1);
	assert(lwc_strintern_get_count(&table) == 2);

	lwc_strintern_release(&table, red);

	assert(table.buckets[0].root == NULL);
	assert(table.buckets[0].count == 0);
	assert(table.buckets[63].count == 1);
	assert(lwc_strintern_get_count(&table) == 1);
	assert(strcmp(dog, "dog") == 0);
	lwc_strintern_release(&table, dog);
	assert(lwc_strintern_is_empty(&table));
}

/* Inserting lengths 4, 3, 2, 5 into one bucket gives 3(2, 4(-, 5)).
 * Removing 2 rotates the tree to 4(3, 5) without moving the remaining strings. */
static void test_release_rebalances_strings_ordered_by_length(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	struct lwc_strintern_entry* root;
	struct lwc_strintern_entry* left;
	struct lwc_strintern_entry* right;
	const char* two;
	const char* three;
	const char* four;
	const char* five;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);

	four = lwc_strintern_acquire(&table, "team");
	three = lwc_strintern_acquire(&table, "may");
	two = lwc_strintern_acquire(&table, "be");
	five = lwc_strintern_acquire(&table, "clear");
	assert(two != NULL);
	assert(three != NULL);
	assert(four != NULL);
	assert(five != NULL);
	assert(buckets[0].count == 4);
	root = (void*)buckets[0].root;
	assert(root != NULL);
	assert((const char*)(root + 1) == three);

	lwc_strintern_release(&table, two);

	assert(lwc_strintern_get_count(&table) == 3);
	root = (void*)buckets[0].root;
	assert(root != NULL);
	assert((const char*)(root + 1) == four);
	assert(root->node.balance == 0);
	left = (void*)root->node.left;
	right = (void*)root->node.right;
	assert(left != NULL);
	assert(right != NULL);
	assert((const char*)(left + 1) == three);
	assert((const char*)(right + 1) == five);
	lwc_strintern_clear(&table);
}

/* Changing the input buffer must leave the table's copy intact. */
static void test_acquire_copies_input(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	char input[] = "cat";
	const char* value;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);

	value = lwc_strintern_acquire(&table, input);
	input[0] = 'b';

	assert(value != NULL);
	assert(value != input);
	assert(strcmp(value, "cat") == 0);
	lwc_strintern_release(&table, value);
}

/* An empty string has a terminator and counts as one distinct string. */
static void test_acquire_accepts_empty_string(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	const char* value;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);

	value = lwc_strintern_acquire(&table, "");

	assert(value != NULL);
	assert(value[0] == '\0');
	assert(lwc_strintern_get_count(&table) == 1);
	lwc_strintern_release(&table, value);
}

/* A 256-byte input must retain every byte and the following terminator. */
static void test_acquire_preserves_strings_longer_than_255_bytes(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	char input[257];
	const char* value;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);

	memset(input, 'a', 256);
	input[256] = '\0';

	value = lwc_strintern_acquire(&table, input);

	assert(value != NULL);
	assert(memcmp(value, input, 257) == 0);
	lwc_strintern_release(&table, value);
}

/* A NULL input must not add an entry. */
static void test_acquire_rejects_null(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	const char* value;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);

	value = lwc_strintern_acquire(&table, NULL);

	assert(value == NULL);
	assert(lwc_strintern_is_empty(&table));
}

/* Releasing NULL leaves the only live reference intact. */
static void test_release_ignores_null(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	const char* value;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);

	value = lwc_strintern_acquire(&table, "cat");
	assert(value != NULL);

	lwc_strintern_release(&table, NULL);

	assert(lwc_strintern_get_count(&table) == 1);
	assert(strcmp(value, "cat") == 0);
	lwc_strintern_release(&table, value);
}

/* Removing "Cat" from [Cat, cat, cats] keeps both "cat" and "cats" distinct. */
static void test_acquire_distinguishes_case_and_prefixes(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[3];
	const char* lower;
	const char* upper;
	const char* plural;
	const char* again;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 3);
	assert(initialized);

	lower = lwc_strintern_acquire(&table, "cat");
	upper = lwc_strintern_acquire(&table, "Cat");
	plural = lwc_strintern_acquire(&table, "cats");
	assert(lower != NULL);
	assert(upper != NULL);
	assert(plural != NULL);
	assert(lwc_strintern_get_count(&table) == 3);

	lwc_strintern_release(&table, upper);
	again = lwc_strintern_acquire(&table, "cat");

	assert(again == lower);
	assert(strcmp(plural, "cats") == 0);
	assert(lwc_strintern_get_count(&table) == 2);
	lwc_strintern_release(&table, lower);
	lwc_strintern_release(&table, again);
	lwc_strintern_release(&table, plural);
	assert(lwc_strintern_is_empty(&table));
}

/* "Ab", "BA" and "C " all have key 0x0000000200597308 in bucket 8.
 * Removing root "BA" leaves "C " as root with "Ab" on its left. */
static void test_equal_keys_compare_bytes_and_remove_independently(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[16];
	const char* middle;
	const char* lower;
	const char* upper;
	const char* lower_again;
	const char* upper_again;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 16);
	assert(initialized);

	middle = lwc_strintern_acquire(&table, "BA");
	lower = lwc_strintern_acquire(&table, "Ab");
	upper = lwc_strintern_acquire(&table, "C ");
	assert(middle != NULL);
	assert(lower != NULL);
	assert(upper != NULL);
	assert(table.buckets[8].count == 3);
	assert(lwc_strintern_get_count(&table) == 3);

	lwc_strintern_release(&table, middle);
	lower_again = lwc_strintern_acquire(&table, "Ab");
	upper_again = lwc_strintern_acquire(&table, "C ");

	assert(lower_again == lower);
	assert(upper_again == upper);
	assert(strcmp(lower, "Ab") == 0);
	assert(strcmp(upper, "C ") == 0);
	assert(lwc_strintern_get_count(&table) == 2);
	lwc_strintern_release(&table, lower);
	lwc_strintern_release(&table, lower_again);
	lwc_strintern_release(&table, upper);
	lwc_strintern_release(&table, upper_again);
	assert(lwc_strintern_is_empty(&table));
}

/* Clearing one table must leave the other table's copy of "cat" alive. */
static void test_equal_strings_in_separate_tables_are_independent(void) {
	struct lwc_strintern first;
	struct lwc_strintern second;
	struct lwc_avltree first_buckets[1];
	struct lwc_avltree second_buckets[3];
	const char* a;
	const char* b;
	bool initialized;

	initialized = lwc_strintern_init(&first, first_buckets, 1);
	assert(initialized);
	initialized = lwc_strintern_init(&second, second_buckets, 3);
	assert(initialized);

	a = lwc_strintern_acquire(&first, "cat");
	b = lwc_strintern_acquire(&second, "cat");

	assert(a != NULL);
	assert(b != NULL);
	assert(a != b);
	assert(first_buckets[0].count == 1);
	assert(second_buckets[2].count == 1);

	lwc_strintern_clear(&first);

	assert(first_buckets[0].count == 0);
	assert(second_buckets[2].count == 1);
	assert(lwc_strintern_get_count(&second) == 1);
	assert(strcmp(b, "cat") == 0);
	lwc_strintern_release(&second, b);
}

static size_t allocation_count;
static size_t release_count;
static bool fail_allocations;

static void* count_allocate(size_t size) {
	allocation_count++;
	if(fail_allocations)
		return NULL;

	return malloc(size);
}

static void count_release(void* ptr) {
	release_count++;
	free(ptr);
}

static const struct lwc_allocator counting_allocator = { count_allocate, count_release };

/* Acquiring the same string twice uses one block until both references are released. */
static void test_equal_strings_share_one_allocation_until_last_release(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_strintern table;
	struct lwc_avltree buckets[3];
	char input[] = "cat";
	const char* first;
	const char* second;
	bool success;

	allocation_count = 0;
	release_count = 0;
	success = lwc_set_allocator(&counting_allocator);
	assert(success);

	success = lwc_strintern_init(&table, buckets, 3);
	assert(success);
	assert(allocation_count == 0);

	first = lwc_strintern_acquire(&table, input);
	second = lwc_strintern_acquire(&table, "cat");

	assert(first != NULL);
	assert(second == first);
	assert(lwc_strintern_get_count(&table) == 1);
	assert(allocation_count == 1);

	lwc_strintern_release(&table, first);

	assert(release_count == 0);
	assert(strcmp(second, "cat") == 0);
	assert(!lwc_strintern_is_empty(&table));

	lwc_strintern_release(&table, second);

	assert(release_count == 1);
	assert(lwc_strintern_is_empty(&table));
	success = lwc_set_allocator(&original);
	assert(success);
}

/* With allocation disabled, "dog" fails and "cat" still shares its live block. */
static void test_allocation_failure_preserves_existing_strings(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	const char* first;
	const char* missing;
	const char* again;
	bool success;

	success = lwc_strintern_init(&table, buckets, 1);
	assert(success);

	allocation_count = 0;
	success = lwc_set_allocator(&counting_allocator);
	assert(success);
	first = lwc_strintern_acquire(&table, "cat");
	assert(first != NULL);

	fail_allocations = true;
	missing = lwc_strintern_acquire(&table, "dog");
	again = lwc_strintern_acquire(&table, "cat");
	fail_allocations = false;

	assert(missing == NULL);
	assert(again == first);
	assert(allocation_count == 2);
	assert(lwc_strintern_get_count(&table) == 1);
	lwc_strintern_release(&table, first);
	lwc_strintern_release(&table, again);
	success = lwc_set_allocator(&original);
	assert(success);
}

/* "a", "b" and "c" occupy buckets 0, 1 and 2. Clear skips the two empty
 * buckets and frees "a" just once despite two references. */
static void test_clear_frees_distinct_strings_once_and_allows_reuse(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_strintern table;
	struct lwc_avltree buckets[5];
	const char* a;
	const char* b;
	const char* c;
	const char* again;
	bool success;

	success = lwc_strintern_init(&table, buckets, 5);
	assert(success);

	release_count = 0;
	success = lwc_set_allocator(&counting_allocator);
	assert(success);
	a = lwc_strintern_acquire(&table, "a");
	b = lwc_strintern_acquire(&table, "b");
	c = lwc_strintern_acquire(&table, "c");
	again = lwc_strintern_acquire(&table, "a");
	assert(a != NULL);
	assert(b != NULL);
	assert(c != NULL);
	assert(again == a);

	lwc_strintern_clear(&table);

	assert(release_count == 3);
	assert(table.buckets == buckets);
	assert(table.bucket_count == 5);
	assert(buckets[0].root == NULL);
	assert(buckets[1].root == NULL);
	assert(buckets[2].root == NULL);
	assert(buckets[0].count == 0);
	assert(buckets[1].count == 0);
	assert(buckets[2].count == 0);
	assert(lwc_strintern_is_empty(&table));

	a = lwc_strintern_acquire(&table, "a");

	assert(a != NULL);
	assert(strcmp(a, "a") == 0);
	assert(buckets[0].count == 1);
	lwc_strintern_release(&table, a);
	assert(release_count == 4);
	success = lwc_set_allocator(&original);
	assert(success);
}

/* Simulate the last representable reference count and reject another reference. */
static void test_acquire_prevents_reference_count_wraparound(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	struct lwc_strintern_entry* entry;
	const char* first;
	const char* again;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);

	first = lwc_strintern_acquire(&table, "cat");
	assert(first != NULL);
	entry = (void*)buckets[0].root;
	assert(entry != NULL);
	entry->ref_count = SIZE_MAX;

	again = lwc_strintern_acquire(&table, "cat");

	assert(again == NULL);
	assert(entry->ref_count == SIZE_MAX);
	assert(lwc_strintern_get_count(&table) == 1);
	lwc_strintern_clear(&table);
}

/* Reject the first length that overflows the key or the allocation size. */
static void test_acquire_rejects_excessive_length_before_allocation(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
#if SIZE_MAX > UINT32_MAX
	size_t length = (size_t)UINT32_MAX + 1;
#else
	size_t length = SIZE_MAX - sizeof(struct lwc_strintern_entry);
#endif
	const char* value;
	bool success;

	success = lwc_strintern_init(&table, buckets, 1);
	assert(success);

	success = lwc_set_allocator(&counting_allocator);
	assert(success);
	allocation_count = 0;
	fail_allocations = true;

	value = acquire_sized(&table, "", length);

	assert(value == NULL);
	assert(allocation_count == 0);
	assert(lwc_strintern_is_empty(&table));
	fail_allocations = false;
	success = lwc_set_allocator(&original);
	assert(success);
}

int main(void) {
	test_acquire_rejects_table_without_buckets();
	test_init_creates_empty_table();
	test_init_rejects_null_buckets();
	test_init_rejects_zero_buckets();
	test_hash_reads_one_block_at_an_offset();
	test_hash_uses_unsigned_bytes_in_block_and_tail();
	test_hash_stops_after_two_trailing_bytes();
	test_key_packs_length_above_hash();
	test_release_updates_only_the_selected_bucket_and_total_count();
	test_release_rebalances_strings_ordered_by_length();
	test_acquire_copies_input();
	test_acquire_accepts_empty_string();
	test_acquire_preserves_strings_longer_than_255_bytes();
	test_acquire_rejects_null();
	test_release_ignores_null();
	test_acquire_distinguishes_case_and_prefixes();
	test_equal_keys_compare_bytes_and_remove_independently();
	test_equal_strings_in_separate_tables_are_independent();
	test_equal_strings_share_one_allocation_until_last_release();
	test_allocation_failure_preserves_existing_strings();
	test_clear_frees_distinct_strings_once_and_allows_reuse();
	test_acquire_prevents_reference_count_wraparound();
	test_acquire_rejects_excessive_length_before_allocation();
	return 0;
}
