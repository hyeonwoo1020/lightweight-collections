/**
 * @file
 * @brief Checks explicit ordering of built-in keys across typed collections.
 */
#include <lwc/avltree.h>
#include <lwc/hashset.h>
#include <lwc/heap.h>
#include <lwc/rbtree.h>

#undef NDEBUG
#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>

struct number {
	unsigned int value;
	struct lwc_rbtree_node tree_node;
	struct lwc_hashset_node hash_node;
};

#define LWC_TEMPLATE LWC_RBTREE(ascending_tree, struct number, tree_node, LWC_KEY_UINT_ASC(value))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(descending_tree, struct number, tree_node, LWC_KEY_UINT_DESC(value))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHSET(number_set, struct number, hash_node, LWC_KEY_UINT_DESC(value))
#include <lwc/template.h>

/* Inserting 0 into [UINT_MAX] gives [0, UINT_MAX] with 1 between the two keys. */
static void test_uint_asc_orders_bounds_from_smallest_to_largest(void) {
	ascending_tree tree;
	struct number low = { .value = 0 };
	struct number high = { .value = UINT_MAX };
	bool inserted;

	ascending_tree_init(&tree);
	inserted = ascending_tree_insert(&tree, &high);
	assert(inserted);

	inserted = ascending_tree_insert(&tree, &low);

	assert(inserted);
	assert(ascending_tree_get_first(&tree) == &low);
	assert(ascending_tree_get_next(&low) == &high);
	assert(ascending_tree_find_less(&tree, 1) == &low);
	assert(ascending_tree_find_greater(&tree, 1) == &high);
}

/* Inserting UINT_MAX into [0] gives [UINT_MAX, 0] and reverses the bounds of 1. */
static void test_uint_desc_orders_bounds_from_largest_to_smallest(void) {
	descending_tree tree;
	struct number low = { .value = 0 };
	struct number high = { .value = UINT_MAX };
	bool inserted;

	descending_tree_init(&tree);
	inserted = descending_tree_insert(&tree, &low);
	assert(inserted);

	inserted = descending_tree_insert(&tree, &high);

	assert(inserted);
	assert(descending_tree_get_first(&tree) == &high);
	assert(descending_tree_get_next(&high) == &low);
	assert(descending_tree_find_less(&tree, 1) == &high);
	assert(descending_tree_find_greater(&tree, 1) == &low);
}

/* With descending keys, 4 still hashes to bucket 1 of 3 and a second 4 is rejected. */
static void test_uint_desc_preserves_hash_and_equality(void) {
	number_set set;
	struct lwc_hashset_node* buckets[3];
	struct number original = { .value = 4 };
	struct number duplicate = { .value = 4 };
	bool initialized;
	bool inserted;

	initialized = number_set_init(&set, buckets, 3);
	assert(initialized);
	inserted = number_set_insert(&set, &original);
	assert(inserted);

	inserted = number_set_insert(&set, &duplicate);

	assert(!inserted);
	assert(buckets[1] == &original.hash_node);
	assert(number_set_find(&set, 4) == &original);
	assert(number_set_find(&set, 1) == NULL);
}

struct word {
	const char* text;
	struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(ascending_words, struct word, node, LWC_KEY_STR_ASC(text))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_AVLTREE(descending_words, struct word, node, LWC_KEY_STR_DESC(text))
#include <lwc/template.h>

/* Inserting "cat" into ["cats"] puts the shorter prefix first. */
static void test_str_asc_places_prefix_before_longer_word(void) {
	ascending_words tree;
	struct word cat = { .text = "cat" };
	struct word cats = { .text = "cats" };
	bool inserted;

	ascending_words_init(&tree);
	inserted = ascending_words_insert(&tree, &cats);
	assert(inserted);

	inserted = ascending_words_insert(&tree, &cat);

	assert(inserted);
	assert(ascending_words_get_first(&tree) == &cat);
	assert(ascending_words_get_next(&cat) == &cats);
}

/* Inserting "cats" into ["cat"] gives ["cats", "cat"] in reverse string order. */
static void test_str_desc_places_longer_word_before_prefix(void) {
	descending_words tree;
	struct word cat = { .text = "cat" };
	struct word cats = { .text = "cats" };
	bool inserted;

	descending_words_init(&tree);
	inserted = descending_words_insert(&tree, &cat);
	assert(inserted);

	inserted = descending_words_insert(&tree, &cats);

	assert(inserted);
	assert(descending_words_get_first(&tree) == &cats);
	assert(descending_words_get_next(&cats) == &cat);
	assert(descending_words_find(&tree, "cat") == &cat);
	assert(descending_words_find(&tree, "Cat") == NULL);
}

struct job {
	int priority;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(priority_heap, struct job, node, LWC_KEY_INT_DESC(priority))
#include <lwc/template.h>

/* Popping [INT_MAX, INT_MIN] leaves [INT_MIN] even at the signed limits. */
static void test_int_desc_pops_maximum_before_minimum(void) {
	priority_heap heap;
	struct lwc_heap_node* nodes[2];
	struct job low = { .priority = INT_MIN };
	struct job high = { .priority = INT_MAX };
	struct job* popped;
	bool initialized;
	bool inserted;

	initialized = priority_heap_init(&heap, nodes, 2);
	assert(initialized);
	inserted = priority_heap_insert(&heap, &low);
	assert(inserted);
	inserted = priority_heap_insert(&heap, &high);
	assert(inserted);

	popped = priority_heap_pop(&heap);

	assert(popped == &high);
	assert(priority_heap_get_top(&heap) == &low);
}

/* Mixing hash sets, trees and heaps must leave no temporary macros. */
#if defined(LWC_TMPL_NODE_TYPE) || defined(LWC_TMPL_TREE_PREFIX) || defined(LWC_TMPL_TREE_NAME)
#error "Tree helpers leaked from a template"
#endif

#if defined(LWC_TMPL_KEY_TYPE) || defined(LWC_TMPL_KEY_MEMBER) || defined(LWC_KEY_MEMBER)
#error "Key type or member helpers leaked from a template"
#endif

#if defined(LWC_TMPL_IS_TUPLE) || defined(LWC_TMPL_KEY_HASH) || defined(LWC_TMPL_KEY_ORDER) || \
	defined(LWC_TMPL_HASH_OPS) || defined(LWC_TMPL_ORDER_OPS) || defined(LWC_TMPL_CAN_TRACE_KEY)
#error "Key validation helpers leaked from a template"
#endif

#if defined(LWC_TMPL_HASHSET) || defined(LWC_TMPL_HASH_FN) || defined(LWC_TMPL_MATCH_FN) || \
	defined(LWC_TMPL_MATCH_VALUE) || defined(LWC_HASH_FN) || defined(LWC_MATCH_FN) || defined(LWC_MATCH_VALUE)
#error "Hash set helpers leaked from a template"
#endif

#if defined(LWC_TMPL_COMPARE_FN) || defined(LWC_COMPARE_FN)
#error "Comparison helpers leaked from a template"
#endif

int main(void) {
	test_uint_asc_orders_bounds_from_smallest_to_largest();
	test_uint_desc_orders_bounds_from_largest_to_smallest();
	test_uint_desc_preserves_hash_and_equality();
	test_str_asc_places_prefix_before_longer_word();
	test_str_desc_places_longer_word_before_prefix();
	test_int_desc_pops_maximum_before_minimum();

	return 0;
}
