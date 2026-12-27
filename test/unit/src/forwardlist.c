/**
 * @file
 * @brief Verifies singly linked list operations with fixed node identities and links.
 */
#include <lwc/forwardlist.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initialization leaves both endpoints empty and the count at zero. */
static void test_init_creates_empty_list(void) {
	struct lwc_forwardlist list;

	lwc_forwardlist_init(&list);

	assert(lwc_forwardlist_is_empty(&list));
	assert(lwc_forwardlist_get_count(&list) == 0);
	assert(lwc_forwardlist_get_first(&list) == NULL);
	assert(lwc_forwardlist_get_last(&list) == NULL);
}

/* Clearing [] leaves both endpoints empty and the count at zero. */
static void test_clear_empty_list(void) {
	struct lwc_forwardlist list;

	lwc_forwardlist_init(&list);

	lwc_forwardlist_clear(&list);

	assert(lwc_forwardlist_is_empty(&list));
	assert(lwc_forwardlist_get_count(&list) == 0);
	assert(lwc_forwardlist_get_first(&list) == NULL);
	assert(lwc_forwardlist_get_last(&list) == NULL);
}

/* Clearing [A, B] produces [] without writing to either node. */
static void test_clear_preserves_node_links(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);

	lwc_forwardlist_clear(&list);

	assert(lwc_forwardlist_is_empty(&list));
	assert(lwc_forwardlist_get_count(&list) == 0);
	assert(lwc_forwardlist_get_first(&list) == NULL);
	assert(lwc_forwardlist_get_last(&list) == NULL);
	assert(a.next == &b);
	assert(b.next == NULL);
}

/* Reinsert B after clearing [A, B, C]. The old link to C must be gone in [B]. */
static void test_reinsert_middle_node_after_clear(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_add_last(&list, &c);
	lwc_forwardlist_clear(&list);

	lwc_forwardlist_add_last(&list, &b);

	assert(lwc_forwardlist_get_count(&list) == 1);
	assert(lwc_forwardlist_get_first(&list) == &b);
	assert(lwc_forwardlist_get_last(&list) == &b);
	assert(b.next == NULL);
}

/* Append A to [] and verify that A is both the head and the tail. */
static void test_add_last_to_empty_list(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};

	lwc_forwardlist_init(&list);

	lwc_forwardlist_add_last(&list, &a);

	assert(!lwc_forwardlist_is_empty(&list));
	assert(lwc_forwardlist_get_count(&list) == 1);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &a);

	assert(a.next == NULL);
}

/* Append B to [A]. The head stays at A and A must point to B. */
static void test_add_last_to_nonempty_list(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);

	lwc_forwardlist_add_last(&list, &b);

	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &b);

	assert(a.next == &b);
	assert(b.next == NULL);
}

/* Prepend A to [] and verify that the new head is also the tail. */
static void test_add_first_to_empty_list(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};

	lwc_forwardlist_init(&list);

	lwc_forwardlist_add_first(&list, &a);

	assert(lwc_forwardlist_get_count(&list) == 1);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &a);

	assert(a.next == NULL);
}

/* Prepend A to [B]. The old head B becomes the successor of A and remains the tail. */
static void test_add_first_to_nonempty_list(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &b);

	lwc_forwardlist_add_first(&list, &a);

	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &b);

	assert(a.next == &b);
	assert(b.next == NULL);
}

/* Insert B after A in [A]. B becomes the tail of [A, B]. */
static void test_insert_after_tail(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);

	lwc_forwardlist_insert_after(&list, &a, &b);

	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &b);

	assert(a.next == &b);
	assert(b.next == NULL);
}

/* Insert B after A in [A, C] to link A and C through B. */
static void test_insert_after_interior_link(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &c);

	lwc_forwardlist_insert_after(&list, &a, &b);

	assert(lwc_forwardlist_get_count(&list) == 3);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &c);

	assert(a.next == &b);
	assert(b.next == &c);
	assert(c.next == NULL);
}

/* Check every link as [C] -> [A,C] -> [A,B,C] -> [A,B,C,D] extends the tail. */
static void test_mixed_insertions_preserve_the_chain_at_each_step(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};
	struct lwc_forwardlist_node d = {0};

	lwc_forwardlist_init(&list);

	lwc_forwardlist_add_last(&list, &c);

	assert(list.count == 1);
	assert(list.head == &c && list.tail == &c);
	assert(c.next == NULL);

	lwc_forwardlist_add_first(&list, &a);

	assert(list.count == 2);
	assert(list.head == &a && list.tail == &c);
	assert(a.next == &c && c.next == NULL);

	lwc_forwardlist_insert_after(&list, &a, &b);

	assert(list.count == 3);
	assert(list.head == &a && list.tail == &c);
	assert(a.next == &b && b.next == &c && c.next == NULL);

	lwc_forwardlist_insert_after(&list, &c, &d);

	assert(list.count == 4);
	assert(list.head == &a && list.tail == &d);
	assert(a.next == &b && b.next == &c);
	assert(c.next == &d && d.next == NULL);
}

/* Remove A from [A] by address. Both endpoints must become NULL. */
static void test_remove_only_node(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);

	lwc_forwardlist_remove(&list, &a);

	assert(lwc_forwardlist_is_empty(&list));
	assert(lwc_forwardlist_get_count(&list) == 0);
	assert(lwc_forwardlist_get_first(&list) == NULL);
	assert(lwc_forwardlist_get_last(&list) == NULL);

	assert(a.next == NULL);
}

/* Remove A from [A, B]. B becomes the sole node and A must be detached. */
static void test_remove_head_by_address(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);

	lwc_forwardlist_remove(&list, &a);

	assert(lwc_forwardlist_get_count(&list) == 1);
	assert(lwc_forwardlist_get_first(&list) == &b);
	assert(lwc_forwardlist_get_last(&list) == &b);

	assert(b.next == NULL);

	assert(a.next == NULL);
}

/* Remove B from [A, B, C]. A must point directly to C in [A, C]. */
static void test_remove_middle_node(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_add_last(&list, &c);

	lwc_forwardlist_remove(&list, &b);

	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &c);

	assert(a.next == &c);
	assert(c.next == NULL);

	assert(b.next == NULL);
}

/* Remove C from [A, B, C] by address. The search must reach B and make it the new tail. */
static void test_remove_tail_by_address(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_add_last(&list, &c);

	lwc_forwardlist_remove(&list, &c);

	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &b);
	assert(a.next == &b);
	assert(b.next == NULL);
	assert(c.next == NULL);
}

/* Removing a missing node from [] must leave both endpoints empty. */
static void test_remove_from_empty_list(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node missing = {0};

	lwc_forwardlist_init(&list);

	lwc_forwardlist_remove(&list, &missing);

	assert(lwc_forwardlist_get_count(&list) == 0);
	assert(lwc_forwardlist_get_first(&list) == NULL);
	assert(lwc_forwardlist_get_last(&list) == NULL);
}

/* Removing C from [A, B] must preserve [A, B] and C's link in [C, D]. */
static void test_remove_node_from_another_list_leaves_both_intact(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist other;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};
	struct lwc_forwardlist_node d = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_init(&other);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_add_last(&other, &c);
	lwc_forwardlist_add_last(&other, &d);

	lwc_forwardlist_remove(&list, &c);

	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &b);
	assert(a.next == &b);
	assert(b.next == NULL);
	assert(lwc_forwardlist_get_count(&other) == 2);
	assert(lwc_forwardlist_get_first(&other) == &c);
	assert(lwc_forwardlist_get_last(&other) == &d);
	assert(c.next == &d);
	assert(d.next == NULL);
}

/* Removing the head of [] must return NULL and leave the list empty. */
static void test_remove_first_from_empty_list(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node* removed;

	lwc_forwardlist_init(&list);

	removed = lwc_forwardlist_remove_first(&list);

	assert(removed == NULL);
	assert(lwc_forwardlist_get_count(&list) == 0);
	assert(lwc_forwardlist_get_first(&list) == NULL);
	assert(lwc_forwardlist_get_last(&list) == NULL);
}

/* Removing the head of [A] must return A and clear the tail as well. */
static void test_remove_first_from_single_node_list(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node* removed;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);

	removed = lwc_forwardlist_remove_first(&list);

	assert(removed == &a);
	assert(lwc_forwardlist_get_count(&list) == 0);
	assert(lwc_forwardlist_get_first(&list) == NULL);
	assert(lwc_forwardlist_get_last(&list) == NULL);

	assert(a.next == NULL);
}

/* Removing the head of [A, B, C] must return A and leave [B, C] intact. */
static void test_remove_first_from_multiple_nodes(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};
	struct lwc_forwardlist_node* removed;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_add_last(&list, &c);

	removed = lwc_forwardlist_remove_first(&list);

	assert(removed == &a);
	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &b);
	assert(lwc_forwardlist_get_last(&list) == &c);

	assert(b.next == &c);
	assert(c.next == NULL);

	assert(a.next == NULL);
}

/* There is no successor after B in [A, B]. Keep both nodes linked. */
static void test_remove_after_tail_returns_null(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node* removed;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);

	removed = lwc_forwardlist_remove_after(&list, &b);

	assert(removed == NULL);
	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &b);
	assert(a.next == &b);
	assert(b.next == NULL);
}

/* Removing A's successor in [A, B] must return B and make A the new tail. */
static void test_remove_after_unlinks_tail(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node* removed;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);

	removed = lwc_forwardlist_remove_after(&list, &a);

	assert(removed == &b);
	assert(lwc_forwardlist_get_count(&list) == 1);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &a);
	assert(a.next == NULL);
	assert(b.next == NULL);
}

/* Removing A's successor in [A, B, C] must detach B and leave [A, C]. */
static void test_remove_after_unlinks_middle_node(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};
	struct lwc_forwardlist_node* removed;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_add_last(&list, &c);

	removed = lwc_forwardlist_remove_after(&list, &a);

	assert(removed == &b);
	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &a);
	assert(lwc_forwardlist_get_last(&list) == &c);
	assert(a.next == &c);
	assert(b.next == NULL);
	assert(c.next == NULL);
}

/* Move A from the head of [A, B] to the tail. Reusing A must produce [B, A]. */
static void test_reuse_removed_node_as_tail(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_remove(&list, &a);

	lwc_forwardlist_add_last(&list, &a);

	assert(lwc_forwardlist_get_count(&list) == 2);
	assert(lwc_forwardlist_get_first(&list) == &b);
	assert(lwc_forwardlist_get_last(&list) == &a);

	assert(b.next == &a);
	assert(a.next == NULL);
}

/* Follow [A, B, C] from A to C and stop at the tail. */
static void test_get_next_from_head_to_tail(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_add_last(&list, &c);

	assert(lwc_forwardlist_get_next(&a) == &b);
	assert(lwc_forwardlist_get_next(&b) == &c);
	assert(lwc_forwardlist_get_next(&c) == NULL);
}

/* An iterator over [] returns NULL on its first step. */
static void test_iter_next_on_empty_list(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_iter iter;
	struct lwc_forwardlist_node* node;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_get_iter(&list, &iter);

	node = lwc_forwardlist_iter_next(&iter);

	assert(node == NULL);
}

/* Visit A and B in order. Once past B, the iterator must stay exhausted. */
static void test_iter_next_stays_exhausted_after_tail(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_iter iter;
	struct lwc_forwardlist_node* node;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_get_iter(&list, &iter);

	node = lwc_forwardlist_iter_next(&iter);
	assert(node == &a);

	node = lwc_forwardlist_iter_next(&iter);
	assert(node == &b);

	node = lwc_forwardlist_iter_next(&iter);
	assert(node == NULL);

	node = lwc_forwardlist_iter_next(&iter);
	assert(node == NULL);
}

/* Advancing one iterator over [A, B] must not advance the other. */
static void test_iterators_advance_independently(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_iter first;
	struct lwc_forwardlist_iter second;
	struct lwc_forwardlist_node* node;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_get_iter(&list, &first);
	lwc_forwardlist_get_iter(&list, &second);

	node = lwc_forwardlist_iter_next(&first);
	assert(node == &a);

	node = lwc_forwardlist_iter_next(&second);
	assert(node == &a);

	node = lwc_forwardlist_iter_next(&first);
	assert(node == &b);
}

/* Remove each current node in [A, B, C] until both endpoints are empty. */
static void test_foreach_removes_all_nodes(void) {
	struct lwc_forwardlist list;
	struct lwc_forwardlist_node a = {0};
	struct lwc_forwardlist_node b = {0};
	struct lwc_forwardlist_node c = {0};
	struct lwc_forwardlist_node* node;
	int visits = 0;

	lwc_forwardlist_init(&list);
	lwc_forwardlist_add_last(&list, &a);
	lwc_forwardlist_add_last(&list, &b);
	lwc_forwardlist_add_last(&list, &c);

	LWC_FOREACH(lwc_forwardlist, &list, node) {
		lwc_forwardlist_remove(&list, node);
		visits++;
	}

	assert(visits == 3);
	assert(node == NULL);
	assert(lwc_forwardlist_get_count(&list) == 0);
	assert(lwc_forwardlist_get_first(&list) == NULL);
	assert(lwc_forwardlist_get_last(&list) == NULL);
}

int main(void) {
	test_init_creates_empty_list();
	test_clear_empty_list();
	test_clear_preserves_node_links();
	test_reinsert_middle_node_after_clear();
	test_add_last_to_empty_list();
	test_add_last_to_nonempty_list();
	test_add_first_to_empty_list();
	test_add_first_to_nonempty_list();
	test_insert_after_tail();
	test_insert_after_interior_link();
	test_mixed_insertions_preserve_the_chain_at_each_step();
	test_remove_only_node();
	test_remove_head_by_address();
	test_remove_middle_node();
	test_remove_tail_by_address();
	test_remove_from_empty_list();
	test_remove_node_from_another_list_leaves_both_intact();
	test_remove_first_from_empty_list();
	test_remove_first_from_single_node_list();
	test_remove_first_from_multiple_nodes();
	test_remove_after_tail_returns_null();
	test_remove_after_unlinks_tail();
	test_remove_after_unlinks_middle_node();
	test_reuse_removed_node_as_tail();
	test_get_next_from_head_to_tail();
	test_iter_next_on_empty_list();
	test_iter_next_stays_exhausted_after_tail();
	test_iterators_advance_independently();
	test_foreach_removes_all_nodes();

	return 0;
}
