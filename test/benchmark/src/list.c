#include "benchmark.h"

#if defined(BENCHMARK_LINKEDLIST)
#include <lwc/linkedlist.h>
#elif defined(BENCHMARK_FORWARDLIST)
#include <lwc/forwardlist.h>
#endif

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Use identical traversal and update loops for both list types. */
#if defined(BENCHMARK_LINKEDLIST)
struct item {
	struct lwc_linkedlist_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#elif defined(BENCHMARK_FORWARDLIST)
struct item {
	struct lwc_forwardlist_node node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(item_list, struct item, node)
#endif
#include <lwc/template.h>

static item_list list;
static struct item items[ITEM_COUNT];
static struct item* visited[ITEM_COUNT];
static struct item* removed[ITEM_COUNT];

/* Append nodes in array order to an empty list. */
static void add_last(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		item_list_add_last(&list, &items[i]);
	}
}

/* Visit each node once from head to tail. */
static void traverse(void) {
	item_list_iter iter;
	size_t i;

	item_list_get_iter(&list, &iter);
	for(i = 0; i < ITEM_COUNT; i++) {
		visited[i] = item_list_iter_next(&iter);
	}
}

/* Remove nodes from the head until the list is empty again. */
static void remove_first(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		removed[i] = item_list_remove_first(&list);
	}
}

static void check_order(void) {
	size_t i;

	assert(item_list_is_empty(&list));
	for(i = 0; i < ITEM_COUNT; i++) {
		assert(visited[i] == &items[i]);
		assert(removed[i] == &items[i]);
	}
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = BENCHMARK_NAME ".add_last", .run = add_last },
		{ .name = BENCHMARK_NAME ".iter_next", .run = traverse },
		{ .name = BENCHMARK_NAME ".remove_first", .run = remove_first, .check = check_order }
	};

	item_list_init(&list);
	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
