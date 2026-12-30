/**
 * @file
 * @brief Verifies binary heap order, slot ownership and node indices with fixed inputs.
 */
#include <lwc/heap.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdint.h>

struct item {
	struct lwc_heap_node node;
	int key;
};

#define LWC_TEMPLATE LWC_HEAP(item_heap, struct item, node, LWC_KEY_INT(key))
#include <lwc/template.h>

/* Initialization starts at [] and ignores any old pointers in the array. */
static void test_init_starts_empty_without_overwriting_slots(void) {
	item_heap heap;
	struct lwc_heap_node old;
	struct lwc_heap_node* nodes[2] = { &old, &old };
	bool initialized;

	initialized = item_heap_init(&heap, nodes, 2);

	assert(initialized);
	assert(heap.nodes == nodes);
	assert(item_heap_get_capacity(&heap) == 2);
	assert(item_heap_get_count(&heap) == 0);
	assert(item_heap_is_empty(&heap));
	assert(!item_heap_is_full(&heap));
	assert(item_heap_get_top(&heap) == NULL);
	assert(nodes[0] == &old);
	assert(nodes[1] == &old);
}

/* A missing array leaves the existing heap [1] untouched. */
static void test_init_rejects_null_array(void) {
	struct item one = { .key = 1 };
	struct lwc_heap_node* nodes[1] = { &one.node };
	item_heap heap = { .nodes = nodes, .capacity = 1, .count = 1 };
	bool initialized;

	initialized = item_heap_init(&heap, NULL, 2);

	assert(!initialized);
	assert(heap.nodes == nodes);
	assert(item_heap_get_capacity(&heap) == 1);
	assert(item_heap_get_count(&heap) == 1);
	assert(item_heap_get_top(&heap) == &one);
}

/* Zero capacity must leave the existing heap [1] intact. */
static void test_init_rejects_zero_capacity(void) {
	struct item one = { .key = 1 };
	struct lwc_heap_node* nodes[1] = { &one.node };
	item_heap heap = { .nodes = nodes, .capacity = 1, .count = 1 };
	bool initialized;

	initialized = item_heap_init(&heap, nodes, 0);

	assert(!initialized);
	assert(item_heap_get_capacity(&heap) == 1);
	assert(item_heap_get_count(&heap) == 1);
	assert(item_heap_get_top(&heap) == &one);
}

/* Check slots and indices through [2] -> [2, 4] -> [2, 4, 3] -> [1, 2, 3, 4]. */
static void test_insert_moves_new_minimum_up_two_levels(void) {
	item_heap heap;
	struct lwc_heap_node* nodes[4] = {0};
	struct item one = { .key = 1 };
	struct item two = { .node.index = SIZE_MAX, .key = 2 };
	struct item three = { .key = 3 };
	struct item four = { .key = 4 };
	bool initialized;
	bool inserted;

	initialized = item_heap_init(&heap, nodes, 4);
	assert(initialized);

	inserted = item_heap_insert(&heap, &two);

	assert(inserted);
	assert(item_heap_get_count(&heap) == 1);
	assert(nodes[0] == &two.node && two.node.index == 0);

	inserted = item_heap_insert(&heap, &four);

	assert(inserted);
	assert(item_heap_get_count(&heap) == 2);
	assert(nodes[0] == &two.node && two.node.index == 0);
	assert(nodes[1] == &four.node && four.node.index == 1);

	inserted = item_heap_insert(&heap, &three);

	assert(inserted);
	assert(item_heap_get_count(&heap) == 3);
	assert(nodes[0] == &two.node && two.node.index == 0);
	assert(nodes[1] == &four.node && four.node.index == 1);
	assert(nodes[2] == &three.node && three.node.index == 2);

	inserted = item_heap_insert(&heap, &one);

	assert(inserted);
	assert(item_heap_get_count(&heap) == 4);
	assert(item_heap_is_full(&heap));
	assert(nodes[0] == &one.node && one.node.index == 0);
	assert(nodes[1] == &two.node && two.node.index == 1);
	assert(nodes[2] == &three.node && three.node.index == 2);
	assert(nodes[3] == &four.node && four.node.index == 3);
}

/* Inserting 1 into a full [2] must preserve both the heap and the candidate. */
static void test_insert_full_keeps_candidate_index_and_heap_unchanged(void) {
	struct item two = { .node.index = 0, .key = 2 };
	struct item one = { .node.index = 9, .key = 1 };
	struct lwc_heap_node* nodes[1] = { &two.node };
	item_heap heap = { .nodes = nodes, .capacity = 1, .count = 1 };
	bool inserted;

	inserted = item_heap_insert(&heap, &one);

	assert(!inserted);
	assert(item_heap_get_count(&heap) == 1);
	assert(nodes[0] == &two.node && two.node.index == 0);
	assert(one.node.index == 9);
}

/* Popping [] returns NULL without reading an unused slot. */
static void test_pop_empty_returns_null(void) {
	struct lwc_heap_node* nodes[1];
	item_heap heap = { .nodes = nodes, .capacity = 1, .count = 0 };
	struct item* popped;

	popped = item_heap_pop(&heap);

	assert(popped == NULL);
	assert(item_heap_get_count(&heap) == 0);
}

/* Popping [1] empties the heap and detaches its sole node. */
static void test_pop_only_node_empties_heap(void) {
	struct item one = { .node.index = 0, .key = 1 };
	struct lwc_heap_node* nodes[1] = { &one.node };
	item_heap heap = { .nodes = nodes, .capacity = 1, .count = 1 };
	struct item* popped;

	popped = item_heap_pop(&heap);

	assert(popped == &one);
	assert(one.node.index == SIZE_MAX);
	assert(nodes[0] == NULL);
	assert(item_heap_is_empty(&heap));
	assert(!item_heap_is_full(&heap));
}

/* Pop 1 from [1, 3, 2, 4]. The smaller right child moves up to yield [2, 3, 4]. */
static void test_pop_promotes_smaller_right_child(void) {
	struct item one = { .node.index = 0, .key = 1 };
	struct item three = { .node.index = 1, .key = 3 };
	struct item two = { .node.index = 2, .key = 2 };
	struct item four = { .node.index = 3, .key = 4 };
	struct lwc_heap_node* nodes[4] = { &one.node, &three.node, &two.node, &four.node };
	item_heap heap = { .nodes = nodes, .capacity = 4, .count = 4 };
	struct item* popped;

	popped = item_heap_pop(&heap);

	assert(popped == &one);
	assert(one.node.index == SIZE_MAX);
	assert(item_heap_get_count(&heap) == 3);
	assert(nodes[0] == &two.node && two.node.index == 0);
	assert(nodes[1] == &three.node && three.node.index == 1);
	assert(nodes[2] == &four.node && four.node.index == 2);
	assert(nodes[3] == NULL);
}

/* Removing the last node changes [1, 2] to [1] without moving the root. */
static void test_remove_last_node_preserves_root(void) {
	struct item one = { .node.index = 0, .key = 1 };
	struct item two = { .node.index = 1, .key = 2 };
	struct lwc_heap_node* nodes[2] = { &one.node, &two.node };
	item_heap heap = { .nodes = nodes, .capacity = 2, .count = 2 };

	item_heap_remove(&heap, &two);

	assert(item_heap_get_count(&heap) == 1);
	assert(nodes[0] == &one.node && one.node.index == 0);
	assert(nodes[1] == NULL);
	assert(two.node.index == SIZE_MAX);
}

/* Removing 5 from [1, 4, 2, 5, 6, 3] moves 3 above 4, giving [1, 3, 2, 4, 6]. */
static void test_remove_leaf_moves_replacement_above_parent(void) {
	struct item one = { .node.index = 0, .key = 1 };
	struct item four = { .node.index = 1, .key = 4 };
	struct item two = { .node.index = 2, .key = 2 };
	struct item five = { .node.index = 3, .key = 5 };
	struct item six = { .node.index = 4, .key = 6 };
	struct item three = { .node.index = 5, .key = 3 };
	struct lwc_heap_node* nodes[6] = {
		&one.node, &four.node, &two.node, &five.node, &six.node, &three.node
	};
	item_heap heap = { .nodes = nodes, .capacity = 6, .count = 6 };

	item_heap_remove(&heap, &five);

	assert(item_heap_get_count(&heap) == 5);
	assert(nodes[0] == &one.node && one.node.index == 0);
	assert(nodes[1] == &three.node && three.node.index == 1);
	assert(nodes[2] == &two.node && two.node.index == 2);
	assert(nodes[3] == &four.node && four.node.index == 3);
	assert(nodes[4] == &six.node && six.node.index == 4);
	assert(nodes[5] == NULL);
	assert(five.node.index == SIZE_MAX);
}

/* Removing 2 from [1, 2, 3, 4, 5] leaves a single child under 5, giving [1, 4, 3, 5]. */
static void test_remove_internal_node_moves_replacement_below_only_child(void) {
	struct item one = { .node.index = 0, .key = 1 };
	struct item two = { .node.index = 1, .key = 2 };
	struct item three = { .node.index = 2, .key = 3 };
	struct item four = { .node.index = 3, .key = 4 };
	struct item five = { .node.index = 4, .key = 5 };
	struct lwc_heap_node* nodes[5] = { &one.node, &two.node, &three.node, &four.node, &five.node };
	item_heap heap = { .nodes = nodes, .capacity = 5, .count = 5 };

	item_heap_remove(&heap, &two);

	assert(item_heap_get_count(&heap) == 4);
	assert(nodes[0] == &one.node && one.node.index == 0);
	assert(nodes[1] == &four.node && four.node.index == 1);
	assert(nodes[2] == &three.node && three.node.index == 2);
	assert(nodes[3] == &five.node && five.node.index == 3);
	assert(nodes[4] == NULL);
	assert(two.node.index == SIZE_MAX);
}

/* Popping 1 from [1, 2, 3, 4, 5] moves 5 down two levels to give [2, 4, 3, 5]. */
static void test_pop_moves_replacement_down_two_levels(void) {
	struct item root = { .node.index = 0, .key = 1 };
	struct item two = { .node.index = 1, .key = 2 };
	struct item three = { .node.index = 2, .key = 3 };
	struct item four = { .node.index = 3, .key = 4 };
	struct item five = { .node.index = 4, .key = 5 };
	struct lwc_heap_node* nodes[5] = { &root.node, &two.node, &three.node, &four.node, &five.node };
	item_heap heap = { .nodes = nodes, .capacity = 5, .count = 5 };
	struct item* popped;

	popped = item_heap_pop(&heap);

	assert(popped == &root);
	assert(item_heap_get_count(&heap) == 4);
	assert(nodes[0] == &two.node && two.node.index == 0);
	assert(nodes[1] == &four.node && four.node.index == 1);
	assert(nodes[2] == &three.node && three.node.index == 2);
	assert(nodes[3] == &five.node && five.node.index == 3);
	assert(nodes[4] == NULL);
}

/* Popping 1 from [1, 3, 2] leaves the replacement 2 above 3 in [2, 3]. */
static void test_pop_keeps_replacement_above_larger_child(void) {
	struct item root = { .node.index = 0, .key = 1 };
	struct item three = { .node.index = 1, .key = 3 };
	struct item two = { .node.index = 2, .key = 2 };
	struct lwc_heap_node* nodes[3] = { &root.node, &three.node, &two.node };
	item_heap heap = { .nodes = nodes, .capacity = 3, .count = 3 };
	struct item* popped;

	popped = item_heap_pop(&heap);

	assert(popped == &root);
	assert(item_heap_get_count(&heap) == 2);
	assert(nodes[0] == &two.node && two.node.index == 0);
	assert(nodes[1] == &three.node && three.node.index == 1);
	assert(nodes[2] == NULL);
}

/* Raising the root key in [1, 2, 3, 4] to 5 gives [2, 4, 3, 5]. */
static void test_update_larger_root_key_moves_down_two_levels(void) {
	struct item root = { .node.index = 0, .key = 1 };
	struct item two = { .node.index = 1, .key = 2 };
	struct item three = { .node.index = 2, .key = 3 };
	struct item four = { .node.index = 3, .key = 4 };
	struct lwc_heap_node* nodes[4] = { &root.node, &two.node, &three.node, &four.node };
	item_heap heap = { .nodes = nodes, .capacity = 4, .count = 4 };

	root.key = 5;
	item_heap_update(&heap, &root);

	assert(item_heap_get_count(&heap) == 4);
	assert(nodes[0] == &two.node && two.node.index == 0);
	assert(nodes[1] == &four.node && four.node.index == 1);
	assert(nodes[2] == &three.node && three.node.index == 2);
	assert(nodes[3] == &root.node && root.node.index == 3);
}

/* Changing the root from 1 to 2 in [1, 3] preserves both positions in [2, 3]. */
static void test_update_root_stops_before_larger_child(void) {
	struct item root = { .node.index = 0, .key = 1 };
	struct item three = { .node.index = 1, .key = 3 };
	struct lwc_heap_node* nodes[2] = { &root.node, &three.node };
	item_heap heap = { .nodes = nodes, .capacity = 2, .count = 2 };

	root.key = 2;
	item_heap_update(&heap, &root);

	assert(nodes[0] == &root.node && root.node.index == 0);
	assert(nodes[1] == &three.node && three.node.index == 1);
}

/* Clearing [1, 2] gives [] while leaving the storage and old indices untouched. */
static void test_clear_resets_count_only(void) {
	struct item one = { .node.index = 0, .key = 1 };
	struct item two = { .node.index = 1, .key = 2 };
	struct lwc_heap_node* nodes[2] = { &one.node, &two.node };
	item_heap heap = { .nodes = nodes, .capacity = 2, .count = 2 };

	item_heap_clear(&heap);

	assert(item_heap_is_empty(&heap));
	assert(item_heap_get_top(&heap) == NULL);
	assert(item_heap_get_capacity(&heap) == 2);
	assert(nodes[0] == &one.node && one.node.index == 0);
	assert(nodes[1] == &two.node && two.node.index == 1);
}

/* Traversal of [1] stops before the unused slot and stays exhausted. */
static void test_iter_stops_at_count_and_stays_exhausted(void) {
	struct item one = { .key = 1 };
	struct lwc_heap_node old;
	struct lwc_heap_node* nodes[2] = { &one.node, &old };
	item_heap heap = { .nodes = nodes, .capacity = 2, .count = 1 };
	item_heap_iter iter;
	struct item* node;

	item_heap_get_iter(&heap, &iter);

	node = item_heap_iter_next(&iter);
	assert(node == &one);
	node = item_heap_iter_next(&iter);
	assert(node == NULL);
	node = item_heap_iter_next(&iter);
	assert(node == NULL);
}

int main(void) {
	test_init_starts_empty_without_overwriting_slots();
	test_init_rejects_null_array();
	test_init_rejects_zero_capacity();
	test_insert_moves_new_minimum_up_two_levels();
	test_insert_full_keeps_candidate_index_and_heap_unchanged();
	test_pop_empty_returns_null();
	test_pop_only_node_empties_heap();
	test_pop_promotes_smaller_right_child();
	test_remove_last_node_preserves_root();
	test_remove_leaf_moves_replacement_above_parent();
	test_remove_internal_node_moves_replacement_below_only_child();
	test_pop_moves_replacement_down_two_levels();
	test_pop_keeps_replacement_above_larger_child();
	test_update_larger_root_key_moves_down_two_levels();
	test_update_root_stops_before_larger_child();
	test_clear_resets_count_only();
	test_iter_stops_at_count_and_stays_exhausted();

	return 0;
}
