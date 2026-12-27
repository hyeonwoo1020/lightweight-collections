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
static struct item items[MAX_ITEM_COUNT];
static unsigned int order[MAX_ITEM_COUNT];
static struct item* visited[MAX_ITEM_COUNT];
static struct item* removed[MAX_ITEM_COUNT];

/* Use the same index lookup for sequential and shuffled node addresses. */
static void add_last(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		item_list_add_last(&list, &items[order[i]]);
	}
}

/* Visit each node once from head to tail. */
static void traverse(size_t item_count) {
	item_list_iter iter;
	size_t i;

	item_list_get_iter(&list, &iter);
	for(i = 0; i < item_count; i++) {
		visited[i] = item_list_iter_next(&iter);
	}
}

/* Remove nodes from the head until the list is empty again. */
static void remove_first(size_t item_count) {
	size_t i;

	for(i = 0; i < item_count; i++) {
		removed[i] = item_list_remove_first(&list);
	}
}

static void check_order(size_t item_count) {
	size_t i;

	assert(item_list_is_empty(&list));
	for(i = 0; i < item_count; i++) {
		assert(visited[i] == &items[order[i]]);
		assert(removed[i] == &items[order[i]]);
	}
}

void benchmark_suite(size_t item_count) {
	struct benchmark steps[] = {
		{ .name = BENCHMARK_NAME ".add_last", .run = add_last },
		{ .name = BENCHMARK_NAME ".iter_next", .run = traverse },
		{ .name = BENCHMARK_NAME ".remove_first", .run = remove_first, .check = check_order }
	};
	size_t i;

	item_list_init(&list);
	for(i = 0; i < item_count; i++) {
		order[i] = (unsigned int)i;
	}

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "sequential");

	benchmark_shuffle(order, item_count);
	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]), item_count, "shuffled");
}
