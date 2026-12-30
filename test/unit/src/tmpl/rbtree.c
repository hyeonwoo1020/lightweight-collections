/**
 * @file
 * @brief Checks typed tree operations, comparison searches and custom key order.
 */
#include <lwc/rbtree.h>

#undef NDEBUG
#include <assert.h>
#include <limits.h>
#include <stddef.h>

struct item {
	int id;
	const char* name;
	struct lwc_rbtree_node id_node;
	struct lwc_rbtree_node name_node;
};

#define LWC_TEMPLATE LWC_RBTREE(id_tree, struct item, id_node, LWC_KEY_INT(id))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(name_tree, struct item, name_node, LWC_KEY_STR(name))
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a tree"
#endif

/* Empty lookups and converting a missing node all return NULL. */
static void test_empty_tree_has_no_matches(void) {
	id_tree tree;

	id_tree_init(&tree);

	assert(id_tree_is_empty(&tree));
	assert(id_tree_get_count(&tree) == 0);
	assert(id_tree_get_first(&tree) == NULL);
	assert(id_tree_get_last(&tree) == NULL);
	assert(id_tree_from_node(NULL) == NULL);
	assert(id_tree_find(&tree, 1) == NULL);
	assert(id_tree_find_less(&tree, 1) == NULL);
	assert(id_tree_find_less_equal(&tree, 1) == NULL);
	assert(id_tree_find_greater_equal(&tree, 1) == NULL);
	assert(id_tree_find_greater(&tree, 1) == NULL);
}

/* Insert the extreme values in reverse order and find both without overflow. */
static void test_find_handles_full_signed_range(void) {
	id_tree tree;
	struct item high = { .id = INT_MAX };
	struct item low = { .id = INT_MIN };
	bool inserted;

	id_tree_init(&tree);
	inserted = id_tree_insert(&tree, &high);
	assert(inserted);
	inserted = id_tree_insert(&tree, &low);
	assert(inserted);

	assert(!id_tree_is_empty(&tree));
	assert(id_tree_get_count(&tree) == 2);
	assert(id_tree_get_first(&tree) == &low);
	assert(id_tree_get_last(&tree) == &high);
	assert(id_tree_get_next(&low) == &high);
	assert(id_tree_get_prev(&high) == &low);
	assert(id_tree_get_prev(&low) == NULL);
	assert(id_tree_get_next(&high) == NULL);
	assert(id_tree_find(&tree, INT_MIN) == &low);
	assert(id_tree_find(&tree, INT_MAX) == &high);
	assert(id_tree_find(&tree, 0) == NULL);
	assert(id_tree_find_less(&tree, INT_MIN) == NULL);
	assert(id_tree_find_less_equal(&tree, INT_MIN) == &low);
	assert(id_tree_find_greater_equal(&tree, INT_MAX) == &high);
	assert(id_tree_find_greater(&tree, INT_MAX) == NULL);
}

static void check_id_node(const struct item* item, const struct item* parent,
		const struct item* left, const struct item* right, bool red) {
	assert(item->id_node.parent == (parent == NULL ? NULL : &parent->id_node));
	assert(item->id_node.left == (left == NULL ? NULL : &left->id_node));
	assert(item->id_node.right == (right == NULL ? NULL : &right->id_node));
	assert(item->id_node.red == red);
}

/* Check each link and color as 3, 1, 2 form 2(1,3) and 5, 6, 4 grow it to 2(1,5(3(-,4),6)). */
static void test_insertions_rotate_at_root_then_recolor_below_root(void) {
	id_tree tree;
	struct item one = { .id = 1 };
	struct item two = { .id = 2 };
	struct item three = { .id = 3 };
	struct item four = { .id = 4 };
	struct item five = { .id = 5 };
	struct item six = { .id = 6 };
	bool inserted;

	id_tree_init(&tree);

	inserted = id_tree_insert(&tree, &three);

	assert(inserted);
	assert(id_tree_get_count(&tree) == 1);
	assert(tree.tree.root == &three.id_node);
	check_id_node(&three, NULL, NULL, NULL, false);

	inserted = id_tree_insert(&tree, &one);

	assert(inserted);
	assert(id_tree_get_count(&tree) == 2);
	assert(tree.tree.root == &three.id_node);
	check_id_node(&three, NULL, &one, NULL, false);
	check_id_node(&one, &three, NULL, NULL, true);

	inserted = id_tree_insert(&tree, &two);

	assert(inserted);
	assert(id_tree_get_count(&tree) == 3);
	assert(tree.tree.root == &two.id_node);
	check_id_node(&two, NULL, &one, &three, false);
	check_id_node(&one, &two, NULL, NULL, true);
	check_id_node(&three, &two, NULL, NULL, true);

	inserted = id_tree_insert(&tree, &five);

	assert(inserted);
	assert(id_tree_get_count(&tree) == 4);
	assert(tree.tree.root == &two.id_node);
	check_id_node(&two, NULL, &one, &three, false);
	check_id_node(&one, &two, NULL, NULL, false);
	check_id_node(&three, &two, NULL, &five, false);
	check_id_node(&five, &three, NULL, NULL, true);

	inserted = id_tree_insert(&tree, &six);

	assert(inserted);
	assert(id_tree_get_count(&tree) == 5);
	assert(tree.tree.root == &two.id_node);
	check_id_node(&two, NULL, &one, &five, false);
	check_id_node(&one, &two, NULL, NULL, false);
	check_id_node(&five, &two, &three, &six, false);
	check_id_node(&three, &five, NULL, NULL, true);
	check_id_node(&six, &five, NULL, NULL, true);

	inserted = id_tree_insert(&tree, &four);

	assert(inserted);
	assert(id_tree_get_count(&tree) == 6);
	assert(tree.tree.root == &two.id_node);
	check_id_node(&two, NULL, &one, &five, false);
	check_id_node(&one, &two, NULL, NULL, false);
	check_id_node(&five, &two, &three, &six, true);
	check_id_node(&three, &five, NULL, &four, false);
	check_id_node(&four, &three, NULL, NULL, true);
	check_id_node(&six, &five, NULL, NULL, false);
}

/* Reject a second 3 below the root of [1, 3] without touching either item. */
static void test_duplicate_does_not_change_tree_or_candidate(void) {
	id_tree tree;
	struct item one = { .id = 1 };
	struct item three = { .id = 3 };
	struct item duplicate = { .id = 3, .id_node.red = true };
	bool inserted;

	id_tree_init(&tree);
	inserted = id_tree_insert(&tree, &one);
	assert(inserted);
	inserted = id_tree_insert(&tree, &three);
	assert(inserted);

	inserted = id_tree_insert(&tree, &duplicate);

	assert(!inserted);
	assert(id_tree_get_count(&tree) == 2);
	assert(id_tree_find(&tree, 3) == &three);
	assert(one.id_node.right == &three.id_node);
	assert(three.id_node.parent == &one.id_node);
	assert(duplicate.id_node.parent == NULL);
	assert(duplicate.id_node.left == NULL);
	assert(duplicate.id_node.right == NULL);
	assert(duplicate.id_node.red);
}

/* For [2, 4, 6], strict searches skip 4 while inclusive searches return it. */
static void test_comparison_searches_at_exact_key(void) {
	id_tree tree;
	struct item two = { .id = 2 };
	struct item four = { .id = 4 };
	struct item six = { .id = 6 };
	bool inserted;

	id_tree_init(&tree);
	inserted = id_tree_insert(&tree, &four);
	assert(inserted);
	inserted = id_tree_insert(&tree, &six);
	assert(inserted);
	inserted = id_tree_insert(&tree, &two);
	assert(inserted);

	assert(id_tree_find_less(&tree, 4) == &two);
	assert(id_tree_find_less_equal(&tree, 4) == &four);
	assert(id_tree_find_greater_equal(&tree, 4) == &four);
	assert(id_tree_find_greater(&tree, 4) == &six);
	assert(id_tree_find_greater(&tree, 2) == &four);
	assert(id_tree_find_less(&tree, 6) == &four);
}

/* A missing 3 in [2, 4] has the same neighbors for strict and inclusive searches. */
static void test_comparison_searches_between_keys(void) {
	id_tree tree;
	struct item two = { .id = 2 };
	struct item four = { .id = 4 };
	bool inserted;

	id_tree_init(&tree);
	inserted = id_tree_insert(&tree, &four);
	assert(inserted);
	inserted = id_tree_insert(&tree, &two);
	assert(inserted);

	assert(id_tree_find_less(&tree, 3) == &two);
	assert(id_tree_find_less_equal(&tree, 3) == &two);
	assert(id_tree_find_greater_equal(&tree, 3) == &four);
	assert(id_tree_find_greater(&tree, 3) == &four);
}

/* In [2, 6], queries outside the range have a match on only one side. */
static void test_comparison_searches_outside_key_range(void) {
	id_tree tree;
	struct item two = { .id = 2 };
	struct item six = { .id = 6 };
	bool inserted;

	id_tree_init(&tree);
	inserted = id_tree_insert(&tree, &two);
	assert(inserted);
	inserted = id_tree_insert(&tree, &six);
	assert(inserted);

	assert(id_tree_find_less(&tree, 1) == NULL);
	assert(id_tree_find_less_equal(&tree, 1) == NULL);
	assert(id_tree_find_greater_equal(&tree, 1) == &two);
	assert(id_tree_find_greater(&tree, 1) == &two);
	assert(id_tree_find_less(&tree, 7) == &six);
	assert(id_tree_find_less_equal(&tree, 7) == &six);
	assert(id_tree_find_greater_equal(&tree, 7) == NULL);
	assert(id_tree_find_greater(&tree, 7) == NULL);
}

/* Remove 2 during [1, 2, 3, 4]. Its saved successor 3 moves up from below 4. */
static void test_iterator_keeps_successor_after_removing_root(void) {
	id_tree tree;
	id_tree_iter iter;
	struct item one = { .id = 1 };
	struct item two = { .id = 2 };
	struct item three = { .id = 3 };
	struct item four = { .id = 4 };
	struct item* item;
	bool inserted;

	id_tree_init(&tree);
	inserted = id_tree_insert(&tree, &two);
	assert(inserted);
	inserted = id_tree_insert(&tree, &one);
	assert(inserted);
	inserted = id_tree_insert(&tree, &four);
	assert(inserted);
	inserted = id_tree_insert(&tree, &three);
	assert(inserted);
	id_tree_get_iter(&tree, &iter);
	item = id_tree_iter_next(&iter);
	assert(item == &one);
	item = id_tree_iter_next(&iter);
	assert(item == &two);

	id_tree_remove(&tree, item);

	assert(id_tree_find(&tree, 2) == NULL);
	assert(id_tree_get_count(&tree) == 3);
	item = id_tree_iter_next(&iter);
	assert(item == &three);
	item = id_tree_iter_next(&iter);
	assert(item == &four);
	item = id_tree_iter_next(&iter);
	assert(item == NULL);
}

/* Visit [1, 2, 3, 4] exactly once in order while deleting each current item. */
static void test_foreach_removes_every_item_across_rotations(void) {
	id_tree tree;
	struct item one = { .id = 1 };
	struct item two = { .id = 2 };
	struct item three = { .id = 3 };
	struct item four = { .id = 4 };
	struct item* item;
	struct item* visited[4];
	size_t count = 0;
	bool inserted;

	id_tree_init(&tree);
	inserted = id_tree_insert(&tree, &two);
	assert(inserted);
	inserted = id_tree_insert(&tree, &three);
	assert(inserted);
	inserted = id_tree_insert(&tree, &one);
	assert(inserted);
	inserted = id_tree_insert(&tree, &four);
	assert(inserted);

	LWC_FOREACH(id_tree, &tree, item) {
		assert(count < 4);
		visited[count++] = item;
		id_tree_remove(&tree, item);
	}

	assert(count == 4);
	assert(visited[0] == &one);
	assert(visited[1] == &two);
	assert(visited[2] == &three);
	assert(visited[3] == &four);
	assert(item == NULL);
	assert(id_tree_is_empty(&tree));
}

/* Different addresses for "cat" compare equal and leave [cat, dog] intact. */
static void test_string_keys_use_content_for_order_and_equality(void) {
	name_tree tree;
	char original[] = "cat";
	char copy[] = "cat";
	struct item cat = { .name = original };
	struct item dog = { .name = "dog" };
	struct item duplicate = { .name = copy };
	bool inserted;

	name_tree_init(&tree);
	inserted = name_tree_insert(&tree, &dog);
	assert(inserted);
	inserted = name_tree_insert(&tree, &cat);
	assert(inserted);

	inserted = name_tree_insert(&tree, &duplicate);

	assert(!inserted);
	assert(name_tree_find(&tree, copy) == &cat);
	assert(name_tree_find(&tree, "Cat") == NULL);
	assert(name_tree_find_less(&tree, "dog") == &cat);
	assert(name_tree_find_less_equal(&tree, copy) == &cat);
	assert(name_tree_find_greater_equal(&tree, "car") == &cat);
	assert(name_tree_find_greater(&tree, copy) == &dog);
}

/* Clearing [1] allows reuse as [2] while the name index stays [cat]. */
static void test_clear_and_reinsert_preserves_other_tree(void) {
	id_tree ids;
	name_tree names;
	struct item cat = { .id = 1, .name = "cat" };
	bool inserted;

	id_tree_init(&ids);
	name_tree_init(&names);
	inserted = id_tree_insert(&ids, &cat);
	assert(inserted);
	inserted = name_tree_insert(&names, &cat);
	assert(inserted);

	id_tree_clear(&ids);
	cat.id = 2;
	inserted = id_tree_insert(&ids, &cat);

	assert(inserted);
	assert(id_tree_get_count(&ids) == 1);
	assert(id_tree_find(&ids, 1) == NULL);
	assert(id_tree_find(&ids, 2) == &cat);
	assert(name_tree_find(&names, "cat") == &cat);
}

struct priority {
	unsigned int value;
};

struct job {
	struct priority priority;
	struct lwc_rbtree_node node;
};

static int compare_priority(struct priority a, struct priority b) {
	return (a.value < b.value) - (a.value > b.value);
}

#define LWC_TEMPLATE LWC_RBTREE(job_tree, struct job, node, \
	LWC_KEY_ORDERED(struct priority, priority, compare_priority))
#include <lwc/template.h>

/* In descending order [UINT_MAX, 0], UINT_MAX precedes 1 and 0 follows it. */
static void test_custom_struct_key_orders_jobs_by_decreasing_priority(void) {
	job_tree tree;
	struct job low = { .priority.value = 0 };
	struct job high = { .priority.value = UINT_MAX };
	struct priority medium = { .value = 1 };
	bool inserted;

	job_tree_init(&tree);
	inserted = job_tree_insert(&tree, &low);
	assert(inserted);
	inserted = job_tree_insert(&tree, &high);
	assert(inserted);

	assert(job_tree_get_first(&tree) == &high);
	assert(job_tree_get_last(&tree) == &low);
	assert(job_tree_find(&tree, high.priority) == &high);
	assert(job_tree_find_less(&tree, medium) == &high);
	assert(job_tree_find_less_equal(&tree, medium) == &high);
	assert(job_tree_find_greater_equal(&tree, medium) == &low);
	assert(job_tree_find_greater(&tree, medium) == &low);
	assert(job_tree_find_less(&tree, low.priority) == &high);
	assert(job_tree_find_greater(&tree, high.priority) == &low);
}

/* Clearing [1, 2] leaves old links intact. Reinserting 2 creates a fresh [2]. */
static void test_clear_allows_reuse_of_former_root(void) {
	id_tree tree;
	struct item one = { .id = 1 };
	struct item two = { .id = 2 };
	bool inserted;

	id_tree_init(&tree);
	inserted = id_tree_insert(&tree, &two);
	assert(inserted);
	inserted = id_tree_insert(&tree, &one);
	assert(inserted);

	id_tree_clear(&tree);

	assert(id_tree_is_empty(&tree));
	assert(id_tree_get_count(&tree) == 0);
	assert(two.id_node.left == &one.id_node);
	assert(one.id_node.parent == &two.id_node);

	inserted = id_tree_insert(&tree, &two);

	assert(inserted);
	assert(id_tree_get_first(&tree) == &two);
	assert(two.id_node.left == NULL);
	assert(id_tree_get_count(&tree) == 1);
}

int main(void) {
	test_clear_allows_reuse_of_former_root();
	test_empty_tree_has_no_matches();
	test_find_handles_full_signed_range();
	test_insertions_rotate_at_root_then_recolor_below_root();
	test_duplicate_does_not_change_tree_or_candidate();
	test_comparison_searches_at_exact_key();
	test_comparison_searches_between_keys();
	test_comparison_searches_outside_key_range();
	test_iterator_keeps_successor_after_removing_root();
	test_foreach_removes_every_item_across_rotations();
	test_string_keys_use_content_for_order_and_equality();
	test_clear_and_reinsert_preserves_other_tree();
	test_custom_struct_key_orders_jobs_by_decreasing_priority();

	return 0;
}
