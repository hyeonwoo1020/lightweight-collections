/**
 * @file
 * @brief Verifies bucket selection, node links and traversal with fixed inputs.
 */
#include "../../../include/lwc/internal/hashtable.h"

/* Keep assertions active even when the build defines NDEBUG. */
#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initialization overwrites every bucket head and starts with a zero count. */
static void test_init_empties_all_buckets(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node old = {0};
	struct lwc_hashset_node* buckets[3] = { &old, &old, &old };
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 3);

	assert(initialized);
	assert(set.count == 0);
	assert(buckets[0] == NULL);
	assert(buckets[1] == NULL);
	assert(buckets[2] == NULL);
}

/* A missing bucket array must be rejected before initialization. */
static void test_init_rejects_null_buckets(void) {
	struct lwc_hashtable set;
	bool initialized;

	initialized = lwc_hashtable_init(&set, NULL, 1);

	assert(!initialized);
}

/* A zero bucket count must leave the existing set [1] intact. */
static void test_init_rejects_zero_buckets_without_changing_set(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[1];
	struct lwc_hashset_node one = {0};
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 1);
	assert(initialized);
	lwc_hashtable_link(&set, 0, &one);

	initialized = lwc_hashtable_init(&set, buckets, 0);

	assert(!initialized);
	assert(set.bucket_count == 1);
	assert(set.count == 1);
	assert(buckets[0] == &one);
}

/* Inserting 4 into bucket 1 changes [1] to [4, 1] with two incoming links. */
static void test_insert_prepends_to_matching_bucket(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[3];
	struct lwc_hashset_node one = {0};
	struct lwc_hashset_node four = {0};
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 3);
	assert(initialized);
	lwc_hashtable_link(&set, 1, &one);

	lwc_hashtable_link(&set, 1, &four);

	assert(set.count == 2);
	assert(buckets[0] == NULL);
	assert(buckets[1] == &four);
	assert(buckets[2] == NULL);
	assert(four.prev_next == &buckets[1]);
	assert(four.next == &one);
	assert(one.prev_next == &four.next);
	assert(one.next == NULL);
}

/* Removing 2 from [2, 1] makes 1 the head with a link back to the bucket. */
static void test_remove_head_updates_successor(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[1];
	struct lwc_hashset_node one = {0};
	struct lwc_hashset_node two = {0};
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 1);
	assert(initialized);
	lwc_hashtable_link(&set, 0, &one);
	lwc_hashtable_link(&set, 0, &two);

	lwc_hashtable_unlink(&set, &two);

	assert(set.count == 1);
	assert(buckets[0] == &one);
	assert(one.prev_next == &buckets[0]);
	assert(two.next == NULL);
	assert(two.prev_next == NULL);
}

/* Removing 2 from [3, 2, 1] joins 3 directly to 1 in both directions. */
static void test_remove_middle_repairs_both_links(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[1];
	struct lwc_hashset_node one = {0};
	struct lwc_hashset_node two = {0};
	struct lwc_hashset_node three = {0};
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 1);
	assert(initialized);
	lwc_hashtable_link(&set, 0, &one);
	lwc_hashtable_link(&set, 0, &two);
	lwc_hashtable_link(&set, 0, &three);

	lwc_hashtable_unlink(&set, &two);

	assert(set.count == 2);
	assert(buckets[0] == &three);
	assert(three.next == &one);
	assert(one.prev_next == &three.next);
	assert(two.next == NULL);
	assert(two.prev_next == NULL);
}

/* Removing 1 from [2, 1] leaves 2 as the only node. */
static void test_remove_tail_terminates_chain(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[1];
	struct lwc_hashset_node one = {0};
	struct lwc_hashset_node two = {0};
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 1);
	assert(initialized);
	lwc_hashtable_link(&set, 0, &one);
	lwc_hashtable_link(&set, 0, &two);

	lwc_hashtable_unlink(&set, &one);

	assert(set.count == 1);
	assert(buckets[0] == &two);
	assert(two.next == NULL);
	assert(one.prev_next == NULL);
}

/* Clear [2, 0] and [1] without rewriting the detached chain. */
static void test_clear_resets_buckets_and_preserves_old_links(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[2];
	struct lwc_hashset_node zero = {0};
	struct lwc_hashset_node one = {0};
	struct lwc_hashset_node two = {0};
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 2);
	assert(initialized);
	lwc_hashtable_link(&set, 0, &zero);
	lwc_hashtable_link(&set, 1, &one);
	lwc_hashtable_link(&set, 0, &two);

	lwc_hashtable_clear(&set);

	assert(set.count == 0);
	assert(buckets[0] == NULL);
	assert(buckets[1] == NULL);
	assert(two.next == &zero);
	assert(zero.prev_next == &two.next);
}

/* Reusing 2 after clearing [2, 1] must produce [2] with no stale successor. */
static void test_insert_after_clear_replaces_old_links(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[1];
	struct lwc_hashset_node one = {0};
	struct lwc_hashset_node two = {0};
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 1);
	assert(initialized);
	lwc_hashtable_link(&set, 0, &one);
	lwc_hashtable_link(&set, 0, &two);
	lwc_hashtable_clear(&set);

	lwc_hashtable_link(&set, 0, &two);

	assert(set.count == 1);
	assert(two.next == NULL);
	assert(two.prev_next == &buckets[0]);
}

/* An iterator over empty buckets returns NULL on the first and later calls. */
static void test_iter_empty_stays_exhausted(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[2];
	struct lwc_hashtable_iter iter;
	struct lwc_hashset_node* node;
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 2);
	assert(initialized);
	lwc_hashtable_get_iter(&set, &iter);

	node = lwc_hashtable_iter_next(&iter);
	assert(node == NULL);
	node = lwc_hashtable_iter_next(&iter);
	assert(node == NULL);
}

/* Visit [], [5, 1], [], [3] as 5, 1, 3 while removing each current node. */
static void test_foreach_removes_chain_and_skips_empty_buckets(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[4];
	struct lwc_hashset_node one = {0};
	struct lwc_hashset_node three = {0};
	struct lwc_hashset_node five = {0};
	struct lwc_hashset_node* node;
	struct lwc_hashset_node* visited[3];
	size_t count = 0;
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 4);
	assert(initialized);
	lwc_hashtable_link(&set, 3, &three);
	lwc_hashtable_link(&set, 1, &one);
	lwc_hashtable_link(&set, 1, &five);

	LWC_FOREACH(lwc_hashtable, &set, node) {
		assert(count < 3);
		visited[count] = node;
		count++;
		lwc_hashtable_unlink(&set, node);
	}

	assert(count == 3);
	assert(visited[0] == &five);
	assert(visited[1] == &one);
	assert(visited[2] == &three);
	assert(node == NULL);
	assert(set.count == 0);
	assert(buckets[1] == NULL);
	assert(buckets[3] == NULL);
}

int main(void) {
	test_init_empties_all_buckets();
	test_init_rejects_null_buckets();
	test_init_rejects_zero_buckets_without_changing_set();
	test_insert_prepends_to_matching_bucket();
	test_remove_head_updates_successor();
	test_remove_middle_repairs_both_links();
	test_remove_tail_terminates_chain();
	test_clear_resets_buckets_and_preserves_old_links();
	test_insert_after_clear_replaces_old_links();
	test_iter_empty_stays_exhausted();
	test_foreach_removes_chain_and_skips_empty_buckets();

	return 0;
}
