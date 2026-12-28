#include "benchmark.h"

#include <lwc/arraylist.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(int_list, int*)
#include <lwc/template.h>

static int_list list;
static int* slots[MAX_ITEM_COUNT];
static int values[MAX_ITEM_COUNT];
static unsigned int indices[MAX_ITEM_COUNT];
static int* found[MAX_ITEM_COUNT];
static int* removed[MAX_ITEM_COUNT];

/* Append pointers in index order. */
static void add_last(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_list_add_last(&list, &values[i]);
	}
}

/* Read each position once in a fixed shuffled order. */
static void get_at(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		found[i] = *int_list_get_at(&list, indices[i]);
	}
}

/* Repeatedly replace the first entry with the last one. */
static void swap_remove_first(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		int_list_swap_remove_at(&list, 0, &removed[i]);
	}
}

/* For [0, 1, 2, 3], successive removals return 0, 3, 2, 1. */
static void check_order(size_t item_count) {
	size_t i;

	assert(int_list_is_empty(&list));
	for(i = 0; i < item_count; i++) {
		assert(found[i] == &values[indices[i]]);
	}

	assert(removed[0] == &values[0]);
	for(i = 1; i < item_count; i++) {
		assert(removed[i] == &values[item_count - i]);
	}
}

void benchmark_suite(size_t item_count) {
	struct benchmark steps[] = {
		{ .name = "arraylist.add_last", .run = add_last },
		{ .name = "arraylist.get_at", .run = get_at },
		{ .name = "arraylist.swap_remove_at", .run = swap_remove_first, .check = check_order }
	};
	bool initialized;

	initialized = int_list_init(&list, slots, item_count);
	assert(initialized);
	benchmark_shuffle(indices, item_count);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "default");
}
