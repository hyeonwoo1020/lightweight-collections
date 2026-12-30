/**
 * @file
 * @brief Checks indexed access and both removal orders for pointers and structures.
 */
#include <lwc/arraylist.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct event {
	int id;
};

#define LWC_TEMPLATE LWC_ARRAYLIST(event_list, struct event)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating an array list"
#endif

#define LWC_TEMPLATE LWC_ARRAYLIST(pointer_list, void*)
#include <lwc/template.h>

/* Start with [] and leave both caller-owned slots untouched. */
static void test_init_preserves_slots_and_starts_empty(void) {
	pointer_list list;
	int old = 9;
	void* items[2] = { &old, &old };
	void* item = &old;
	bool initialized;
	bool found;

	initialized = pointer_list_init(&list, items, 2);

	assert(initialized);
	assert(pointer_list_get_capacity(&list) == 2);
	assert(pointer_list_get_count(&list) == 0);
	assert(pointer_list_is_empty(&list));
	assert(!pointer_list_is_full(&list));
	found = pointer_list_get_first(&list, &item);
	assert(!found);
	assert(item == &old);
	found = pointer_list_get_last(&list, &item);
	assert(!found);
	assert(item == &old);
	found = pointer_list_get_at(&list, 0, &item);
	assert(!found);
	assert(item == &old);
	assert(items[0] == &old && items[1] == &old);
}

/* Reinitialization with a missing array must preserve [1]. */
static void test_init_rejects_null_array(void) {
	int one = 1;
	void* items[1] = { &one };
	pointer_list list = { .items = items, .capacity = 1, .count = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_list_init(&list, NULL, 2);

	assert(!initialized);
	assert(pointer_list_get_capacity(&list) == 1);
	found = pointer_list_get_first(&list, &item);
	assert(found);
	assert(item == &one);
}

/* A zero capacity must leave [1] in the original array. */
static void test_init_rejects_zero_capacity(void) {
	int one = 1;
	void* items[1] = { &one };
	void* other[1];
	pointer_list list = { .items = items, .capacity = 1, .count = 1 };
	void* item;
	bool initialized;
	bool found;

	initialized = pointer_list_init(&list, other, 0);

	assert(!initialized);
	assert(pointer_list_get_capacity(&list) == 1);
	found = pointer_list_get_first(&list, &item);
	assert(found);
	assert(item == &one);
}

/* Neither end of [] can be removed. The stale slot must be ignored. */
static void test_remove_from_empty_list_preserves_outputs(void) {
	int old = 7;
	void* items[1] = { &old };
	pointer_list list = { .items = items, .capacity = 1 };
	void* first = &old;
	void* last = &old;
	bool success;

	success = pointer_list_remove_first(&list, &first);
	assert(!success);
	success = pointer_list_remove_last(&list, &last);

	assert(!success);
	assert(first == &old);
	assert(last == &old);
	assert(pointer_list_is_empty(&list));
	assert(items[0] == &old);
}

/* All endpoint operations on [] must ignore unused slots. */
static void test_empty_list_has_no_endpoints(void) {
	event_list list;
	struct event items[1];
	struct event first = { .id = 7 };
	struct event last = { .id = 7 };
	struct event item = { .id = 99 };
	bool initialized;
	bool success;
	bool found;

	initialized = event_list_init(&list, items, 1);
	assert(initialized);

	success = event_list_remove_first(&list, &first);
	assert(!success);
	success = event_list_remove_last(&list, &last);

	assert(!success);
	assert(first.id == 7);
	assert(last.id == 7);
	assert(event_list_is_empty(&list));
	assert(!event_list_is_full(&list));
	found = event_list_get_first(&list, &item);
	assert(!found);
	assert(item.id == 99);
	found = event_list_get_last(&list, &item);
	assert(!found);
	assert(item.id == 99);
	found = event_list_get_at(&list, 0, &item);
	assert(!found);
	assert(item.id == 99);
}

/* A lookup without an output must fail and leave [1] intact. */
static void test_getters_reject_null_output(void) {
	struct event items[1] = { { 1 } };
	event_list list = { .items = items, .capacity = 1, .count = 1 };
	bool first;
	bool last;
	bool indexed;

	first = event_list_get_first(&list, NULL);
	last = event_list_get_last(&list, NULL);
	indexed = event_list_get_at(&list, 0, NULL);

	assert(!first);
	assert(!last);
	assert(!indexed);
	assert(event_list_get_count(&list) == 1);
	assert(items[0].id == 1);
}

/* Extend [2] at both ends to [1, 2, 3] with no holes in the array. */
static void test_add_first_and_last_fill_contiguous_slots(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { &two };
	pointer_list list = { .items = items, .capacity = 3, .count = 1 };
	void* item;
	bool added;
	bool found;

	added = pointer_list_add_first(&list, &one);
	assert(added);
	added = pointer_list_add_last(&list, &three);

	assert(added);
	assert(pointer_list_is_full(&list));
	found = pointer_list_get_first(&list, &item);
	assert(found);
	assert(item == &one);
	found = pointer_list_get_last(&list, &item);
	assert(found);
	assert(item == &three);
	assert(items[0] == &one && items[1] == &two && items[2] == &three);
}

/* A full [1] rejects a second entry without overwriting 1. */
static void test_add_last_rejects_full_list(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[1] = { one };
	event_list list = { .items = items, .capacity = 1, .count = 1 };
	struct event item;
	bool added;
	bool found;

	added = event_list_add_last(&list, two);

	assert(!added);
	assert(event_list_is_full(&list));
	found = event_list_get_at(&list, 0, &item);
	assert(found);
	assert(item.id == 1);
}

/* Insert 2 into [1, 3, 4]. The overlapping shift must produce [1, 2, 3, 4]. */
static void test_insert_at_shifts_the_suffix_right(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* items[4] = { &one, &three, &four };
	pointer_list list = { .items = items, .capacity = 4, .count = 3 };
	bool inserted;

	inserted = pointer_list_insert_at(&list, 1, &two);

	assert(inserted);
	assert(pointer_list_get_count(&list) == 4);
	assert(items[0] == &one && items[1] == &two);
	assert(items[2] == &three && items[3] == &four);
}

/* Check every occupied slot as [3] -> [1, 3] -> [1, 3, 4] -> [1, 2, 3, 4]. */
static void test_mixed_insertions_keep_all_entries_contiguous(void) {
	pointer_list list;
	void* items[4] = {0};
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	bool initialized;
	bool inserted;

	initialized = pointer_list_init(&list, items, 4);
	assert(initialized);

	inserted = pointer_list_add_last(&list, &three);

	assert(inserted);
	assert(list.count == 1);
	assert(items[0] == &three);

	inserted = pointer_list_add_first(&list, &one);

	assert(inserted);
	assert(list.count == 2);
	assert(items[0] == &one && items[1] == &three);

	inserted = pointer_list_add_last(&list, &four);

	assert(inserted);
	assert(list.count == 3);
	assert(items[0] == &one && items[1] == &three && items[2] == &four);

	inserted = pointer_list_insert_at(&list, 1, &two);

	assert(inserted);
	assert(list.count == 4);
	assert(items[0] == &one && items[1] == &two);
	assert(items[2] == &three && items[3] == &four);
}

/* Insert at count to append 2 to [1] and obtain [1, 2]. */
static void test_insert_at_count_appends(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one };
	pointer_list list = { .items = items, .capacity = 2, .count = 1 };
	bool inserted;

	inserted = pointer_list_insert_at(&list, 1, &two);

	assert(inserted);
	assert(pointer_list_get_count(&list) == 2);
	assert(items[0] == &one && items[1] == &two);
}

/* Inserting past count would leave a hole. Preserve [1] and both free slots. */
static void test_insert_at_rejects_index_past_count(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &one };
	pointer_list list = { .items = items, .capacity = 3, .count = 1 };
	bool inserted;

	inserted = pointer_list_insert_at(&list, 2, &two);

	assert(!inserted);
	assert(pointer_list_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL && items[2] == NULL);
}

/* Inserting NULL before 1 shifts [1] to [NULL, 1]. */
static void test_insert_at_accepts_null(void) {
	int one = 1;
	void* items[2] = { &one };
	pointer_list list = { .items = items, .capacity = 2, .count = 1 };
	void* item = &one;
	bool inserted;
	bool found;

	inserted = pointer_list_insert_at(&list, 0, NULL);

	assert(inserted);
	assert(pointer_list_get_count(&list) == 2);
	found = pointer_list_get_at(&list, 0, &item);
	assert(found);
	assert(item == NULL);
	assert(items[0] == NULL && items[1] == &one);
}

/* A full one-slot list must reject insertion before its only entry. */
static void test_insert_at_preserves_full_list(void) {
	int one = 1;
	int two = 2;
	void* items[1] = { &one };
	pointer_list list = { .items = items, .capacity = 1, .count = 1 };
	bool inserted;

	inserted = pointer_list_insert_at(&list, 0, &two);

	assert(!inserted);
	assert(pointer_list_get_count(&list) == 1);
	assert(items[0] == &one);
}

/* Replacing 2 in a full [1, 2] gives [1, 3] without changing the count. */
static void test_set_at_replaces_an_entry_when_full(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[2] = { &one, &two };
	pointer_list list = { .items = items, .capacity = 2, .count = 2 };
	void* item;
	bool replaced;
	bool found;

	replaced = pointer_list_set_at(&list, 1, &three);

	assert(replaced);
	assert(pointer_list_get_count(&list) == 2);
	found = pointer_list_get_at(&list, 0, &item);
	assert(found);
	assert(item == &one);
	found = pointer_list_get_at(&list, 1, &item);
	assert(found);
	assert(item == &three);
}

/* A valid replacement in full [1, 2] may produce duplicate values [1, 1]. */
static void test_set_at_allows_duplicates_in_a_full_list(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[2] = { one, two };
	event_list list = { .items = items, .capacity = 2, .count = 2 };
	bool replaced;

	replaced = event_list_set_at(&list, 1, one);

	assert(replaced);
	assert(event_list_get_count(&list) == 2);
	assert(items[0].id == 1 && items[1].id == 1);
}

/* Replacing 1 with NULL keeps its slot occupied. */
static void test_set_at_accepts_null(void) {
	int one = 1;
	void* items[1] = { &one };
	pointer_list list = { .items = items, .capacity = 1, .count = 1 };
	void* item = &one;
	bool replaced;
	bool found;

	replaced = pointer_list_set_at(&list, 0, NULL);

	assert(replaced);
	found = pointer_list_get_at(&list, 0, &item);
	assert(found);
	assert(item == NULL);
	assert(items[0] == NULL);
}

/* Index 1 is free in [1]. A replacement there must not append 2. */
static void test_set_at_rejects_index_equal_to_count(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one };
	pointer_list list = { .items = items, .capacity = 2, .count = 1 };
	bool replaced;

	replaced = pointer_list_set_at(&list, 1, &two);

	assert(!replaced);
	assert(pointer_list_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL);
}

/* Removing 10 shifts [10, 20, 30] to [20, 30]. The copy of 20 must survive the shift. */
static void test_get_at_preserves_copy_after_shift(void) {
	struct event items[3] = { { 10 }, { 20 }, { 30 } };
	event_list list = { .items = items, .capacity = 3, .count = 3 };
	struct event item;
	bool found;
	bool removed;

	found = event_list_get_at(&list, 1, &item);
	assert(found);
	assert(item.id == 20);

	removed = event_list_remove_first(&list, NULL);

	assert(removed);
	assert(items[1].id == 30);
	assert(item.id == 20);
}

/* Remove 2 from [1, 2, 3, 4] in order to obtain [1, 3, 4]. */
static void test_remove_at_shifts_the_suffix_left(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* items[4] = { &one, &two, &three, &four };
	pointer_list list = { .items = items, .capacity = 4, .count = 4 };
	void* removed;
	bool success;

	success = pointer_list_remove_at(&list, 1, &removed);

	assert(success);
	assert(removed == &two);
	assert(pointer_list_get_count(&list) == 3);
	assert(items[0] == &one && items[1] == &three && items[2] == &four);
}

/* Ordered removal shifts [1, 2, 3, 4] to [1, 3, 4]. */
static void test_remove_at_preserves_order(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event four = { .id = 4 };
	struct event items[4] = { one, two, three, four };
	event_list list = { .items = items, .capacity = 4, .count = 4 };
	struct event removed;
	bool success;

	success = event_list_remove_at(&list, 1, &removed);

	assert(success);
	assert(removed.id == 2);
	assert(event_list_get_count(&list) == 3);
	assert(items[0].id == 1 && items[1].id == 3 && items[2].id == 4);
}

/* Discard 2 from [1, 2, 3] while preserving the order [1, 3]. */
static void test_remove_at_discards_output_and_shifts_entries(void) {
	struct event items[3] = { { 1 }, { 2 }, { 3 } };
	event_list list = { .items = items, .capacity = 3, .count = 3 };
	bool removed;

	removed = event_list_remove_at(&list, 1, NULL);

	assert(removed);
	assert(event_list_get_count(&list) == 2);
	assert(items[0].id == 1 && items[1].id == 3);
}

/* Swap removal of 2 from [1, 2, 3, 4] moves 4 to its slot, giving [1, 4, 3]. */
static void test_swap_remove_at_fills_gap_with_last_entry(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	int four = 4;
	void* items[4] = { &one, &two, &three, &four };
	pointer_list list = { .items = items, .capacity = 4, .count = 4 };
	void* removed;
	bool success;

	success = pointer_list_swap_remove_at(&list, 1, &removed);

	assert(success);
	assert(removed == &two);
	assert(pointer_list_get_count(&list) == 3);
	assert(items[0] == &one && items[1] == &four && items[2] == &three);
}

/* Swap removal moves 4 into the gap in [1, 2, 3, 4], giving [1, 4, 3]. */
static void test_swap_remove_at_moves_last_entry(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event four = { .id = 4 };
	struct event items[4] = { one, two, three, four };
	event_list list = { .items = items, .capacity = 4, .count = 4 };
	struct event removed;
	bool success;

	success = event_list_swap_remove_at(&list, 1, &removed);

	assert(success);
	assert(removed.id == 2);
	assert(event_list_get_count(&list) == 3);
	assert(items[0].id == 1 && items[1].id == 4 && items[2].id == 3);
}

/* Removing the only entry by swap takes [1] to [] without shifting entries. */
static void test_swap_remove_at_handles_the_only_entry(void) {
	int one = 1;
	void* items[1] = { &one };
	pointer_list list = { .items = items, .capacity = 1, .count = 1 };
	void* removed;
	void* item = &one;
	bool success;
	bool found;

	success = pointer_list_swap_remove_at(&list, 0, &removed);

	assert(success);
	assert(removed == &one);
	assert(pointer_list_is_empty(&list));
	found = pointer_list_get_at(&list, 0, &item);
	assert(!found);
	assert(item == &one);
}

/* Discard 1 from [1, 2, 3] and fill the gap with 3 to obtain [3, 2]. */
static void test_swap_remove_at_discards_output_and_fills_gap(void) {
	struct event items[3] = { { 1 }, { 2 }, { 3 } };
	event_list list = { .items = items, .capacity = 3, .count = 3 };
	bool removed;

	removed = event_list_swap_remove_at(&list, 0, NULL);

	assert(removed);
	assert(event_list_get_count(&list) == 2);
	assert(items[0].id == 3 && items[1].id == 2);
}

/* Neither removal mode may use the free slot after [1]. */
static void test_removal_rejects_index_equal_to_count(void) {
	int one = 1;
	void* items[2] = { &one };
	pointer_list list = { .items = items, .capacity = 2, .count = 1 };
	void* ordered = &one;
	void* unordered = &one;
	bool success;

	success = pointer_list_remove_at(&list, 1, &ordered);
	assert(!success);
	success = pointer_list_swap_remove_at(&list, 1, &unordered);

	assert(!success);
	assert(ordered == &one && unordered == &one);
	assert(pointer_list_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL);
}

/* Swap removal cannot use the free slot after [1]. */
static void test_swap_remove_at_rejects_unused_slot(void) {
	struct event one = { .id = 1 };
	struct event items[2] = { one };
	event_list list = { .items = items, .capacity = 2, .count = 1 };
	struct event removed = { .id = 7 };
	bool success;

	success = event_list_swap_remove_at(&list, 1, &removed);

	assert(!success);
	assert(removed.id == 7);
	assert(event_list_get_count(&list) == 1);
	assert(items[0].id == 1 && items[1].id == 0);
}

/* Remove the endpoints from [1, 2, 3] and leave [2] in slot zero. */
static void test_remove_first_and_last_keep_entries_contiguous(void) {
	int one = 1;
	int two = 2;
	int three = 3;
	void* items[3] = { &one, &two, &three };
	pointer_list list = { .items = items, .capacity = 3, .count = 3 };
	void* first;
	void* last;
	bool success;

	success = pointer_list_remove_first(&list, &first);
	assert(success);
	success = pointer_list_remove_last(&list, &last);

	assert(success);
	assert(first == &one && last == &three);
	assert(pointer_list_get_count(&list) == 1);
	assert(items[0] == &two);
}

/* Add entries at both ends of [2], then remove 1 and 3 to recover [2]. */
static void test_endpoint_operations_preserve_middle_entry(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event items[3] = { two };
	event_list list = { .items = items, .capacity = 3, .count = 1 };
	struct event first;
	struct event last;
	struct event item;
	bool added;
	bool success;
	bool found;

	added = event_list_add_first(&list, one);
	assert(added);
	added = event_list_add_last(&list, three);
	assert(added);
	found = event_list_get_first(&list, &item);
	assert(found);
	assert(item.id == 1);
	found = event_list_get_last(&list, &item);
	assert(found);
	assert(item.id == 3);

	success = event_list_remove_first(&list, &first);
	assert(success);
	success = event_list_remove_last(&list, &last);

	assert(success);
	assert(first.id == 1 && last.id == 3);
	assert(event_list_get_count(&list) == 1);
	assert(items[0].id == 2);
}

/* Clear [1, 2] to [] in place without overwriting either slot. */
static void test_clear_preserves_slots_and_capacity(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &two };
	pointer_list list = { .items = items, .capacity = 2, .count = 2 };
	void* item = &one;
	bool found;

	pointer_list_clear(&list);

	assert(pointer_list_is_empty(&list));
	assert(pointer_list_get_capacity(&list) == 2);
	found = pointer_list_get_at(&list, 0, &item);
	assert(!found);
	assert(item == &one);
	assert(items[0] == &one && items[1] == &two);
}

/* Clear [1] without writing to its slot, then append 2 to the empty list. */
static void test_clear_preserves_capacity_for_reuse(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[1] = { one };
	event_list list = { .items = items, .capacity = 1, .count = 1 };
	struct event item;
	bool added;
	bool found;

	event_list_clear(&list);

	assert(event_list_is_empty(&list));
	assert(event_list_get_capacity(&list) == 1);
	assert(items[0].id == 1);
	added = event_list_add_last(&list, two);
	assert(added);
	found = event_list_get_first(&list, &item);
	assert(found);
	assert(item.id == 2);
}

/* Visit [2, 1, 2] in index order, including both occurrences of 2. */
static void test_iterator_preserves_duplicates_and_stays_exhausted(void) {
	int one = 1;
	int two = 2;
	void* items[3] = { &two, &one, &two };
	pointer_list list = { .items = items, .capacity = 3, .count = 3 };
	pointer_list_iter iter;
	void** entry;

	pointer_list_get_iter(&list, &iter);

	entry = pointer_list_iter_next(&iter);
	assert(entry == &items[0]);
	entry = pointer_list_iter_next(&iter);
	assert(entry == &items[1]);
	entry = pointer_list_iter_next(&iter);
	assert(entry == &items[2]);
	entry = pointer_list_iter_next(&iter);
	assert(entry == NULL);
	entry = pointer_list_iter_next(&iter);
	assert(entry == NULL);
}

/* Replacing the first pointer in [1, 1] leaves the second slot pointing to 1. */
static void test_iterator_replaces_one_of_two_equal_pointers(void) {
	int one = 1;
	int two = 2;
	void* items[2] = { &one, &one };
	pointer_list list = { .items = items, .capacity = 2, .count = 2 };
	pointer_list_iter iter;
	void** slot;
	void* item;
	bool found;

	pointer_list_get_iter(&list, &iter);
	slot = pointer_list_iter_next(&iter);
	assert(slot == &items[0]);

	*slot = &two;

	slot = pointer_list_iter_next(&iter);
	assert(slot == &items[1]);
	assert(*slot == &one);
	slot = pointer_list_iter_next(&iter);
	assert(slot == NULL);
	assert(pointer_list_get_count(&list) == 2);
	found = pointer_list_get_at(&list, 0, &item);
	assert(found);
	assert(item == &two);
}

/* After visiting 1 in [1, 2], set_at replaces 2 with 3 for the same iterator. */
static void test_set_at_updates_the_next_slot_of_an_active_iterator(void) {
	struct event items[2] = { { 1 }, { 2 } };
	event_list list = { .items = items, .capacity = 2, .count = 2 };
	struct event three = { .id = 3 };
	event_list_iter iter;
	struct event* slot;
	bool replaced;

	event_list_get_iter(&list, &iter);
	slot = event_list_iter_next(&iter);
	assert(slot == &items[0]);

	replaced = event_list_set_at(&list, 1, three);

	assert(replaced);
	assert(event_list_get_count(&list) == 2);
	slot = event_list_iter_next(&iter);
	assert(slot == &items[1]);
	assert(slot->id == 3);
	slot = event_list_iter_next(&iter);
	assert(slot == NULL);
}

/* Insert 2 between two copies of 1 and visit [1, 2, 1] in index order. */
static void test_foreach_visits_all_entries_after_middle_insertion(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[3] = { one, one };
	event_list list = { .items = items, .capacity = 3, .count = 2 };
	struct event* event;
	struct event visited[3];
	size_t count = 0;
	bool inserted;

	inserted = event_list_insert_at(&list, 1, two);
	assert(inserted);

	LWC_FOREACH(event_list, &list, event) {
		assert(count < 3);
		visited[count++] = *event;
	}

	assert(count == 3);
	assert(visited[0].id == 1 && visited[1].id == 2 && visited[2].id == 1);
}

int main(void) {
	test_init_preserves_slots_and_starts_empty();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_remove_from_empty_list_preserves_outputs();
	test_empty_list_has_no_endpoints();
	test_getters_reject_null_output();
	test_add_first_and_last_fill_contiguous_slots();
	test_add_last_rejects_full_list();
	test_insert_at_shifts_the_suffix_right();
	test_mixed_insertions_keep_all_entries_contiguous();
	test_insert_at_count_appends();
	test_insert_at_rejects_index_past_count();
	test_insert_at_accepts_null();
	test_insert_at_preserves_full_list();
	test_set_at_replaces_an_entry_when_full();
	test_set_at_allows_duplicates_in_a_full_list();
	test_set_at_accepts_null();
	test_set_at_rejects_index_equal_to_count();
	test_get_at_preserves_copy_after_shift();
	test_remove_at_shifts_the_suffix_left();
	test_remove_at_preserves_order();
	test_remove_at_discards_output_and_shifts_entries();
	test_swap_remove_at_fills_gap_with_last_entry();
	test_swap_remove_at_moves_last_entry();
	test_swap_remove_at_handles_the_only_entry();
	test_swap_remove_at_discards_output_and_fills_gap();
	test_removal_rejects_index_equal_to_count();
	test_swap_remove_at_rejects_unused_slot();
	test_remove_first_and_last_keep_entries_contiguous();
	test_endpoint_operations_preserve_middle_entry();
	test_clear_preserves_slots_and_capacity();
	test_clear_preserves_capacity_for_reuse();
	test_iterator_preserves_duplicates_and_stays_exhausted();
	test_iterator_replaces_one_of_two_equal_pointers();
	test_set_at_updates_the_next_slot_of_an_active_iterator();
	test_foreach_visits_all_entries_after_middle_insertion();

	return 0;
}
