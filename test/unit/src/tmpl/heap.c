/**
 * @file
 * @brief Checks typed heap operations with embedded nodes and different key orders.
 */
#include <lwc/heap.h>

#undef NDEBUG
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>

struct item {
	int priority;
	const char* name;
	struct lwc_heap_node node;
	struct lwc_heap_node name_node;
};

static int descending(int a, int b) {
	return (a < b) - (a > b);
}

#define LWC_TEMPLATE LWC_HEAP(min_heap, struct item, node, LWC_KEY_INT(priority))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HEAP(max_heap, struct item, node, LWC_KEY_ORDERED(int, priority, descending))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HEAP(name_heap, struct item, name_node, \
	LWC_KEY_CUSTOM(const char*, name, strcmp, lwc_hash_str))
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a heap"
#endif

/* The typed initializer propagates failure for a missing node array. */
static void test_init_rejects_null_storage(void) {
	min_heap heap;
	bool initialized;

	initialized = min_heap_init(&heap, NULL, 1);

	assert(!initialized);
}

/* No item can be inspected or popped from []. */
static void test_empty_heap_returns_null(void) {
	min_heap heap;
	struct lwc_heap_node* nodes[2];
	struct item* popped;
	bool initialized;

	initialized = min_heap_init(&heap, nodes, 2);
	assert(initialized);

	popped = min_heap_pop(&heap);

	assert(popped == NULL);
	assert(min_heap_get_top(&heap) == NULL);
	assert(min_heap_get_capacity(&heap) == 2);
	assert(min_heap_get_count(&heap) == 0);
	assert(min_heap_is_empty(&heap));
	assert(!min_heap_is_full(&heap));
}

/* Inserting INT_MIN after INT_MAX gives [INT_MIN, INT_MAX] without overflow. */
static void test_min_heap_pops_smallest_signed_key_first(void) {
	min_heap heap;
	struct lwc_heap_node* nodes[2];
	struct item high = { .priority = INT_MAX };
	struct item low = { .priority = INT_MIN };
	struct item* popped;
	bool initialized;
	bool inserted;

	initialized = min_heap_init(&heap, nodes, 2);
	assert(initialized);
	inserted = min_heap_insert(&heap, &high);
	assert(inserted);
	inserted = min_heap_insert(&heap, &low);
	assert(inserted);
	assert(min_heap_get_top(&heap) == &low);
	assert(min_heap_get_count(&heap) == 2);

	popped = min_heap_pop(&heap);

	assert(popped == &low);
	assert(min_heap_get_top(&heap) == &high);
	assert(min_heap_get_count(&heap) == 1);
	assert(high.node.index == 0);
}

/* A second 2 fits in [2]. Removing the first item leaves only the second 2. */
static void test_equal_priorities_can_be_removed_by_identity(void) {
	min_heap heap;
	struct lwc_heap_node* nodes[2];
	struct item first = { .priority = 2 };
	struct item second = { .priority = 2 };
	bool initialized;
	bool inserted;

	initialized = min_heap_init(&heap, nodes, 2);
	assert(initialized);
	inserted = min_heap_insert(&heap, &first);
	assert(inserted);
	inserted = min_heap_insert(&heap, &second);
	assert(inserted);
	assert(min_heap_get_count(&heap) == 2);

	min_heap_remove(&heap, &first);

	assert(min_heap_get_top(&heap) == &second);
	assert(min_heap_get_count(&heap) == 1);
	assert(second.node.index == 0);
}

/* A full single-slot heap [2] rejects 1 even though it has higher priority. */
static void test_insert_full_returns_false(void) {
	min_heap heap;
	struct lwc_heap_node* nodes[1];
	struct item one = { .priority = 1 };
	struct item two = { .priority = 2 };
	bool initialized;
	bool inserted;

	initialized = min_heap_init(&heap, nodes, 1);
	assert(initialized);
	inserted = min_heap_insert(&heap, &two);
	assert(inserted);
	assert(min_heap_is_full(&heap));

	inserted = min_heap_insert(&heap, &one);

	assert(!inserted);
	assert(min_heap_get_top(&heap) == &two);
	assert(min_heap_get_count(&heap) == 1);
}

/* Remove 6 from [2, 4, 6] and reinsert it with key 1 to get [1, 4, 2]. */
static void test_reinsert_removed_leaf_with_smaller_key_promotes_it_to_root(void) {
	min_heap heap;
	struct lwc_heap_node* nodes[3];
	struct item two = { .priority = 2 };
	struct item four = { .priority = 4 };
	struct item leaf = { .priority = 6 };
	bool initialized;
	bool inserted;

	initialized = min_heap_init(&heap, nodes, 3);
	assert(initialized);
	inserted = min_heap_insert(&heap, &two);
	assert(inserted);
	inserted = min_heap_insert(&heap, &four);
	assert(inserted);
	inserted = min_heap_insert(&heap, &leaf);
	assert(inserted);

	min_heap_remove(&heap, &leaf);
	leaf.priority = 1;
	inserted = min_heap_insert(&heap, &leaf);

	assert(inserted);
	assert(min_heap_get_top(&heap) == &leaf);
	assert(leaf.node.index == 0);
	assert(four.node.index == 1);
	assert(two.node.index == 2);
	assert(min_heap_get_count(&heap) == 3);
}

/* Lowering 6 to 1 in a full [2, 6] promotes the leaf and gives [1, 2]. */
static void test_update_smaller_key_promotes_leaf_in_full_heap(void) {
	min_heap heap;
	struct lwc_heap_node* nodes[2];
	struct item two = { .priority = 2 };
	struct item leaf = { .priority = 6 };
	bool initialized;
	bool inserted;

	initialized = min_heap_init(&heap, nodes, 2);
	assert(initialized);
	inserted = min_heap_insert(&heap, &two);
	assert(inserted);
	inserted = min_heap_insert(&heap, &leaf);
	assert(inserted);

	leaf.priority = 1;
	min_heap_update(&heap, &leaf);

	assert(min_heap_get_top(&heap) == &leaf);
	assert(nodes[0] == &leaf.node && leaf.node.index == 0);
	assert(nodes[1] == &two.node && two.node.index == 1);
	assert(min_heap_get_count(&heap) == 2);
}

/* Clear [1, 2] and reinsert 2. Its old index 1 must be replaced by 0 in [2]. */
static void test_clear_allows_reuse_of_a_former_leaf(void) {
	min_heap heap;
	struct lwc_heap_node* nodes[2];
	struct item one = { .priority = 1 };
	struct item two = { .priority = 2 };
	bool initialized;
	bool inserted;

	initialized = min_heap_init(&heap, nodes, 2);
	assert(initialized);
	inserted = min_heap_insert(&heap, &one);
	assert(inserted);
	inserted = min_heap_insert(&heap, &two);
	assert(inserted);
	min_heap_clear(&heap);
	assert(min_heap_is_empty(&heap));

	inserted = min_heap_insert(&heap, &two);

	assert(inserted);
	assert(min_heap_get_top(&heap) == &two);
	assert(min_heap_get_count(&heap) == 1);
	assert(two.node.index == 0);
}

/* Visit [1, 3, 2] in array order without extracting the minimum. */
static void test_foreach_visits_array_order(void) {
	min_heap heap;
	struct lwc_heap_node* nodes[3];
	struct item one = { .priority = 1 };
	struct item two = { .priority = 2 };
	struct item three = { .priority = 3 };
	struct item* visited[3];
	struct item* item;
	size_t count = 0;
	bool initialized;
	bool inserted;

	initialized = min_heap_init(&heap, nodes, 3);
	assert(initialized);
	inserted = min_heap_insert(&heap, &one);
	assert(inserted);
	inserted = min_heap_insert(&heap, &three);
	assert(inserted);
	inserted = min_heap_insert(&heap, &two);
	assert(inserted);

	LWC_FOREACH(min_heap, &heap, item) {
		assert(count < 3);
		visited[count] = item;
		count++;
	}

	assert(count == 3);
	assert(visited[0] == &one);
	assert(visited[1] == &three);
	assert(visited[2] == &two);
	assert(item == NULL);
	assert(min_heap_get_count(&heap) == 3);
}

/* With descending order, popping [3, 2, 1] promotes 2 over the replacement 1. */
static void test_custom_descending_order_pops_largest_key_first(void) {
	max_heap heap;
	struct lwc_heap_node* nodes[3];
	struct item one = { .priority = 1 };
	struct item two = { .priority = 2 };
	struct item three = { .priority = 3 };
	struct item* popped;
	bool initialized;
	bool inserted;

	initialized = max_heap_init(&heap, nodes, 3);
	assert(initialized);
	inserted = max_heap_insert(&heap, &two);
	assert(inserted);
	inserted = max_heap_insert(&heap, &three);
	assert(inserted);
	inserted = max_heap_insert(&heap, &one);
	assert(inserted);
	assert(max_heap_get_top(&heap) == &three);

	popped = max_heap_pop(&heap);

	assert(popped == &three);
	assert(max_heap_get_top(&heap) == &two);
	assert(one.node.index == 1);
}

/* Inserting cat and dog gives [dog, cat] by priority and [cat, dog] by name. */
static void test_independent_nodes_track_different_orders(void) {
	min_heap priorities;
	name_heap names;
	struct lwc_heap_node* priority_nodes[2];
	struct lwc_heap_node* name_nodes[2];
	struct item cat = { .priority = 2, .name = "cat" };
	struct item dog = { .priority = 1, .name = "dog" };
	bool initialized;
	bool inserted;

	initialized = min_heap_init(&priorities, priority_nodes, 2);
	assert(initialized);
	initialized = name_heap_init(&names, name_nodes, 2);
	assert(initialized);
	inserted = min_heap_insert(&priorities, &cat);
	assert(inserted);
	inserted = min_heap_insert(&priorities, &dog);
	assert(inserted);

	inserted = name_heap_insert(&names, &cat);
	assert(inserted);
	inserted = name_heap_insert(&names, &dog);

	assert(inserted);
	assert(min_heap_get_top(&priorities) == &dog);
	assert(name_heap_get_top(&names) == &cat);
	assert(cat.node.index == 1 && cat.name_node.index == 0);
	assert(dog.node.index == 0 && dog.name_node.index == 1);
}

int main(void) {
	test_init_rejects_null_storage();
	test_empty_heap_returns_null();
	test_min_heap_pops_smallest_signed_key_first();
	test_equal_priorities_can_be_removed_by_identity();
	test_insert_full_returns_false();
	test_reinsert_removed_leaf_with_smaller_key_promotes_it_to_root();
	test_update_smaller_key_promotes_leaf_in_full_heap();
	test_clear_allows_reuse_of_a_former_leaf();
	test_foreach_visits_array_order();
	test_custom_descending_order_pops_largest_key_first();
	test_independent_nodes_track_different_orders();

	return 0;
}
