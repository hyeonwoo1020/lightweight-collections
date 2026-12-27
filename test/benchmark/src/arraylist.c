#include "benchmark.h"

#include <lwc/arraylist.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(int_list, int)
#include <lwc/template.h>

static int_list list;
static int* slots[ITEM_COUNT];
static int values[ITEM_COUNT];
static unsigned int indices[ITEM_COUNT];
static int* found[ITEM_COUNT];
static int* removed[ITEM_COUNT];

/* Append pointers in index order. */
static void add_last(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		int_list_add_last(&list, &values[i]);
	}
}

/* Read each position once in a fixed shuffled order. */
static void get_at(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		found[i] = int_list_get_at(&list, indices[i]);
	}
}

/* Repeatedly replace the first entry with the last one. */
static void swap_remove_first(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		removed[i] = int_list_swap_remove_at(&list, 0);
	}
}

/* For [0, 1, 2, 3], successive removals return 0, 3, 2, 1. */
static void check_order(void) {
	size_t i;

	assert(int_list_is_empty(&list));
	for(i = 0; i < ITEM_COUNT; i++) {
		assert(found[i] == &values[indices[i]]);
	}

	assert(removed[0] == &values[0]);
	for(i = 1; i < ITEM_COUNT; i++) {
		assert(removed[i] == &values[ITEM_COUNT - i]);
	}
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = "arraylist.add_last", .run = add_last },
		{ .name = "arraylist.get_at", .run = get_at },
		{ .name = "arraylist.swap_remove_at", .run = swap_remove_first, .check = check_order }
	};
	bool initialized;

	initialized = int_list_init(&list, slots, ITEM_COUNT);
	assert(initialized);
	benchmark_shuffle(indices);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
