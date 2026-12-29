/**
 * @file
 * @brief Checks the same fixed-node range operations on both balanced trees.
 */
#include <lwc/rangeset.h>

#undef NDEBUG
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef TEST_RANGESET_AVLTREE
#define LWC_TEMPLATE LWC_RANGESET_AVLTREE(int_set, int)
#else
#define LWC_TEMPLATE LWC_RANGESET_RBTREE(int_set, int)
#endif
#include <lwc/template.h>

/* Invalid bounds and missing nodes must leave the existing [1, 1] intact. */
static void test_init_rejects_invalid_bounds_and_storage(void) {
	int_set set = LWC_RANGESET_TMPL_INITIALIZER;
	int_set_node nodes[1];
	bool success;

	success = int_set_init(&set, nodes, 1, 1, 1);
	assert(success);
	success = int_set_insert(&set, 1);
	assert(success);

	success = int_set_init(&set, nodes, 1, 2, 1);
	assert(!success);
	success = int_set_init(&set, NULL, 1, 1, 2);
	assert(!success);
	success = int_set_init(&set, nodes, 0, 1, 2);
	assert(!success);
	assert(int_set_is_complete(&set));
}

/* A full pool can still grow [2, 2] to [1, 3] and accept duplicate values. */
static void test_extend_and_repeat_in_full_pool(void) {
	int_set set;
	int_set_node nodes[1];
	bool success;

	success = int_set_init(&set, nodes, 1, 1, 4);
	assert(success);
	assert(!int_set_is_complete(&set));
	success = int_set_insert(&set, 2);
	assert(success);
	assert(!int_set_is_complete(&set));

	success = int_set_insert(&set, 4);
	assert(!success);
	success = int_set_insert(&set, 1);
	assert(success);
	assert(!int_set_is_complete(&set));
	success = int_set_insert_range(&set, 2, 3);
	assert(success);
	success = int_set_insert(&set, 2);
	assert(success);
	assert(int_set_contains_range(&set, 1, 3));
	assert(!int_set_contains(&set, 4));
}

/* [1, 1] [5, 5] -> [1, 2] [5, 5]. Removing the gap leaves both intact. */
static void test_extend_and_remove_before_a_separate_successor(void) {
	int_set set;
	int_set_node nodes[2];
	bool success;

	success = int_set_init(&set, nodes, 2, 1, 5);
	assert(success);
	success = int_set_insert(&set, 1);
	assert(success);
	success = int_set_insert(&set, 5);
	assert(success);

	success = int_set_insert(&set, 2);
	assert(success);
	success = int_set_remove_range(&set, 3, 4);
	assert(success);

	assert(int_set_contains_range(&set, 1, 2));
	assert(!int_set_intersects(&set, 3, 4));
	assert(int_set_contains(&set, 5));
}

/* [1, 2] [4, 4] [6, 8] -> [1, 8] -> [1, 2] [4, 4] [6, 8] reuses both nodes. */
static void test_merge_returns_nodes_for_splits(void) {
	int_set set;
	int_set_node nodes[3];
	int_set_range found;
	bool success;

	success = int_set_init(&set, nodes, 3, 1, 8);
	assert(success);
	success = int_set_insert(&set, 4);
	assert(success);
	success = int_set_insert_range(&set, 6, 8);
	assert(success);
	success = int_set_insert_range(&set, 1, 2);
	assert(success);

	success = int_set_insert_range(&set, 3, 6);
	assert(success);
	assert(int_set_is_complete(&set));

	success = int_set_remove(&set, 3);
	assert(success);
	success = int_set_remove(&set, 5);
	assert(success);
	assert(int_set_contains_range(&set, 1, 2));
	assert(!int_set_intersects(&set, 3, 3));
	assert(int_set_contains(&set, 4));
	assert(!int_set_contains(&set, 5));
	success = int_set_find(&set, 7, &found);
	assert(success);
	assert(found.first == 6 && found.last == 8);
}

/* No node is available for the right half, so [1, 3] stays complete. */
static void test_failed_split_keeps_original_range(void) {
	int_set set;
	int_set_node nodes[1];
	bool success;

	success = int_set_init(&set, nodes, 1, 1, 3);
	assert(success);
	success = int_set_insert_range(&set, 1, 3);
	assert(success);

	success = int_set_remove(&set, 2);

	assert(!success);
	assert(int_set_is_complete(&set));
}

/* [0, 2] [4, 4] [6, 8] -> [0, 1] [7, 8] trims both edges and erases the middle. */
static void test_remove_across_ranges_and_iterate(void) {
	int_set set;
	int_set_node nodes[3];
	int_set_iter iter;
	const int_set_range* range;
	bool success;

	success = int_set_init(&set, nodes, 3, 0, 9);
	assert(success);
	success = int_set_insert_range(&set, 0, 2);
	assert(success);
	success = int_set_insert(&set, 4);
	assert(success);
	success = int_set_insert_range(&set, 6, 8);
	assert(success);

	success = int_set_remove_range(&set, 2, 6);

	assert(success);
	assert(!int_set_intersects(&set, 2, 6));
	assert(int_set_intersects(&set, -1, 0));
	assert(!int_set_intersects(&set, 9, 10));
	int_set_get_iter(&set, &iter);
	range = int_set_iter_next(&iter);
	assert(range != NULL && range->first == 0 && range->last == 1);
	range = int_set_iter_next(&iter);
	assert(range != NULL && range->first == 7 && range->last == 8);
	range = int_set_iter_next(&iter);
	assert(range == NULL);
}

/* A separate run at 1 fits only after 5 joins [4, 4] and [6, 6]. Drop 8. */
static void test_bitmap_merges_before_using_last_free_node(void) {
	int_set set;
	int_set_node nodes[2];
	const uint32_t bits[] = { 0x91 };
	bool success;

	success = int_set_init(&set, nodes, 2, 1, 8);
	assert(success);
	success = int_set_insert(&set, 4);
	assert(success);
	success = int_set_insert(&set, 6);
	assert(success);

	success = int_set_insert_bitmap(&set, 1, bits, 8);

	assert(!success);
	assert(int_set_contains(&set, 1));
	assert(int_set_contains_range(&set, 4, 6));
	assert(!int_set_contains(&set, 8));
}

/* The high bit of one word and the low bit of the next form one run at INT_MAX. */
static void test_bitmap_crosses_word_boundary_at_upper_limit(void) {
	int_set set;
	int_set_node nodes[1];
	const uint32_t bits[] = { UINT32_C(0x80000000), UINT32_MAX };
	bool success;

	success = int_set_init(&set, nodes, 1, INT_MIN, INT_MAX);
	assert(success);

	success = int_set_insert_bitmap(&set, INT_MAX - 32, bits, 33);
	assert(success);
	assert(int_set_contains_range(&set, INT_MAX - 1, INT_MAX));

	success = int_set_insert_range(&set, INT_MIN, INT_MAX - 2);
	assert(success);
	assert(int_set_is_complete(&set));
}

/* Removing the last node, then removing an absent value, leaves an empty tree. */
static void test_remove_only_node_and_repeat(void) {
	int_set set;
	int_set_node nodes[1];
	bool success;

	success = int_set_init(&set, nodes, 1, -1, 1);
	assert(success);
	success = int_set_insert(&set, 0);
	assert(success);

	success = int_set_remove(&set, 0);
	assert(success);
	success = int_set_remove(&set, 0);
	assert(success);
	assert(!int_set_intersects(&set, -1, 1));
}

/* Clear a root with two children, then fill the same three nodes again. */
static void test_clear_recycles_entire_tree(void) {
	int_set set;
	int_set_node nodes[3];
	const uint32_t bits[] = { 0x15 };
	bool success;

	success = int_set_init(&set, nodes, 3, -2, 2);
	assert(success);
	success = int_set_insert_bitmap(&set, -2, bits, 5);
	assert(success);

	int_set_clear(&set);

	assert(!int_set_intersects(&set, -2, 2));
	success = int_set_insert_bitmap(&set, -2, bits, 5);
	assert(success);
	assert(int_set_contains(&set, -2));
	assert(int_set_contains(&set, 0));
	assert(int_set_contains(&set, 2));
}

int main(void) {
	test_init_rejects_invalid_bounds_and_storage();
	test_extend_and_repeat_in_full_pool();
	test_extend_and_remove_before_a_separate_successor();
	test_merge_returns_nodes_for_splits();
	test_failed_split_keeps_original_range();
	test_remove_across_ranges_and_iterate();
	test_bitmap_merges_before_using_last_free_node();
	test_bitmap_crosses_word_boundary_at_upper_limit();
	test_remove_only_node_and_repeat();
	test_clear_recycles_entire_tree();
	return 0;
}
