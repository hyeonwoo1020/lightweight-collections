#include "benchmark.h"

#include <lwc/tree.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

struct item {
	struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(item_tree, struct item, node)
#include <lwc/template.h>

static item_tree tree;
static item_tree_iter iter;
static struct item root;
static struct item children[ITEM_COUNT];
static struct item* visited[ITEM_COUNT];

/* Build one level of siblings beneath a permanent root. */
static void add_children(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		item_tree_add_last_child(&tree, &root, &children[i]);
	}
}

/* Consume the root before timing the ITEM_COUNT child visits. */
static void check_preorder_root(void) {
	struct item* first;

	item_tree_get_iter(&tree, &iter);
	first = item_tree_iter_next(&iter);
	assert(first == &root);
}

/* Visit each child once in preorder. */
static void traverse_children(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		visited[i] = item_tree_iter_next(&iter);
	}
}

static void check_order(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		assert(visited[i] == &children[i]);
	}
}

/* Detach the children in insertion order, leaving the root in place. */
static void detach_children(void) {
	size_t i;

	for(i = 0; i < ITEM_COUNT; i++) {
		item_tree_detach(&tree, &children[i]);
	}
}

static void check_root(void) {
	assert(item_tree_get_root(&tree) == &root);
	assert(item_tree_is_leaf(&root));
}

int main(void) {
	struct benchmark steps[] = {
		{ .name = "tree.add_last_child", .run = add_children, .check = check_preorder_root },
		{ .name = "tree.iter_next", .run = traverse_children, .check = check_order },
		{ .name = "tree.detach", .run = detach_children, .check = check_root }
	};
	bool attached;

	item_tree_init(&tree);
	attached = item_tree_set_root(&tree, &root);
	assert(attached);

	benchmark_run(steps, sizeof(steps) / sizeof(steps[0]));
	return 0;
}
