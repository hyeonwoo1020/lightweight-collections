/**
 * @file
 * @brief Checks string identity, reference lifetimes and pool allocations.
 */
/* Check the private hash, entry layout and overflow guards. */
#include "../../../src/stringpool.c"

#include <lwc/allocator.h>
#include <lwc/stringpool.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* The initializer alone supplies no buckets, so interning must fail safely. */
static void test_intern_rejects_pool_without_buckets(void) {
	static struct lwc_stringpool pool = LWC_STRINGPOOL_INITIALIZER;
	const char* value;

	value = lwc_stringpool_intern(&pool, "a");

	assert(value == NULL);
	assert(pool.buckets == NULL);
	assert(pool.bucket_count == 0);
	assert(lwc_stringpool_get_count(&pool) == 0);
}

/* Initialization resets all three caller-provided trees and stores their array. */
static void test_init_creates_empty_pool(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree_node old = {0};
	struct lwc_avltree buckets[3] = { { &old, 1 }, { &old, 1 }, { &old, 1 } };
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 3);

	assert(initialized);
	assert(pool.buckets == buckets);
	assert(pool.bucket_count == 3);
	assert(buckets[0].root == NULL);
	assert(buckets[0].count == 0);
	assert(buckets[1].root == NULL);
	assert(buckets[1].count == 0);
	assert(buckets[2].root == NULL);
	assert(buckets[2].count == 0);
	assert(lwc_stringpool_is_empty(&pool));
	assert(lwc_stringpool_get_count(&pool) == 0);
}

/* A NULL array must leave the original one-bucket pool unchanged. */
static void test_init_rejects_null_buckets(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 1);
	assert(initialized);

	initialized = lwc_stringpool_init(&pool, NULL, 3);

	assert(!initialized);
	assert(pool.buckets == buckets);
	assert(pool.bucket_count == 1);
	assert(lwc_stringpool_is_empty(&pool));
}

/* A zero bucket count must leave the pool and candidate array untouched. */
static void test_init_rejects_zero_buckets(void) {
	struct lwc_stringpool pool = LWC_STRINGPOOL_INITIALIZER;
	struct lwc_avltree_node old = {0};
	struct lwc_avltree buckets[1] = { { &old, 1 } };
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 0);

	assert(!initialized);
	assert(pool.buckets == NULL);
	assert(pool.bucket_count == 0);
	assert(lwc_stringpool_is_empty(&pool));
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
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[3];
	struct lwc_stringpool_entry* entry;
	const char* value;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 3);
	assert(initialized);

	value = lwc_stringpool_intern(&pool, "temperature");

	assert(value != NULL);
	entry = (void*)buckets[1].root;
	assert(entry != NULL);
	assert(entry->key == UINT64_C(0x0000000b572360b3));
	lwc_stringpool_release(&pool, value);
}

/* "red" and "dog" occupy buckets 0 and 63. Releasing the last reference
 * to "red" empties only bucket 0 and leaves "dog" in bucket 63. */
static void test_release_updates_only_the_selected_bucket_and_total_count(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[64];
	const char* red;
	const char* dog;
	const char* again;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 64);
	assert(initialized);

	red = lwc_stringpool_intern(&pool, "red");
	dog = lwc_stringpool_intern(&pool, "dog");
	again = lwc_stringpool_intern(&pool, "red");
	assert(red != NULL);
	assert(dog != NULL);
	assert(again == red);
	assert(pool.buckets[0].count == 1);
	assert(pool.buckets[63].count == 1);
	assert(lwc_stringpool_get_count(&pool) == 2);

	lwc_stringpool_release(&pool, again);

	assert(pool.buckets[0].count == 1);
	assert(lwc_stringpool_get_count(&pool) == 2);

	lwc_stringpool_release(&pool, red);

	assert(pool.buckets[0].root == NULL);
	assert(pool.buckets[0].count == 0);
	assert(pool.buckets[63].count == 1);
	assert(lwc_stringpool_get_count(&pool) == 1);
	assert(strcmp(dog, "dog") == 0);
	lwc_stringpool_release(&pool, dog);
	assert(lwc_stringpool_is_empty(&pool));
}

/* Inserting lengths 4, 3, 2, 5 into one bucket gives 3(2, 4(-, 5)).
 * Removing 2 rotates the tree to 4(3, 5) without moving the remaining strings. */
static void test_release_rebalances_strings_ordered_by_length(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	struct lwc_stringpool_entry* root;
	struct lwc_stringpool_entry* left;
	struct lwc_stringpool_entry* right;
	const char* two;
	const char* three;
	const char* four;
	const char* five;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 1);
	assert(initialized);

	four = lwc_stringpool_intern(&pool, "team");
	three = lwc_stringpool_intern(&pool, "may");
	two = lwc_stringpool_intern(&pool, "be");
	five = lwc_stringpool_intern(&pool, "clear");
	assert(two != NULL);
	assert(three != NULL);
	assert(four != NULL);
	assert(five != NULL);
	assert(buckets[0].count == 4);
	root = (void*)buckets[0].root;
	assert(root != NULL);
	assert((const char*)(root + 1) == three);

	lwc_stringpool_release(&pool, two);

	assert(lwc_stringpool_get_count(&pool) == 3);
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
	lwc_stringpool_clear(&pool);
}

/* Changing the input buffer must leave the pool's copy intact. */
static void test_intern_copies_input(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	char input[] = "cat";
	const char* value;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 1);
	assert(initialized);

	value = lwc_stringpool_intern(&pool, input);
	input[0] = 'b';

	assert(value != NULL);
	assert(value != input);
	assert(strcmp(value, "cat") == 0);
	lwc_stringpool_release(&pool, value);
}

/* An empty string has a terminator and counts as one distinct string. */
static void test_intern_accepts_empty_string(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	const char* value;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 1);
	assert(initialized);

	value = lwc_stringpool_intern(&pool, "");

	assert(value != NULL);
	assert(value[0] == '\0');
	assert(lwc_stringpool_get_count(&pool) == 1);
	lwc_stringpool_release(&pool, value);
}

/* A 256-byte input must retain every byte and the following terminator. */
static void test_intern_preserves_strings_longer_than_255_bytes(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	char input[257];
	const char* value;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 1);
	assert(initialized);

	memset(input, 'a', 256);
	input[256] = '\0';

	value = lwc_stringpool_intern(&pool, input);

	assert(value != NULL);
	assert(memcmp(value, input, 257) == 0);
	lwc_stringpool_release(&pool, value);
}

/* A NULL input must not add an entry. */
static void test_intern_rejects_null(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	const char* value;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 1);
	assert(initialized);

	value = lwc_stringpool_intern(&pool, NULL);

	assert(value == NULL);
	assert(lwc_stringpool_is_empty(&pool));
}

/* Releasing NULL leaves the only live reference intact. */
static void test_release_ignores_null(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	const char* value;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 1);
	assert(initialized);

	value = lwc_stringpool_intern(&pool, "cat");
	assert(value != NULL);

	lwc_stringpool_release(&pool, NULL);

	assert(lwc_stringpool_get_count(&pool) == 1);
	assert(strcmp(value, "cat") == 0);
	lwc_stringpool_release(&pool, value);
}

/* Removing "Cat" from [Cat, cat, cats] keeps both "cat" and "cats" distinct. */
static void test_intern_distinguishes_case_and_prefixes(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[3];
	const char* lower;
	const char* upper;
	const char* plural;
	const char* again;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 3);
	assert(initialized);

	lower = lwc_stringpool_intern(&pool, "cat");
	upper = lwc_stringpool_intern(&pool, "Cat");
	plural = lwc_stringpool_intern(&pool, "cats");
	assert(lower != NULL);
	assert(upper != NULL);
	assert(plural != NULL);
	assert(lwc_stringpool_get_count(&pool) == 3);

	lwc_stringpool_release(&pool, upper);
	again = lwc_stringpool_intern(&pool, "cat");

	assert(again == lower);
	assert(strcmp(plural, "cats") == 0);
	assert(lwc_stringpool_get_count(&pool) == 2);
	lwc_stringpool_release(&pool, lower);
	lwc_stringpool_release(&pool, again);
	lwc_stringpool_release(&pool, plural);
	assert(lwc_stringpool_is_empty(&pool));
}

/* "Ab", "BA" and "C " all have key 0x0000000200597308 in bucket 8.
 * Removing root "BA" leaves "C " as root with "Ab" on its left. */
static void test_equal_keys_compare_bytes_and_remove_independently(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[16];
	const char* middle;
	const char* lower;
	const char* upper;
	const char* lower_again;
	const char* upper_again;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 16);
	assert(initialized);

	middle = lwc_stringpool_intern(&pool, "BA");
	lower = lwc_stringpool_intern(&pool, "Ab");
	upper = lwc_stringpool_intern(&pool, "C ");
	assert(middle != NULL);
	assert(lower != NULL);
	assert(upper != NULL);
	assert(pool.buckets[8].count == 3);
	assert(lwc_stringpool_get_count(&pool) == 3);

	lwc_stringpool_release(&pool, middle);
	lower_again = lwc_stringpool_intern(&pool, "Ab");
	upper_again = lwc_stringpool_intern(&pool, "C ");

	assert(lower_again == lower);
	assert(upper_again == upper);
	assert(strcmp(lower, "Ab") == 0);
	assert(strcmp(upper, "C ") == 0);
	assert(lwc_stringpool_get_count(&pool) == 2);
	lwc_stringpool_release(&pool, lower);
	lwc_stringpool_release(&pool, lower_again);
	lwc_stringpool_release(&pool, upper);
	lwc_stringpool_release(&pool, upper_again);
	assert(lwc_stringpool_is_empty(&pool));
}

/* Clearing one pool must leave the other pool's copy of "cat" alive. */
static void test_equal_strings_in_separate_pools_are_independent(void) {
	struct lwc_stringpool first;
	struct lwc_stringpool second;
	struct lwc_avltree first_buckets[1];
	struct lwc_avltree second_buckets[3];
	const char* a;
	const char* b;
	bool initialized;

	initialized = lwc_stringpool_init(&first, first_buckets, 1);
	assert(initialized);
	initialized = lwc_stringpool_init(&second, second_buckets, 3);
	assert(initialized);

	a = lwc_stringpool_intern(&first, "cat");
	b = lwc_stringpool_intern(&second, "cat");

	assert(a != NULL);
	assert(b != NULL);
	assert(a != b);
	assert(first_buckets[0].count == 1);
	assert(second_buckets[2].count == 1);

	lwc_stringpool_clear(&first);

	assert(first_buckets[0].count == 0);
	assert(second_buckets[2].count == 1);
	assert(lwc_stringpool_get_count(&second) == 1);
	assert(strcmp(b, "cat") == 0);
	lwc_stringpool_release(&second, b);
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

/* The allocator selected before the first intern serves both references with one block. */
static void test_equal_strings_share_one_allocation_until_last_release(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[3];
	char input[] = "cat";
	const char* first;
	const char* second;
	bool success;

	allocation_count = 0;
	release_count = 0;
	success = lwc_set_allocator(&counting_allocator);
	assert(success);

	success = lwc_stringpool_init(&pool, buckets, 3);
	assert(success);
	assert(allocation_count == 0);

	first = lwc_stringpool_intern(&pool, input);
	second = lwc_stringpool_intern(&pool, "cat");

	assert(first != NULL);
	assert(second == first);
	assert(lwc_stringpool_get_count(&pool) == 1);
	assert(allocation_count == 1);

	lwc_stringpool_release(&pool, first);

	assert(release_count == 0);
	assert(strcmp(second, "cat") == 0);
	assert(!lwc_stringpool_is_empty(&pool));

	lwc_stringpool_release(&pool, second);

	assert(release_count == 1);
	assert(lwc_stringpool_is_empty(&pool));
	success = lwc_set_allocator(&original);
	assert(success);
}

/* With allocation disabled, "dog" fails and "cat" still shares its live block. */
static void test_allocation_failure_preserves_existing_strings(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	const char* first;
	const char* missing;
	const char* again;
	bool success;

	success = lwc_stringpool_init(&pool, buckets, 1);
	assert(success);

	allocation_count = 0;
	success = lwc_set_allocator(&counting_allocator);
	assert(success);
	first = lwc_stringpool_intern(&pool, "cat");
	assert(first != NULL);

	fail_allocations = true;
	missing = lwc_stringpool_intern(&pool, "dog");
	again = lwc_stringpool_intern(&pool, "cat");
	fail_allocations = false;

	assert(missing == NULL);
	assert(again == first);
	assert(allocation_count == 2);
	assert(lwc_stringpool_get_count(&pool) == 1);
	lwc_stringpool_release(&pool, first);
	lwc_stringpool_release(&pool, again);
	success = lwc_set_allocator(&original);
	assert(success);
}

/* "a", "b" and "c" occupy buckets 0, 1 and 2. Clear skips the two empty
 * buckets and frees "a" just once despite two references. */
static void test_clear_frees_distinct_strings_once_and_allows_reuse(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[5];
	const char* a;
	const char* b;
	const char* c;
	const char* again;
	bool success;

	success = lwc_stringpool_init(&pool, buckets, 5);
	assert(success);

	release_count = 0;
	success = lwc_set_allocator(&counting_allocator);
	assert(success);
	a = lwc_stringpool_intern(&pool, "a");
	b = lwc_stringpool_intern(&pool, "b");
	c = lwc_stringpool_intern(&pool, "c");
	again = lwc_stringpool_intern(&pool, "a");
	assert(a != NULL);
	assert(b != NULL);
	assert(c != NULL);
	assert(again == a);

	lwc_stringpool_clear(&pool);

	assert(release_count == 3);
	assert(pool.buckets == buckets);
	assert(pool.bucket_count == 5);
	assert(buckets[0].root == NULL);
	assert(buckets[1].root == NULL);
	assert(buckets[2].root == NULL);
	assert(buckets[0].count == 0);
	assert(buckets[1].count == 0);
	assert(buckets[2].count == 0);
	assert(lwc_stringpool_is_empty(&pool));

	a = lwc_stringpool_intern(&pool, "a");

	assert(a != NULL);
	assert(strcmp(a, "a") == 0);
	assert(buckets[0].count == 1);
	lwc_stringpool_release(&pool, a);
	assert(release_count == 4);
	success = lwc_set_allocator(&original);
	assert(success);
}

/* Simulate the last representable reference count and reject another reference. */
static void test_intern_prevents_reference_count_wraparound(void) {
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
	struct lwc_stringpool_entry* entry;
	const char* first;
	const char* again;
	bool initialized;

	initialized = lwc_stringpool_init(&pool, buckets, 1);
	assert(initialized);

	first = lwc_stringpool_intern(&pool, "cat");
	assert(first != NULL);
	entry = (void*)buckets[0].root;
	assert(entry != NULL);
	entry->ref_count = SIZE_MAX;

	again = lwc_stringpool_intern(&pool, "cat");

	assert(again == NULL);
	assert(entry->ref_count == SIZE_MAX);
	assert(lwc_stringpool_get_count(&pool) == 1);
	lwc_stringpool_clear(&pool);
}

/* Reject the first length that overflows the key or the allocation size. */
static void test_intern_rejects_excessive_length_before_allocation(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_stringpool pool;
	struct lwc_avltree buckets[1];
#if SIZE_MAX > UINT32_MAX
	size_t length = (size_t)UINT32_MAX + 1;
#else
	size_t length = SIZE_MAX - sizeof(struct lwc_stringpool_entry);
#endif
	const char* value;
	bool success;

	success = lwc_stringpool_init(&pool, buckets, 1);
	assert(success);

	success = lwc_set_allocator(&counting_allocator);
	assert(success);
	allocation_count = 0;
	fail_allocations = true;

	value = intern_sized(&pool, "", length);

	assert(value == NULL);
	assert(allocation_count == 0);
	assert(lwc_stringpool_is_empty(&pool));
	fail_allocations = false;
	success = lwc_set_allocator(&original);
	assert(success);
}

int main(void) {
	test_intern_rejects_pool_without_buckets();
	test_init_creates_empty_pool();
	test_init_rejects_null_buckets();
	test_init_rejects_zero_buckets();
	test_hash_reads_one_block_at_an_offset();
	test_hash_uses_unsigned_bytes_in_block_and_tail();
	test_hash_stops_after_two_trailing_bytes();
	test_key_packs_length_above_hash();
	test_release_updates_only_the_selected_bucket_and_total_count();
	test_release_rebalances_strings_ordered_by_length();
	test_intern_copies_input();
	test_intern_accepts_empty_string();
	test_intern_preserves_strings_longer_than_255_bytes();
	test_intern_rejects_null();
	test_release_ignores_null();
	test_intern_distinguishes_case_and_prefixes();
	test_equal_keys_compare_bytes_and_remove_independently();
	test_equal_strings_in_separate_pools_are_independent();
	test_equal_strings_share_one_allocation_until_last_release();
	test_allocation_failure_preserves_existing_strings();
	test_clear_frees_distinct_strings_once_and_allows_reuse();
	test_intern_prevents_reference_count_wraparound();
	test_intern_rejects_excessive_length_before_allocation();
	return 0;
}
