/**
 * @file
 * @brief Checks word boundaries, signed offsets and run traversal in bitmap range sets.
 */
#include <lwc/rangeset.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LWC_TEMPLATE LWC_RANGESET_BITMAP(int_set, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_BITMAP(small_set, int8_t)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_BITMAP(id_set, uint64_t)
#include <lwc/template.h>

/* Bit zero has no backing word before initialization. */
static void test_uninitialized_bitmap_rejects_bit_zero(void) {
	int_set set = LWC_RANGESET_TMPL_INITIALIZER;
	const uint32_t bits[] = { 1 };
	bool success;

	success = int_set_insert_bitmap(&set, 0, bits, 1);

	assert(!success);
	assert(!int_set_contains(&set, 0));
	assert(!int_set_intersects(&set, 0, 0));
}

/* The 33 usable bits need two cleared words. Leave the third word untouched. */
static void test_init_clears_only_required_words(void) {
	int_set set = LWC_RANGESET_TMPL_INITIALIZER;
	uint32_t words[] = { 1, 2, 3 };
	bool success;

	assert(!int_set_is_complete(&set));
	success = int_set_init(&set, words, 3, -16, 16);

	assert(success);
	assert(words[0] == 0 && words[1] == 0 && words[2] == 3);
	assert(!int_set_intersects(&set, -16, 16));
}

/* A failed initialization must preserve both the single-bit set and its word. */
static void test_init_rejects_invalid_bounds_and_storage(void) {
	int_set set;
	uint32_t words[1];
	bool success;

	success = int_set_init(&set, words, 1, 7, 7);
	assert(success);
	success = int_set_insert(&set, 7);
	assert(success);

	success = int_set_init(&set, words, 1, 2, 1);
	assert(!success);
	success = int_set_init(&set, NULL, 1, 1, 2);
	assert(!success);
	success = int_set_init(&set, words, 1, 0, 32);
	assert(!success);

	assert(int_set_is_complete(&set));
	assert(int_set_contains(&set, 7));
	assert(words[0] == 1);
}

/* The full uint64_t interval cannot fit in a single word, even when length wraps. */
static void test_init_checks_full_width_domain(void) {
	id_set set;
	uint32_t words[] = { 7 };
	bool success;

	success = id_set_init(&set, words, 1, 0, UINT64_MAX);

	assert(!success);
	assert(words[0] == 7);
}

/* Fill [-32, 32], split across a word boundary, then restore the missing bits. */
static void test_complete_ignores_padding_and_duplicate_writes(void) {
	int_set set;
	uint32_t words[3];
	bool success;

	success = int_set_init(&set, words, 3, -32, 32);
	assert(success);

	success = int_set_insert_range(&set, -32, 32);
	assert(success);
	assert(int_set_is_complete(&set));
	assert(words[0] == UINT32_MAX && words[1] == UINT32_MAX && words[2] == 1);
	success = int_set_insert(&set, 32);
	assert(success);
	assert(int_set_is_complete(&set));

	success = int_set_remove_range(&set, -1, 0);
	assert(success);
	assert(!int_set_is_complete(&set));
	assert(!int_set_contains_range(&set, -2, 1));
	assert(!int_set_intersects(&set, -1, 0));
	assert(int_set_contains_range(&set, 1, 32));

	success = int_set_insert_range(&set, -1, 0);
	assert(success);
	assert(int_set_is_complete(&set));
	int_set_clear(&set);
	assert(!int_set_is_complete(&set));
	assert(!int_set_intersects(&set, -32, 32));
}

/* Starting at bit 31 moves two input words across three output words. */
static void test_unaligned_bitmap_carries_into_partial_last_word(void) {
	int_set set;
	uint32_t words[3];
	const uint32_t bits[] = { UINT32_C(0x80000003), UINT32_MAX };
	bool success;

	success = int_set_init(&set, words, 3, -31, 33);
	assert(success);
	success = int_set_insert(&set, -31);
	assert(success);

	success = int_set_insert_bitmap(&set, 0, bits, 34);

	assert(success);
	assert(words[0] == UINT32_C(0x80000001));
	assert(words[1] == UINT32_C(0xc0000001));
	assert(words[2] == 1);
	assert(int_set_contains_range(&set, 0, 1));
	assert(int_set_contains_range(&set, 31, 33));
	assert(!int_set_intersects(&set, 2, 30));
}

/* A whole word at a nonzero offset leaves the preceding 32 bits clear. */
static void test_aligned_bitmap_and_clipped_queries(void) {
	int_set set;
	uint32_t words[2];
	const uint32_t bits[] = { UINT32_MAX };
	bool success;

	success = int_set_init(&set, words, 2, 1, 64);
	assert(success);

	success = int_set_insert_bitmap(&set, 33, bits, 32);

	assert(success);
	assert(int_set_contains_range(&set, 33, 64));
	assert(!int_set_contains_range(&set, 33, 65));
	assert(int_set_intersects(&set, -1, 65));
	assert(!int_set_intersects(&set, 65, 66));
	assert(!int_set_intersects(&set, 0, 32));
	assert(!int_set_intersects(&set, 64, 33));
}

/* Traversing the whole signed byte domain must reconstruct both endpoints exactly. */
static void test_find_spans_signed_domain_across_full_words(void) {
	small_set set;
	small_set_range found;
	uint32_t words[8];
	bool success;

	success = small_set_init(&set, words, 8, INT8_MIN, INT8_MAX);
	assert(success);
	success = small_set_insert_range(&set, INT8_MIN, INT8_MAX);
	assert(success);

	success = small_set_find(&set, 0, &found);
	assert(success);
	assert(found.first == INT8_MIN && found.last == INT8_MAX);

	success = small_set_remove(&set, -100);
	assert(success);
	success = small_set_find(&set, 1, &found);
	assert(success);
	assert(found.first == -99 && found.last == INT8_MAX);
	success = small_set_find(&set, -100, &found);
	assert(!success);
	assert(found.first == -99 && found.last == INT8_MAX);
}

/* Two iterators must own independent results for [0, 1] and [64, 65]. */
static void test_iterators_skip_empty_words_and_keep_independent_results(void) {
	int_set set;
	uint32_t words[3];
	int_set_iter left;
	int_set_iter right;
	const int_set_range* first;
	const int_set_range* second;
	bool success;

	success = int_set_init(&set, words, 3, 0, 65);
	assert(success);
	success = int_set_insert_range(&set, 0, 1);
	assert(success);
	success = int_set_insert_range(&set, 64, 65);
	assert(success);

	int_set_get_iter(&set, &left);
	int_set_get_iter(&set, &right);
	first = int_set_iter_next(&left);
	second = int_set_iter_next(&right);
	assert(second != NULL && second->first == 0 && second->last == 1);
	second = int_set_iter_next(&right);
	assert(second != NULL && second->first == 64 && second->last == 65);
	assert(first != NULL && first->first == 0 && first->last == 1);
	second = int_set_iter_next(&right);
	assert(second == NULL);
}

/* [UINT64_MAX - 1, UINT64_MAX - 1] has a trailing zero and no second range. */
static void test_iterator_stops_after_trailing_zeros(void) {
	id_set set;
	id_set_iter iter;
	const id_set_range* range;
	uint32_t words[1];
	bool success;

	success = id_set_init(&set, words, 1, UINT64_MAX - 2, UINT64_MAX);
	assert(success);
	success = id_set_insert(&set, UINT64_MAX - 1);
	assert(success);

	id_set_get_iter(&set, &iter);
	range = id_set_iter_next(&iter);
	assert(range != NULL && range->first == UINT64_MAX - 1 && range->last == UINT64_MAX - 1);
	range = id_set_iter_next(&iter);
	assert(range == NULL);
}

int main(void) {
	test_uninitialized_bitmap_rejects_bit_zero();
	test_init_clears_only_required_words();
	test_init_rejects_invalid_bounds_and_storage();
	test_init_checks_full_width_domain();
	test_complete_ignores_padding_and_duplicate_writes();
	test_unaligned_bitmap_carries_into_partial_last_word();
	test_aligned_bitmap_and_clipped_queries();
	test_find_spans_signed_domain_across_full_words();
	test_iterators_skip_empty_words_and_keep_independent_results();
	test_iterator_stops_after_trailing_zeros();
	return 0;
}
