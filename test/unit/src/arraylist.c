/**
 * @file
 * @brief Checks indexed access, contiguous storage and the two removal orders.
 */
#include <lwc/arraylist.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Start with [] and leave both caller-owned slots untouched. */
static void test_init_preserves_slots_and_starts_empty(void) {
	struct lwc_arraylist list;
	int old = 9;
	void* items[2] = { &old, &old };
	bool initialized;

	initialized = lwc_arraylist_init(&list, items, 2);

	assert(initialized);
	assert(lwc_arraylist_get_capacity(&list) == 2);
	assert(lwc_arraylist_get_count(&list) == 0);
	assert(lwc_arraylist_is_empty(&list));
	assert(!lwc_arraylist_is_full(&list));
	assert(lwc_arraylist_get_first(&list) == NULL);
	assert(lwc_arraylist_get_last(&list) == NULL);
	assert(lwc_arraylist_get_at(&list, 0) == NULL);
	assert(items[0] == &old && items[1] == &old);
}

/* Reinitialization with a missing array must preserve [1]. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 1, .count = 1 };
	bool initialized;

	initialized = lwc_arraylist_init(&list, NULL, 2);

	assert(!initialized);
	assert(lwc_arraylist_get_capacity(&list) == 1);
	assert(lwc_arraylist_get_first(&list) == &one);
}

/* A zero capacity must leave [1] in the original array. */
static void test_init_rejects_zero_capacity(void) {
	int one = 1;
	void* items[1] = { &one };
	void* other[1];
	struct lwc_arraylist list = { .items = items, .capacity = 1, .count = 1 };
	bool initialized;

	initialized = lwc_arraylist_init(&list, other, 0);

	assert(!initialized);
	assert(lwc_arraylist_get_capacity(&list) == 1);
	assert(lwc_arraylist_get_first(&list) == &one);
}

/* Neither end of [] can be removed. The stale slot must be ignored. */
static void test_remove_from_empty_list_returns_null(void) {
	int old = 7;
	void* items[1] = { &old };
	struct lwc_arraylist list = { .items = items, .capacity = 1 };
	void* first;
	void* last;

	first = lwc_arraylist_remove_first(&list);
	last = lwc_arraylist_remove_last(&list);

	assert(first == NULL);
	assert(last == NULL);
	assert(lwc_arraylist_is_empty(&list));
	assert(items[0] == &old);
}

/* Extend [2] at both ends to [1, 2, 3] with no holes in the array. */
static void test_add_first_and_last_fill_contiguous_slots(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { &two };
	struct lwc_arraylist list = { .items = items, .capacity = 3, .count = 1 };
	bool added;

	added = lwc_arraylist_add_first(&list, &one);
	assert(added);
	added = lwc_arraylist_add_last(&list, &three);

	assert(added);
	assert(lwc_arraylist_is_full(&list));
	assert(lwc_arraylist_get_first(&list) == &one);
	assert(lwc_arraylist_get_last(&list) == &three);
	assert(items[0] == &one && items[1] == &two && items[2] == &three);
}

/* Insert 2 into [1, 3, 4]. The overlapping shift must produce [1, 2, 3, 4]. */
static void test_insert_at_shifts_the_suffix_right(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* items[4] = { &one, &three, &four };
	struct lwc_arraylist list = { .items = items, .capacity = 4, .count = 3 };
	bool inserted;

	inserted = lwc_arraylist_insert_at(&list, 1, &two);

	assert(inserted);
	assert(lwc_arraylist_get_count(&list) == 4);
	assert(items[0] == &one && items[1] == &two);
	assert(items[2] == &three && items[3] == &four);
}

/* Insert at count to append 2 to [1] and obtain [1, 2]. */
static void test_insert_at_count_appends(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 2, .count = 1 };
	bool inserted;

	inserted = lwc_arraylist_insert_at(&list, 1, &two);

	assert(inserted);
	assert(lwc_arraylist_get_count(&list) == 2);
	assert(items[0] == &one && items[1] == &two);
}

/* Inserting past count would leave a hole. Preserve [1] and both free slots. */
static void test_insert_at_rejects_index_past_count(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 3, .count = 1 };
	bool inserted;

	inserted = lwc_arraylist_insert_at(&list, 2, &two);

	assert(!inserted);
	assert(lwc_arraylist_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL && items[2] == NULL);
}

/* Reject a NULL insertion before 1 without shifting [1]. */
static void test_insert_at_rejects_null(void) {
	int one = 1;
	void* items[2] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 2, .count = 1 };
	bool inserted;

	inserted = lwc_arraylist_insert_at(&list, 0, NULL);

	assert(!inserted);
	assert(lwc_arraylist_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL);
}

/* A full one-slot list must reject insertion before its only entry. */
static void test_insert_at_preserves_full_list(void) {
	int one = 1;
	int two = 2;
	void* items[1] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 1, .count = 1 };
	bool inserted;

	inserted = lwc_arraylist_insert_at(&list, 0, &two);

	assert(!inserted);
	assert(lwc_arraylist_get_count(&list) == 1);
	assert(items[0] == &one);
}

/* Replacing 2 in a full [1, 2] gives [1, 3] without changing the count. */
static void test_set_at_replaces_an_entry_when_full(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[2] = { &one, &two };
	struct lwc_arraylist list = { .items = items, .capacity = 2, .count = 2 };
	bool replaced;

	replaced = lwc_arraylist_set_at(&list, 1, &three);

	assert(replaced);
	assert(lwc_arraylist_get_count(&list) == 2);
	assert(lwc_arraylist_get_at(&list, 0) == &one);
	assert(lwc_arraylist_get_at(&list, 1) == &three);
}

/* Replacing the entry in [1] with NULL must fail without modifying it. */
static void test_set_at_rejects_null(void) {
	int one = 1;
	void* items[1] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 1, .count = 1 };
	bool replaced;

	replaced = lwc_arraylist_set_at(&list, 0, NULL);

	assert(!replaced);
	assert(lwc_arraylist_get_at(&list, 0) == &one);
}

/* Index 1 is free in [1]. A replacement there must not append 2. */
static void test_set_at_rejects_index_equal_to_count(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 2, .count = 1 };
	bool replaced;

	replaced = lwc_arraylist_set_at(&list, 1, &two);

	assert(!replaced);
	assert(lwc_arraylist_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL);
}

/* Remove 2 from [1, 2, 3, 4] in order to obtain [1, 3, 4]. */
static void test_remove_at_shifts_the_suffix_left(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* items[4] = { &one, &two, &three, &four };
	struct lwc_arraylist list = { .items = items, .capacity = 4, .count = 4 };
	void* removed;

	removed = lwc_arraylist_remove_at(&list, 1);

	assert(removed == &two);
	assert(lwc_arraylist_get_count(&list) == 3);
	assert(items[0] == &one && items[1] == &three && items[2] == &four);
	assert(items[3] == NULL);
}

/* Swap removal of 2 from [1, 2, 3, 4] moves 4 to its slot, giving [1, 4, 3]. */
static void test_swap_remove_at_fills_gap_with_last_entry(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* items[4] = { &one, &two, &three, &four };
	struct lwc_arraylist list = { .items = items, .capacity = 4, .count = 4 };
	void* removed;

	removed = lwc_arraylist_swap_remove_at(&list, 1);

	assert(removed == &two);
	assert(lwc_arraylist_get_count(&list) == 3);
	assert(items[0] == &one && items[1] == &four && items[2] == &three);
	assert(items[3] == NULL);
}

/* Removing the only entry by swap takes [1] to [] and clears its slot. */
static void test_swap_remove_at_handles_the_only_entry(void) {
	int one = 1;
	void* items[1] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 1, .count = 1 };
	void* removed;

	removed = lwc_arraylist_swap_remove_at(&list, 0);

	assert(removed == &one);
	assert(lwc_arraylist_is_empty(&list));
	assert(items[0] == NULL);
}

/* Neither removal mode may use the free slot after [1]. */
static void test_removal_rejects_index_equal_to_count(void) {
	int one = 1;
	void* items[2] = { &one };
	struct lwc_arraylist list = { .items = items, .capacity = 2, .count = 1 };
	void* ordered;
	void* unordered;

	ordered = lwc_arraylist_remove_at(&list, 1);
	unordered = lwc_arraylist_swap_remove_at(&list, 1);

	assert(ordered == NULL && unordered == NULL);
	assert(lwc_arraylist_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL);
}

/* Remove the endpoints from [1, 2, 3] and leave [2] in slot zero. */
static void test_remove_first_and_last_keep_entries_contiguous(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { &one, &two, &three };
	struct lwc_arraylist list = { .items = items, .capacity = 3, .count = 3 };
	void* first;
	void* last;

	first = lwc_arraylist_remove_first(&list);
	last = lwc_arraylist_remove_last(&list);

	assert(first == &one && last == &three);
	assert(lwc_arraylist_get_count(&list) == 1);
	assert(items[0] == &two && items[1] == NULL && items[2] == NULL);
}

/* Clear [1, 2] to [] in place without overwriting either slot. */
static void test_clear_preserves_slots_and_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	struct lwc_arraylist list = { .items = items, .capacity = 2, .count = 2 };

	lwc_arraylist_clear(&list);

	assert(lwc_arraylist_is_empty(&list));
	assert(lwc_arraylist_get_capacity(&list) == 2);
	assert(lwc_arraylist_get_at(&list, 0) == NULL);
	assert(items[0] == &one && items[1] == &two);
}

/* Visit [2, 1, 2] in index order, including both occurrences of 2. */
static void test_iterator_preserves_duplicates_and_stays_exhausted(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &two, &one, &two };
	struct lwc_arraylist list = { .items = items, .capacity = 3, .count = 3 };
	struct lwc_arraylist_iter iter;
	void* entry;

	lwc_arraylist_get_iter(&list, &iter);

	entry = lwc_arraylist_iter_next(&iter);
	assert(entry == &two);
	entry = lwc_arraylist_iter_next(&iter);
	assert(entry == &one);
	entry = lwc_arraylist_iter_next(&iter);
	assert(entry == &two);
	entry = lwc_arraylist_iter_next(&iter);
	assert(entry == NULL);
	entry = lwc_arraylist_iter_next(&iter);
	assert(entry == NULL);
}

int main(void) {
	test_init_preserves_slots_and_starts_empty();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_remove_from_empty_list_returns_null();
	test_add_first_and_last_fill_contiguous_slots();
	test_insert_at_shifts_the_suffix_right();
	test_insert_at_count_appends();
	test_insert_at_rejects_index_past_count();
	test_insert_at_rejects_null();
	test_insert_at_preserves_full_list();
	test_set_at_replaces_an_entry_when_full();
	test_set_at_rejects_null();
	test_set_at_rejects_index_equal_to_count();
	test_remove_at_shifts_the_suffix_left();
	test_swap_remove_at_fills_gap_with_last_entry();
	test_swap_remove_at_handles_the_only_entry();
	test_removal_rejects_index_equal_to_count();
	test_remove_first_and_last_keep_entries_contiguous();
	test_clear_preserves_slots_and_capacity();
	test_iterator_preserves_duplicates_and_stays_exhausted();
	return 0;
}
