/**
 * @file
 * @brief Checks inclusive bounds, merging, splitting and queries on range sets.
 */
#include <lwc/bitmap.h>
#include <lwc/rangeset.h>

#undef NDEBUG
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LWC_TEMPLATE LWC_BITMAP(flags, 35)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET(int_set, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET(id_set, uint64_t)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a range set"
#endif

/* An empty [-2, 2] domain uses no slots and leaves caller storage untouched. */
static void test_init_keeps_bounds_and_storage(void) {
	int_set set = LWC_RANGESET_TMPL_INITIALIZER;
	int_set_range items[2] = { { 7, 8 } };
	bool success;

	success = int_set_init(&set, items, 2, -2, 2);

	assert(success);
	assert(set.items == items);
	assert(int_set_get_capacity(&set) == 2);
	assert(set.count == 0);
	assert(set.first == -2 && set.last == 2);
	assert(items[0].first == 7 && items[0].last == 8);
	assert(!int_set_is_complete(&set));
	assert(!int_set_contains(&set, 0));
	assert(!int_set_intersects(&set, -2, 2));
}

/* Missing storage must not replace the populated [1, 2] set. */
static void test_init_rejects_null_array(void) {
	int_set_range items[1] = { { 1, 2 } };
	int_set set = { items, 1, 1, 1, 2 };
	bool success;

	success = int_set_init(&set, NULL, 1, 3, 4);

	assert(!success);
	assert(set.items == items);
	assert(int_set_is_complete(&set));
}

/* A one-value domain still needs a slot. */
static void test_init_rejects_zero_capacity(void) {
	int_set_range items[1];
	int_set set = LWC_RANGESET_TMPL_INITIALIZER;
	bool success;

	success = int_set_init(&set, items, 0, 1, 1);

	assert(!success);
	assert(set.items == NULL);
}

/* Reversed bounds leave the old domain and entries in place. */
static void test_init_rejects_reversed_bounds(void) {
	int_set_range items[1] = { { 1, 2 } };
	int_set set = { items, 1, 1, 1, 2 };
	bool success;

	success = int_set_init(&set, items, 1, 4, 3);

	assert(!success);
	assert(int_set_is_complete(&set));
	assert(set.first == 1 && set.last == 2);
}

/* Inserting the only permitted value changes [] to the complete [7, 7]. */
static void test_insert_completes_singleton_domain(void) {
	int_set_range items[1];
	int_set set;
	bool success;

	success = int_set_init(&set, items, 1, 7, 7);
	assert(success);
	assert(!int_set_is_complete(&set));

	success = int_set_insert(&set, 7);

	assert(success);
	assert(int_set_is_complete(&set));
	assert(int_set_contains(&set, 7));
}

/* A single range covering just one boundary leaves the domain incomplete. */
static void test_is_complete_requires_both_bounds(void) {
	int_set_range left[1] = { { 1, 4 } };
	int_set_range right[1] = { { 2, 5 } };
	int_set prefix = { left, 1, 1, 1, 5 };
	int_set suffix = { right, 1, 1, 1, 5 };

	assert(!int_set_is_complete(&prefix));
	assert(!int_set_is_complete(&suffix));
}

/* Insert [4, 5] between [1, 2] and [7, 8], preserving ascending order. */
static void test_insert_range_shifts_the_suffix(void) {
	int_set_range items[3] = { { 1, 2 }, { 7, 8 } };
	int_set set = { items, 3, 2, 1, 8 };
	bool success;

	success = int_set_insert_range(&set, 4, 5);

	assert(success);
	assert(set.count == 3);
	assert(items[0].first == 1 && items[0].last == 2);
	assert(items[1].first == 4 && items[1].last == 5);
	assert(items[2].first == 7 && items[2].last == 8);
}

/* Inserting 0 bridges [-2, -1] and [1, 2] in a full array. */
static void test_insert_bridges_adjacent_ranges_at_capacity(void) {
	int_set_range items[2] = { { -2, -1 }, { 1, 2 } };
	int_set set = { items, 2, 2, -2, 2 };
	bool success;

	assert(!int_set_is_complete(&set));

	success = int_set_insert(&set, 0);

	assert(success);
	assert(int_set_is_complete(&set));
	assert(items[0].first == -2 && items[0].last == 2);
}

/* [1, 7] absorbs [2, 3], [5, 5] and part of [7, 8], leaving [1, 8] [10, 10]. */
static void test_insert_range_merges_multiple_overlaps(void) {
	int_set_range items[4] = { { 2, 3 }, { 5, 5 }, { 7, 8 }, { 10, 10 } };
	int_set set = { items, 4, 4, 1, 10 };
	bool success;

	success = int_set_insert_range(&set, 1, 7);

	assert(success);
	assert(set.count == 2);
	assert(items[0].first == 1 && items[0].last == 8);
	assert(items[1].first == 10 && items[1].last == 10);
}

/* Adding a contained interval to [1, 4] succeeds even with no free slots. */
static void test_insert_range_already_present(void) {
	int_set_range items[1] = { { 1, 4 } };
	int_set set = { items, 1, 1, 1, 4 };
	bool success;

	success = int_set_insert_range(&set, 2, 3);

	assert(success);
	assert(int_set_is_complete(&set));
}

/* Adding 1 before [3, 4] would require a second slot. */
static void test_insert_fails_without_space_for_new_range(void) {
	int_set_range items[1] = { { 3, 4 } };
	int_set set = { items, 1, 1, 1, 4 };
	bool success;

	success = int_set_insert(&set, 1);

	assert(!success);
	assert(set.count == 1);
	assert(items[0].first == 3 && items[0].last == 4);
}

/* Neither reversed nor partly out-of-bounds insertions may extend [2, 3]. */
static void test_insert_range_rejects_invalid_intervals(void) {
	int_set_range items[1] = { { 2, 3 } };
	int_set set = { items, 1, 1, 1, 4 };
	bool success;

	success = int_set_insert_range(&set, 3, 2);
	assert(!success);

	success = int_set_insert_range(&set, 0, 2);
	assert(!success);

	success = int_set_insert_range(&set, 3, 5);

	assert(!success);
	assert(set.count == 1);
	assert(items[0].first == 2 && items[0].last == 3);
}

/* A zero-initialized set has no storage to receive bit zero. */
static void test_insert_bitmap_requires_initialized_storage(void) {
	int_set set = LWC_RANGESET_TMPL_INITIALIZER;
	const uint32_t bitmap[] = { 1 };
	bool success;

	success = int_set_insert_bitmap(&set, 0, bitmap, 1);

	assert(!success);
	assert(set.items == NULL);
	assert(set.count == 0);
}

/* A NULL bitmap must leave the complete [1, 2] set intact. */
static void test_insert_bitmap_rejects_null_input(void) {
	int_set_range items[1] = { { 1, 2 } };
	int_set set = { items, 1, 1, 1, 2 };
	bool success;

	success = int_set_insert_bitmap(&set, 1, NULL, 2);

	assert(!success);
	assert(int_set_is_complete(&set));
}

/* Zero valid bits do not describe a bitmap interval. */
static void test_insert_bitmap_rejects_zero_capacity(void) {
	int_set_range items[1];
	int_set set = { items, 1, 0, 1, 2 };
	const uint32_t bitmap[] = { 1 };
	bool success;

	success = int_set_insert_bitmap(&set, 1, bitmap, 0);

	assert(!success);
	assert(set.count == 0);
}

/* Reject a start below the lower bound even if the first bit is clear. */
static void test_insert_bitmap_rejects_start_below_domain(void) {
	int_set_range items[1];
	int_set set = { items, 1, 0, 1, 2 };
	const uint32_t bitmap[] = { 2 };
	bool success;

	success = int_set_insert_bitmap(&set, 0, bitmap, 2);

	assert(!success);
	assert(set.count == 0);
}

/* Check the start before computing its unsigned distance to the upper bound. */
static void test_insert_bitmap_rejects_start_above_domain(void) {
	int_set_range items[1];
	int_set set = { items, 1, 0, 1, 2 };
	const uint32_t bitmap[] = { 1 };
	bool success;

	success = int_set_insert_bitmap(&set, 3, bitmap, 1);

	assert(!success);
	assert(set.count == 0);
}

/* The interval [2, 4] exceeds [1, 3] even though only 2 is selected. */
static void test_insert_bitmap_rejects_trailing_bits_outside_domain(void) {
	int_set_range items[1] = { { 1, 1 } };
	int_set set = { items, 1, 1, 1, 3 };
	const uint32_t bitmap[] = { 1 };
	bool success;

	success = int_set_insert_bitmap(&set, 2, bitmap, 3);

	assert(!success);
	assert(items[0].first == 1 && items[0].last == 1);
}

/* A two-bit window starting at UINT64_MAX would wrap to zero. */
static void test_insert_bitmap_rejects_wrapping_interval(void) {
	id_set_range items[1];
	id_set set = { items, 1, 0, 0, UINT64_MAX };
	const uint32_t bitmap[] = { 3 };
	bool success;

	success = id_set_insert_bitmap(&set, UINT64_MAX, bitmap, 2);

	assert(!success);
	assert(set.count == 0);
}

/* Zero bits leave [1, 2] unchanged and the high padding bits are ignored. */
static void test_insert_bitmap_ignores_zero_bits_and_padding(void) {
	int_set_range items[1] = { { 1, 2 } };
	int_set set = { items, 1, 1, 0, 3 };
	const uint32_t bitmap[] = { UINT32_C(0xfffffff0) };
	bool success;

	success = int_set_insert_bitmap(&set, 0, bitmap, 4);

	assert(success);
	assert(set.count == 1);
	assert(items[0].first == 1 && items[0].last == 2);
}

/* Bits 30 through 33 cross a word boundary and map to [-1, 2]. */
static void test_insert_bitmap_joins_words_across_signed_zero(void) {
	int_set_range items[1];
	int_set set = { items, 1, 0, -31, 3 };
	const flags bits = { { UINT32_C(0xc0000000), 3 } };
	bool success;

	success = int_set_insert_bitmap(&set, -31, bits.words, flags_get_capacity(&bits));

	assert(success);
	assert(set.count == 1);
	assert(items[0].first == -1 && items[0].last == 2);
}

/* A full word starting at INT_MIN covers [INT_MIN, INT_MIN + 31]. */
static void test_insert_bitmap_includes_signed_minimum(void) {
	int_set_range items[1];
	int_set set = { items, 1, 0, INT_MIN, INT_MIN + 31 };
	const uint32_t bitmap[] = { UINT32_MAX };
	bool success;

	success = int_set_insert_bitmap(&set, INT_MIN, bitmap, 32);

	assert(success);
	assert(int_set_is_complete(&set));
}

/* The final bit extends [INT_MAX - 1, INT_MAX - 1] to INT_MAX without overflow. */
static void test_insert_bitmap_includes_signed_maximum(void) {
	int_set_range items[1] = { { INT_MAX - 1, INT_MAX - 1 } };
	int_set set = { items, 1, 1, INT_MAX - 1, INT_MAX };
	const uint32_t bitmap[] = { 1 };
	bool success;

	success = int_set_insert_bitmap(&set, INT_MAX, bitmap, 1);

	assert(success);
	assert(int_set_is_complete(&set));
}

/* Bit 1 joins [UINT64_MAX - 2] and [UINT64_MAX] without stepping past UINT64_MAX. */
static void test_insert_bitmap_bridges_at_unsigned_maximum(void) {
	id_set_range items[2] = { { UINT64_MAX - 2, UINT64_MAX - 2 }, { UINT64_MAX, UINT64_MAX } };
	id_set set = { items, 2, 2, UINT64_MAX - 2, UINT64_MAX };
	const uint32_t bitmap[] = { 6 };
	bool success;

	success = id_set_insert_bitmap(&set, UINT64_MAX - 2, bitmap, 3);

	assert(success);
	assert(id_set_is_complete(&set));
}

/* Select the first and last values of a three-bit window ending at UINT64_MAX. */
static void test_insert_bitmap_separates_runs_at_unsigned_maximum(void) {
	id_set_range items[2];
	id_set set = { items, 2, 0, 0, UINT64_MAX };
	const uint32_t bitmap[] = { 5 };
	bool success;

	success = id_set_insert_bitmap(&set, UINT64_MAX - 2, bitmap, 3);

	assert(success);
	assert(set.count == 2);
	assert(items[0].first == UINT64_MAX - 2 && items[0].last == UINT64_MAX - 2);
	assert(items[1].first == UINT64_MAX && items[1].last == UINT64_MAX);
}

/* Adding 8 and 13 to [10, 12] [14, 16] fits after 13 bridges the two ranges. */
static void test_insert_bitmap_reuses_space_from_later_bridge(void) {
	int_set_range items[2] = { { 10, 12 }, { 14, 16 } };
	int_set set = { items, 2, 2, 8, 16 };
	const uint32_t bitmap[] = { 0x21 };
	bool success;

	success = int_set_insert_bitmap(&set, 8, bitmap, 6);

	assert(success);
	assert(set.count == 2);
	assert(items[0].first == 8 && items[0].last == 8);
	assert(items[1].first == 10 && items[1].last == 16);
}

/* Existing [2, 4] joins the two incoming runs [0, 1] and [4, 5] into [0, 5]. */
static void test_insert_bitmap_extends_both_ends_of_one_range(void) {
	int_set_range items[1] = { { 2, 4 } };
	int_set set = { items, 1, 1, 0, 5 };
	const uint32_t bitmap[] = { 0x33 };
	bool success;

	success = int_set_insert_bitmap(&set, 0, bitmap, 6);

	assert(success);
	assert(int_set_is_complete(&set));
}

/* Inserting 1, 5 and 9 into [0] [2] [7] [11] yields [0, 2] [5] [7] [9] [11]. */
static void test_insert_bitmap_preserves_ranges_between_and_after_new_runs(void) {
	int_set_range items[5] = { { 0, 0 }, { 2, 2 }, { 7, 7 }, { 11, 11 } };
	int_set set = { items, 5, 4, 0, 11 };
	const uint32_t bitmap[] = { 0x111 };
	bool success;

	success = int_set_insert_bitmap(&set, 1, bitmap, 9);

	assert(success);
	assert(set.count == 5);
	assert(items[0].first == 0 && items[0].last == 2);
	assert(items[1].first == 5 && items[1].last == 5);
	assert(items[2].first == 7 && items[2].last == 7);
	assert(items[3].first == 9 && items[3].last == 9);
	assert(items[4].first == 11 && items[4].last == 11);
}

/* Repeating the same selection inside [1, 5] needs no additional slots. */
static void test_insert_bitmap_already_present_succeeds_at_capacity(void) {
	int_set_range items[1] = { { 1, 5 } };
	int_set set = { items, 1, 1, 1, 5 };
	const uint32_t bitmap[] = { 0x15 };
	bool success;

	success = int_set_insert_bitmap(&set, 1, bitmap, 5);

	assert(success);
	assert(int_set_is_complete(&set));
}

/* Joining [1] [3] frees one slot for 5. The result is [1, 3] [5], with 7 missing. */
static void test_insert_bitmap_partial_insert_reuses_slot_freed_by_merge(void) {
	int_set_range items[2] = { { 1, 1 }, { 3, 3 } };
	int_set set = { items, 2, 2, 1, 7 };
	const uint32_t bitmap[] = { 0x29 };
	bool success;

	success = int_set_insert_bitmap(&set, 2, bitmap, 6);

	assert(!success);
	assert(set.count == 2);
	assert(items[0].first == 1 && items[0].last == 3);
	assert(items[1].first == 5 && items[1].last == 5);
	assert(!int_set_contains(&set, 7));
}

/* Only two of [1, 2] [4, 5] [7] [9] fit in an empty two-slot set. */
static void test_insert_bitmap_partial_insert_keeps_lowest_whole_runs(void) {
	int_set_range items[2];
	int_set set = { items, 2, 0, 1, 9 };
	const uint32_t bitmap[] = { 0x15b };
	bool success;

	success = int_set_insert_bitmap(&set, 1, bitmap, 9);

	assert(!success);
	assert(set.count == 2);
	assert(items[0].first == 1 && items[0].last == 2);
	assert(items[1].first == 4 && items[1].last == 5);
}

/* Even with no free slot for 1, adding 4 and 7 extends [5, 6] to [4, 7]. */
static void test_insert_bitmap_full_set_still_extends_existing_range(void) {
	int_set_range items[1] = { { 5, 6 } };
	int_set set = { items, 1, 1, 1, 7 };
	const uint32_t bitmap[] = { 0x49 };
	bool success;

	success = int_set_insert_bitmap(&set, 1, bitmap, 7);

	assert(!success);
	assert(set.count == 1);
	assert(items[0].first == 4 && items[0].last == 7);
}

/* Adding 1, 4 and 7 to [8] keeps [1] [7, 8]. The merge takes priority over 4. */
static void test_insert_bitmap_partial_insert_preserves_higher_merged_range(void) {
	int_set_range items[2] = { { 8, 8 } };
	int_set set = { items, 2, 1, 1, 8 };
	const uint32_t bitmap[] = { 0x49 };
	bool success;

	success = int_set_insert_bitmap(&set, 1, bitmap, 7);

	assert(!success);
	assert(set.count == 2);
	assert(items[0].first == 1 && items[0].last == 1);
	assert(items[1].first == 7 && items[1].last == 8);
}

/* Removing [3, 4] splits [1, 6] into [1, 2] [5, 6] before the existing [8, 9]. */
static void test_remove_range_splits_and_shifts_the_suffix(void) {
	int_set_range items[3] = { { 1, 6 }, { 8, 9 } };
	int_set set = { items, 3, 2, 1, 9 };
	bool success;

	success = int_set_remove_range(&set, 3, 4);

	assert(success);
	assert(set.count == 3);
	assert(items[0].first == 1 && items[0].last == 2);
	assert(items[1].first == 5 && items[1].last == 6);
	assert(items[2].first == 8 && items[2].last == 9);
}

/* Removing 2 would split [1, 3] into [1, 1] [3, 3]. One slot cannot hold both. */
static void test_remove_preserves_range_when_split_cannot_fit(void) {
	int_set_range items[1] = { { 1, 3 } };
	int_set set = { items, 1, 1, 1, 3 };
	bool success;

	success = int_set_remove(&set, 2);

	assert(!success);
	assert(int_set_is_complete(&set));
}

/* Removing [2, 8] from [1, 3] [5, 5] [7, 9] leaves [1, 1] [9, 9]. */
static void test_remove_range_trims_both_sides_and_erases_middle(void) {
	int_set_range items[3] = { { 1, 3 }, { 5, 5 }, { 7, 9 } };
	int_set set = { items, 3, 3, 1, 9 };
	bool success;

	success = int_set_remove_range(&set, 2, 8);

	assert(success);
	assert(set.count == 2);
	assert(items[0].first == 1 && items[0].last == 1);
	assert(items[1].first == 9 && items[1].last == 9);
}

/* Removing the entire domain erases [1, 2] [4, 5] without accessing another slot. */
static void test_remove_range_erases_all_ranges(void) {
	int_set_range items[2] = { { 1, 2 }, { 4, 5 } };
	int_set set = { items, 2, 2, 1, 5 };
	bool success;

	success = int_set_remove_range(&set, 1, 5);

	assert(success);
	assert(set.count == 0);
	assert(!int_set_intersects(&set, 1, 5));
}

/* Removing missing values in the gap and past the end keeps [1, 2] [4, 5]. */
static void test_remove_absent_values_succeeds(void) {
	int_set_range items[2] = { { 1, 2 }, { 4, 5 } };
	int_set set = { items, 2, 2, 1, 6 };
	bool success;

	success = int_set_remove(&set, 3);
	assert(success);

	success = int_set_remove(&set, 6);

	assert(success);
	assert(set.count == 2);
	assert(items[0].first == 1 && items[0].last == 2);
	assert(items[1].first == 4 && items[1].last == 5);
}

/* An invalid removal must not clip either end of [1, 4]. */
static void test_remove_range_rejects_invalid_intervals(void) {
	int_set_range items[1] = { { 1, 4 } };
	int_set set = { items, 1, 1, 1, 4 };
	bool success;

	success = int_set_remove_range(&set, 3, 2);
	assert(!success);

	success = int_set_remove_range(&set, 0, 2);
	assert(!success);

	success = int_set_remove_range(&set, 3, 5);

	assert(!success);
	assert(int_set_is_complete(&set));
}

/* A gap at 4 prevents full coverage even when both endpoints are present. */
static void test_contains_range_requires_unbroken_coverage(void) {
	int_set_range items[2] = { { 1, 3 }, { 5, 7 } };
	int_set set = { items, 2, 2, 1, 7 };

	assert(int_set_contains_range(&set, 1, 3));
	assert(int_set_contains_range(&set, 6, 7));
	assert(!int_set_contains_range(&set, 3, 5));
	assert(!int_set_contains_range(&set, 3, 2));
	assert(!int_set_contains_range(&set, 0, 1));
	assert(!int_set_contains_range(&set, 7, 8));
	assert(!int_set_contains(&set, 4));
	assert(!int_set_contains(&set, 8));
}

/* Sharing just one endpoint counts as overlap. A gap or reversed query does not. */
static void test_intersects_includes_touching_endpoints(void) {
	int_set_range items[2] = { { 1, 3 }, { 6, 8 } };
	int_set set = { items, 2, 2, 1, 8 };

	assert(int_set_intersects(&set, 0, 1));
	assert(int_set_intersects(&set, 3, 4));
	assert(int_set_intersects(&set, 5, 6));
	assert(!int_set_intersects(&set, 4, 5));
	assert(!int_set_intersects(&set, 8, 6));
	assert(!int_set_intersects(&set, 9, 10));
}

/* Looking up 6 copies both endpoints of the second range [5, 7]. */
static void test_find_copies_containing_range(void) {
	int_set_range items[2] = { { 1, 3 }, { 5, 7 } };
	int_set set = { items, 2, 2, 1, 7 };
	int_set_range out;
	bool found;

	found = int_set_find(&set, 6, &out);

	assert(found);
	assert(out.first == 5 && out.last == 7);
}

/* A missing value leaves the previous output intact. A NULL output is invalid. */
static void test_find_failure_preserves_output(void) {
	int_set_range items[1] = { { 2, 3 } };
	int_set set = { items, 1, 1, 1, 4 };
	int_set_range out = { 7, 9 };
	bool found;

	found = int_set_find(&set, 1, &out);
	assert(!found);

	found = int_set_find(&set, 4, &out);
	assert(!found);

	found = int_set_find(&set, 2, NULL);

	assert(!found);
	assert(out.first == 7 && out.last == 9);
}

/* The iterator visits [1, 3] and [5, 7] once each in ascending order. */
static void test_iter_next_visits_ranges_in_order(void) {
	int_set_range items[2] = { { 1, 3 }, { 5, 7 } };
	int_set set = { items, 2, 2, 1, 7 };
	int_set_iter iter;
	const int_set_range* range;

	int_set_get_iter(&set, &iter);

	range = int_set_iter_next(&iter);
	assert(range == &items[0]);

	range = int_set_iter_next(&iter);
	assert(range == &items[1]);

	range = int_set_iter_next(&iter);
	assert(range == NULL);
}

/* Clear [1, 3] to [] and reuse the same array and bounds. */
static void test_clear_preserves_bounds_and_storage(void) {
	int_set_range items[1] = { { 1, 3 } };
	int_set set = { items, 1, 1, 1, 3 };
	bool success;

	int_set_clear(&set);

	assert(!int_set_is_complete(&set));
	assert(set.count == 0);
	assert(set.items == items);
	assert(int_set_get_capacity(&set) == 1);

	success = int_set_insert_range(&set, 1, 3);
	assert(success);
	assert(int_set_is_complete(&set));
}

/* Bridge the two signed extremes, then remove both endpoints without overflow. */
static void test_signed_limits_merge_and_trim(void) {
	int_set_range items[2] = { { INT_MIN, INT_MIN }, { INT_MAX, INT_MAX } };
	int_set set = { items, 2, 2, INT_MIN, INT_MAX };
	bool success;

	success = int_set_insert_range(&set, INT_MIN + 1, INT_MAX - 1);

	assert(success);
	assert(int_set_is_complete(&set));

	success = int_set_remove(&set, INT_MIN);
	assert(success);
	success = int_set_remove(&set, INT_MAX);

	assert(success);
	assert(set.count == 1);
	assert(items[0].first == INT_MIN + 1 && items[0].last == INT_MAX - 1);
}

/* Cover [0, UINT64_MAX] without computing its length, then retain just its endpoints. */
static void test_unsigned_full_domain_splits_at_extremes(void) {
	id_set_range items[2] = { { 1, 2 }, { UINT64_MAX, UINT64_MAX } };
	id_set set = { items, 2, 2, 0, UINT64_MAX };
	bool success;

	success = id_set_insert_range(&set, 0, UINT64_MAX);

	assert(success);
	assert(id_set_is_complete(&set));

	success = id_set_remove_range(&set, 1, UINT64_MAX - 1);

	assert(success);
	assert(set.count == 2);
	assert(items[0].first == 0 && items[0].last == 0);
	assert(items[1].first == UINT64_MAX && items[1].last == UINT64_MAX);
}

int main(void) {
	test_init_keeps_bounds_and_storage();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_init_rejects_reversed_bounds();
	test_insert_completes_singleton_domain();
	test_is_complete_requires_both_bounds();
	test_insert_range_shifts_the_suffix();
	test_insert_bridges_adjacent_ranges_at_capacity();
	test_insert_range_merges_multiple_overlaps();
	test_insert_range_already_present();
	test_insert_fails_without_space_for_new_range();
	test_insert_range_rejects_invalid_intervals();
	test_insert_bitmap_requires_initialized_storage();
	test_insert_bitmap_rejects_null_input();
	test_insert_bitmap_rejects_zero_capacity();
	test_insert_bitmap_rejects_start_below_domain();
	test_insert_bitmap_rejects_start_above_domain();
	test_insert_bitmap_rejects_trailing_bits_outside_domain();
	test_insert_bitmap_rejects_wrapping_interval();
	test_insert_bitmap_ignores_zero_bits_and_padding();
	test_insert_bitmap_joins_words_across_signed_zero();
	test_insert_bitmap_includes_signed_minimum();
	test_insert_bitmap_includes_signed_maximum();
	test_insert_bitmap_bridges_at_unsigned_maximum();
	test_insert_bitmap_separates_runs_at_unsigned_maximum();
	test_insert_bitmap_reuses_space_from_later_bridge();
	test_insert_bitmap_extends_both_ends_of_one_range();
	test_insert_bitmap_preserves_ranges_between_and_after_new_runs();
	test_insert_bitmap_already_present_succeeds_at_capacity();
	test_insert_bitmap_partial_insert_reuses_slot_freed_by_merge();
	test_insert_bitmap_partial_insert_keeps_lowest_whole_runs();
	test_insert_bitmap_full_set_still_extends_existing_range();
	test_insert_bitmap_partial_insert_preserves_higher_merged_range();
	test_remove_range_splits_and_shifts_the_suffix();
	test_remove_preserves_range_when_split_cannot_fit();
	test_remove_range_trims_both_sides_and_erases_middle();
	test_remove_range_erases_all_ranges();
	test_remove_absent_values_succeeds();
	test_remove_range_rejects_invalid_intervals();
	test_contains_range_requires_unbroken_coverage();
	test_intersects_includes_touching_endpoints();
	test_find_copies_containing_range();
	test_find_failure_preserves_output();
	test_iter_next_visits_ranges_in_order();
	test_clear_preserves_bounds_and_storage();
	test_signed_limits_merge_and_trim();
	test_unsigned_full_domain_splits_at_extremes();
	return 0;
}
