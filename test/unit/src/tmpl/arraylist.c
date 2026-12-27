/**
 * @file
 * @brief Checks typed list operations with caller-owned item pointers.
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

/* The list must reject a missing pointer array. */
static void test_init_rejects_null_array(void) {
	event_list list;
	bool initialized;

	initialized = event_list_init(&list, NULL, 1);

	assert(!initialized);
}

/* The list must reject zero capacity even when storage is available. */
static void test_init_rejects_zero_capacity(void) {
	event_list list;
	void* items[1];
	bool initialized;

	initialized = event_list_init(&list, items, 0);

	assert(!initialized);
}

/* All endpoint operations on [] must ignore unused slots. */
static void test_empty_list_has_no_endpoints(void) {
	event_list list;
	void* items[1];
	struct event* first;
	struct event* last;
	bool initialized;

	initialized = event_list_init(&list, items, 1);
	assert(initialized);

	first = event_list_remove_first(&list);
	last = event_list_remove_last(&list);

	assert(first == NULL && last == NULL);
	assert(event_list_is_empty(&list));
	assert(!event_list_is_full(&list));
	assert(event_list_get_first(&list) == NULL);
	assert(event_list_get_last(&list) == NULL);
	assert(event_list_get_at(&list, 0) == NULL);
}

/* Inserting NULL before [1] must preserve the original slot. */
static void test_add_first_rejects_null(void) {
	struct event one = { .id = 1 };
	void* items[2] = { &one };
	event_list list = { .list = { .items = items, .capacity = 2, .count = 1 } };
	bool added;

	added = event_list_add_first(&list, NULL);

	assert(!added);
	assert(event_list_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL);
}

/* Index 2 leaves a gap after [1], so inserting 2 there must fail. */
static void test_insert_at_rejects_index_past_count(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	void* items[3] = { &one };
	event_list list = { .list = { .items = items, .capacity = 3, .count = 1 } };
	bool inserted;

	inserted = event_list_insert_at(&list, 2, &two);

	assert(!inserted);
	assert(event_list_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL && items[2] == NULL);
}

/* A full [1] rejects a second entry without overwriting 1. */
static void test_add_last_rejects_full_list(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	void* items[1] = { &one };
	event_list list = { .list = { .items = items, .capacity = 1, .count = 1 } };
	bool added;

	added = event_list_add_last(&list, &two);

	assert(!added);
	assert(event_list_is_full(&list));
	assert(event_list_get_at(&list, 0) == &one);
}

/* Add entries at both ends of [2], then remove 1 and 3 to recover [2]. */
static void test_endpoint_operations_preserve_middle_entry(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	void* items[3] = { &two };
	event_list list = { .list = { .items = items, .capacity = 3, .count = 1 } };
	struct event* first;
	struct event* last;
	bool added;

	added = event_list_add_first(&list, &one);
	assert(added);
	added = event_list_add_last(&list, &three);
	assert(added);
	assert(event_list_get_first(&list) == &one);
	assert(event_list_get_last(&list) == &three);

	first = event_list_remove_first(&list);
	last = event_list_remove_last(&list);

	assert(first == &one && last == &three);
	assert(event_list_get_count(&list) == 1);
	assert(items[0] == &two && items[1] == NULL && items[2] == NULL);
}

/* A valid replacement in full [1, 2] may produce duplicate pointers [1, 1]. */
static void test_set_at_allows_duplicates_in_a_full_list(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	void* items[2] = { &one, &two };
	event_list list = { .list = { .items = items, .capacity = 2, .count = 2 } };
	bool replaced;

	replaced = event_list_set_at(&list, 1, &one);

	assert(replaced);
	assert(event_list_get_count(&list) == 2);
	assert(items[0] == &one && items[1] == &one);
}

/* A NULL replacement must leave [1] in place. */
static void test_set_at_rejects_null(void) {
	struct event one = { .id = 1 };
	void* items[1] = { &one };
	event_list list = { .list = { .items = items, .capacity = 1, .count = 1 } };
	bool replaced;

	replaced = event_list_set_at(&list, 0, NULL);

	assert(!replaced);
	assert(event_list_get_first(&list) == &one);
}

/* Replacing entry 1 of [1] must fail even though the slot exists. */
static void test_set_at_rejects_unused_slot(void) {
	struct event one = { .id = 1 };
	void* items[2] = { &one };
	event_list list = { .list = { .items = items, .capacity = 2, .count = 1 } };
	bool replaced;

	replaced = event_list_set_at(&list, 1, &one);

	assert(!replaced);
	assert(event_list_get_count(&list) == 1);
	assert(items[1] == NULL);
}

/* Ordered removal shifts [1, 2, 3, 4] to [1, 3, 4]. */
static void test_remove_at_preserves_order(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event four = { .id = 4 };
	void* items[4] = { &one, &two, &three, &four };
	event_list list = { .list = { .items = items, .capacity = 4, .count = 4 } };
	struct event* removed;

	removed = event_list_remove_at(&list, 1);

	assert(removed == &two);
	assert(event_list_get_count(&list) == 3);
	assert(items[0] == &one && items[1] == &three && items[2] == &four);
}

/* Swap removal moves 4 into the gap in [1, 2, 3, 4], giving [1, 4, 3]. */
static void test_swap_remove_at_moves_last_entry(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	struct event three = { .id = 3 };
	struct event four = { .id = 4 };
	void* items[4] = { &one, &two, &three, &four };
	event_list list = { .list = { .items = items, .capacity = 4, .count = 4 } };
	struct event* removed;

	removed = event_list_swap_remove_at(&list, 1);

	assert(removed == &two);
	assert(event_list_get_count(&list) == 3);
	assert(items[0] == &one && items[1] == &four && items[2] == &three);
}

/* Swap removal cannot use the free slot after [1]. */
static void test_swap_remove_at_rejects_unused_slot(void) {
	struct event one = { .id = 1 };
	void* items[2] = { &one };
	event_list list = { .list = { .items = items, .capacity = 2, .count = 1 } };
	struct event* removed;

	removed = event_list_swap_remove_at(&list, 1);

	assert(removed == NULL);
	assert(event_list_get_count(&list) == 1);
	assert(items[0] == &one && items[1] == NULL);
}

/* Insert 2 between two copies of 1 and visit [1, 2, 1] in index order. */
static void test_foreach_visits_all_entries_after_middle_insertion(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	void* items[3] = { &one, &one };
	event_list list = { .list = { .items = items, .capacity = 3, .count = 2 } };
	struct event* event;
	struct event* visited[3];
	size_t count = 0;
	bool inserted;

	inserted = event_list_insert_at(&list, 1, &two);
	assert(inserted);

	LWC_FOREACH(event_list, &list, event) {
		assert(count < 3);
		visited[count++] = event;
	}

	assert(count == 3);
	assert(visited[0] == &one && visited[1] == &two && visited[2] == &one);
}

/* Clear [1] without writing to its slot, then append 2 to the empty list. */
static void test_clear_preserves_capacity_for_reuse(void) {
	struct event one = { .id = 1 };
	struct event two = { .id = 2 };
	void* items[1] = { &one };
	event_list list = { .list = { .items = items, .capacity = 1, .count = 1 } };
	bool added;

	event_list_clear(&list);

	assert(event_list_is_empty(&list));
	assert(event_list_get_capacity(&list) == 1);
	assert(items[0] == &one);
	added = event_list_add_last(&list, &two);
	assert(added);
	assert(event_list_get_first(&list) == &two);
}

int main(void) {
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_empty_list_has_no_endpoints();
	test_add_first_rejects_null();
	test_insert_at_rejects_index_past_count();
	test_add_last_rejects_full_list();
	test_endpoint_operations_preserve_middle_entry();
	test_set_at_allows_duplicates_in_a_full_list();
	test_set_at_rejects_null();
	test_set_at_rejects_unused_slot();
	test_remove_at_preserves_order();
	test_swap_remove_at_moves_last_entry();
	test_swap_remove_at_rejects_unused_slot();
	test_foreach_visits_all_entries_after_middle_insertion();
	test_clear_preserves_capacity_for_reuse();
	return 0;
}
