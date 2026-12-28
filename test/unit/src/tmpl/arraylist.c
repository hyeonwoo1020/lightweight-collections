/**
 * @file
 * @brief Checks typed list operations with structure values.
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

/* The list must reject a missing array. */
static void test_init_rejects_null_array(void) {
	event_list list;
	bool initialized;

	initialized = event_list_init(&list, NULL, 1);

	assert(!initialized);
}

/* The list must reject zero capacity even when storage is available. */
static void test_init_rejects_zero_capacity(void) {
	event_list list;
	struct event items[1];
	bool initialized;

	initialized = event_list_init(&list, items, 0);

	assert(!initialized);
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

/* Index 2 leaves a gap after [1], so inserting 2 there must fail. */
static void test_insert_at_rejects_index_past_count(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event items[3] = { one };
	event_list list = { .items = items, .capacity = 3, .count = 1 };
	bool inserted;

	inserted = event_list_insert_at(&list, 2, two);

	assert(!inserted);
	assert(event_list_get_count(&list) == 1);
	assert(items[0].id == 1 && items[1].id == 0 && items[2].id == 0);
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

/* Replacing entry 1 of [1] must fail even though the slot exists. */
static void test_set_at_rejects_unused_slot(void) {
	struct event one = { .id = 1 };
	struct event items[2] = { one };
	event_list list = { .items = items, .capacity = 2, .count = 1 };
	bool replaced;

	replaced = event_list_set_at(&list, 1, one);

	assert(!replaced);
	assert(event_list_get_count(&list) == 1);
	assert(items[1].id == 0);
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

int main(void) {
	test_getters_reject_null_output();
	test_get_at_preserves_copy_after_shift();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_empty_list_has_no_endpoints();
	test_remove_at_discards_output_and_shifts_entries();
	test_insert_at_rejects_index_past_count();
	test_add_last_rejects_full_list();
	test_endpoint_operations_preserve_middle_entry();
	test_set_at_allows_duplicates_in_a_full_list();
	test_swap_remove_at_discards_output_and_fills_gap();
	test_set_at_rejects_unused_slot();
	test_remove_at_preserves_order();
	test_swap_remove_at_moves_last_entry();
	test_swap_remove_at_rejects_unused_slot();
	test_foreach_visits_all_entries_after_middle_insertion();
	test_clear_preserves_capacity_for_reuse();
	return 0;
}
