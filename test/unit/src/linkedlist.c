/**
 * @file
 * @brief Verifies list operations with fixed node identities and explicit links.
 */
#include <lwc/linkedlist.h>

/* Keep assertions active even when the build defines NDEBUG. */
#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initialization leaves both endpoints empty and the count at zero. */
static void test_init_creates_empty_list(void) {
	struct lwc_linkedlist list;

	lwc_linkedlist_init(&list);

	assert(lwc_linkedlist_is_empty(&list));
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);
}

/* Clearing [] leaves both endpoints empty and the count at zero. */
static void test_clear_empty_list(void) {
	struct lwc_linkedlist list;

	lwc_linkedlist_init(&list);

	lwc_linkedlist_clear(&list);

	assert(lwc_linkedlist_is_empty(&list));
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);
}

/* Clearing [A, B] produces [] without writing to either node. */
static void test_clear_preserves_node_links(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);

	lwc_linkedlist_clear(&list);

	assert(lwc_linkedlist_is_empty(&list));
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);
	assert(a.prev == NULL);
	assert(a.next == &b);
	assert(b.prev == &a);
	assert(b.next == NULL);
}

/* Reinsert B after clearing [A, B, C]. Both old links must be gone in [B]. */
static void test_reinsert_middle_node_after_clear(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_add_last(&list, &c);
	lwc_linkedlist_clear(&list);

	lwc_linkedlist_add_last(&list, &b);

	assert(lwc_linkedlist_get_count(&list) == 1);
	assert(lwc_linkedlist_get_first(&list) == &b);
	assert(lwc_linkedlist_get_last(&list) == &b);
	assert(b.prev == NULL);
	assert(b.next == NULL);
}

/* Append A to [] and verify that A is both the head and the tail. */
static void test_add_last_to_empty_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};

	lwc_linkedlist_init(&list);

	lwc_linkedlist_add_last(&list, &a);

	assert(!lwc_linkedlist_is_empty(&list));
	assert(lwc_linkedlist_get_count(&list) == 1);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &a);

	assert(a.prev == NULL);
	assert(a.next == NULL);
}

/* Append B to [A]. The head stays at A and both links between A and B must agree. */
static void test_add_last_to_nonempty_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);

	lwc_linkedlist_add_last(&list, &b);

	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &b);

	assert(a.prev == NULL);
	assert(a.next == &b);
	assert(b.prev == &a);
	assert(b.next == NULL);
}

/* Prepend A to [] and verify that the new head is also the tail. */
static void test_add_first_to_empty_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};

	lwc_linkedlist_init(&list);

	lwc_linkedlist_add_first(&list, &a);

	assert(lwc_linkedlist_get_count(&list) == 1);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &a);

	assert(a.prev == NULL);
	assert(a.next == NULL);
}

/* Prepend A to [B]. The old head B becomes the successor of A and remains the tail. */
static void test_add_first_to_nonempty_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &b);

	lwc_linkedlist_add_first(&list, &a);

	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &b);

	assert(a.prev == NULL);
	assert(a.next == &b);
	assert(b.prev == &a);
	assert(b.next == NULL);
}

/* Insert A before B in [B]. A becomes the head of [A, B]. */
static void test_insert_before_head(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &b);

	lwc_linkedlist_insert_before(&list, &b, &a);

	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &b);

	assert(a.prev == NULL);
	assert(a.next == &b);
	assert(b.prev == &a);
	assert(b.next == NULL);
}

/* Insert B before C in [A, C] to link A and C through B. */
static void test_insert_before_interior_link(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &c);

	lwc_linkedlist_insert_before(&list, &c, &b);

	assert(lwc_linkedlist_get_count(&list) == 3);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &c);

	assert(a.prev == NULL);
	assert(a.next == &b);
	assert(b.prev == &a);
	assert(b.next == &c);
	assert(c.prev == &b);
	assert(c.next == NULL);
}

/* Insert B after A in [A]. B becomes the tail of [A, B]. */
static void test_insert_after_tail(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);

	lwc_linkedlist_insert_after(&list, &a, &b);

	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &b);

	assert(a.prev == NULL);
	assert(a.next == &b);
	assert(b.prev == &a);
	assert(b.next == NULL);
}

/* Insert B after A in [A, C] to link A and C through B. */
static void test_insert_after_interior_link(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &c);

	lwc_linkedlist_insert_after(&list, &a, &b);

	assert(lwc_linkedlist_get_count(&list) == 3);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &c);

	assert(a.prev == NULL);
	assert(a.next == &b);
	assert(b.prev == &a);
	assert(b.next == &c);
	assert(c.prev == &b);
	assert(c.next == NULL);
}

/* Check both links after each insertion in [D] -> [A,D] -> [A,C,D] -> [A,B,C,D]. */
static void test_mixed_insertions_preserve_both_links_at_each_step(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};
	struct lwc_linkedlist_node d = {0};

	lwc_linkedlist_init(&list);

	lwc_linkedlist_add_last(&list, &d);

	assert(list.count == 1);
	assert(list.head == &d && list.tail == &d);
	assert(d.prev == NULL && d.next == NULL);

	lwc_linkedlist_add_first(&list, &a);

	assert(list.count == 2);
	assert(list.head == &a && list.tail == &d);
	assert(a.prev == NULL && a.next == &d);
	assert(d.prev == &a && d.next == NULL);

	lwc_linkedlist_insert_before(&list, &d, &c);

	assert(list.count == 3);
	assert(list.head == &a && list.tail == &d);
	assert(a.prev == NULL && a.next == &c);
	assert(c.prev == &a && c.next == &d);
	assert(d.prev == &c && d.next == NULL);

	lwc_linkedlist_insert_after(&list, &a, &b);

	assert(list.count == 4);
	assert(list.head == &a && list.tail == &d);
	assert(a.prev == NULL && a.next == &b);
	assert(b.prev == &a && b.next == &c);
	assert(c.prev == &b && c.next == &d);
	assert(d.prev == &c && d.next == NULL);
}

/* Remove A from [A] by address. Both endpoints must become NULL. */
static void test_remove_only_node(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);

	lwc_linkedlist_remove(&list, &a);

	assert(lwc_linkedlist_is_empty(&list));
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);

	assert(a.prev == NULL);
	assert(a.next == NULL);
}

/* Remove A from [A, B]. B becomes the sole node and must have no predecessor. */
static void test_remove_head_by_address(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);

	lwc_linkedlist_remove(&list, &a);

	assert(lwc_linkedlist_get_count(&list) == 1);
	assert(lwc_linkedlist_get_first(&list) == &b);
	assert(lwc_linkedlist_get_last(&list) == &b);

	assert(b.prev == NULL);
	assert(b.next == NULL);

	assert(a.prev == NULL);
	assert(a.next == NULL);
}

/* Remove B from [A, B, C]. A and C must link directly to each other in both directions. */
static void test_remove_middle_node(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_add_last(&list, &c);

	lwc_linkedlist_remove(&list, &b);

	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &c);

	assert(a.prev == NULL);
	assert(a.next == &c);
	assert(c.prev == &a);
	assert(c.next == NULL);

	assert(b.prev == NULL);
	assert(b.next == NULL);
}

/* Remove B from [A, B]. A becomes the sole node and must have no successor. */
static void test_remove_tail_by_address(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);

	lwc_linkedlist_remove(&list, &b);

	assert(lwc_linkedlist_get_count(&list) == 1);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &a);

	assert(a.prev == NULL);
	assert(a.next == NULL);

	assert(b.prev == NULL);
	assert(b.next == NULL);
}

/* Removing the head of [] must return NULL and leave the list empty. */
static void test_remove_first_from_empty_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node* removed;

	lwc_linkedlist_init(&list);

	removed = lwc_linkedlist_remove_first(&list);

	assert(removed == NULL);
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);
}

/* Removing the head of [A] must return A and clear the tail as well. */
static void test_remove_first_from_single_node_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node* removed;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);

	removed = lwc_linkedlist_remove_first(&list);

	assert(removed == &a);
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);

	assert(a.prev == NULL);
	assert(a.next == NULL);
}

/* Removing the head of [A, B, C] must return A and leave [B, C] intact. */
static void test_remove_first_from_multiple_nodes(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};
	struct lwc_linkedlist_node* removed;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_add_last(&list, &c);

	removed = lwc_linkedlist_remove_first(&list);

	assert(removed == &a);
	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(lwc_linkedlist_get_first(&list) == &b);
	assert(lwc_linkedlist_get_last(&list) == &c);

	assert(b.prev == NULL);
	assert(b.next == &c);
	assert(c.prev == &b);
	assert(c.next == NULL);

	assert(a.prev == NULL);
	assert(a.next == NULL);
}

/* Removing the tail of [] must return NULL and leave the list empty. */
static void test_remove_last_from_empty_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node* removed;

	lwc_linkedlist_init(&list);

	removed = lwc_linkedlist_remove_last(&list);

	assert(removed == NULL);
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);
}

/* Removing the tail of [A] must return A and clear the head as well. */
static void test_remove_last_from_single_node_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node* removed;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);

	removed = lwc_linkedlist_remove_last(&list);

	assert(removed == &a);
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);

	assert(a.prev == NULL);
	assert(a.next == NULL);
}

/* Removing the tail of [A, B, C] must return C and leave [A, B] intact. */
static void test_remove_last_from_multiple_nodes(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};
	struct lwc_linkedlist_node* removed;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_add_last(&list, &c);

	removed = lwc_linkedlist_remove_last(&list);

	assert(removed == &c);
	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(lwc_linkedlist_get_first(&list) == &a);
	assert(lwc_linkedlist_get_last(&list) == &b);

	assert(a.prev == NULL);
	assert(a.next == &b);
	assert(b.prev == &a);
	assert(b.next == NULL);

	assert(c.prev == NULL);
	assert(c.next == NULL);
}

/* Move A from the head of [A, B] to the tail. Reusing A must produce [B, A]. */
static void test_reuse_removed_node_as_tail(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_remove(&list, &a);

	lwc_linkedlist_add_last(&list, &a);

	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(lwc_linkedlist_get_first(&list) == &b);
	assert(lwc_linkedlist_get_last(&list) == &a);

	assert(b.prev == NULL);
	assert(b.next == &a);
	assert(a.prev == &b);
	assert(a.next == NULL);
}

/* Follow [A, B, C] from A to C and stop at the tail. */
static void test_get_next_from_head_to_tail(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_add_last(&list, &c);

	assert(lwc_linkedlist_get_next(&a) == &b);
	assert(lwc_linkedlist_get_next(&b) == &c);
	assert(lwc_linkedlist_get_next(&c) == NULL);
}

/* Follow [A, B, C] from C to A and stop at the head. */
static void test_get_prev_from_tail_to_head(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_add_last(&list, &c);

	assert(lwc_linkedlist_get_prev(&c) == &b);
	assert(lwc_linkedlist_get_prev(&b) == &a);
	assert(lwc_linkedlist_get_prev(&a) == NULL);
}

/* An iterator over [] returns NULL on its first step. */
static void test_iter_next_on_empty_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_iter iter;
	struct lwc_linkedlist_node* node;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_get_iter(&list, &iter);

	node = lwc_linkedlist_iter_next(&iter);

	assert(node == NULL);
}

/* Visit A and B in order. Once past B, the iterator must stay exhausted. */
static void test_iter_next_stays_exhausted_after_tail(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_iter iter;
	struct lwc_linkedlist_node* node;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_get_iter(&list, &iter);

	node = lwc_linkedlist_iter_next(&iter);
	assert(node == &a);

	node = lwc_linkedlist_iter_next(&iter);
	assert(node == &b);

	node = lwc_linkedlist_iter_next(&iter);
	assert(node == NULL);

	node = lwc_linkedlist_iter_next(&iter);
	assert(node == NULL);
}

/* Advancing one iterator over [A, B] must not advance the other. */
static void test_iterators_advance_independently(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_iter first;
	struct lwc_linkedlist_iter second;
	struct lwc_linkedlist_node* node;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_get_iter(&list, &first);
	lwc_linkedlist_get_iter(&list, &second);

	node = lwc_linkedlist_iter_next(&first);
	assert(node == &a);

	node = lwc_linkedlist_iter_next(&second);
	assert(node == &a);

	node = lwc_linkedlist_iter_next(&first);
	assert(node == &b);
}

/* An empty list skips the loop body and clears the node pointer. */
static void test_foreach_skips_empty_list(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node* node = &a;
	int visits = 0;

	lwc_linkedlist_init(&list);

	LWC_FOREACH(lwc_linkedlist, &list, node) {
		visits++;
	}

	assert(visits == 0);
	assert(node == NULL);
}

/* Traversing [A, B] must evaluate the list expression only once. */
static void test_foreach_evaluates_list_once(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node* node;
	int evaluations = 0;
	int visits = 0;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);

	LWC_FOREACH(lwc_linkedlist, (evaluations++, &list), node) {
		visits++;
	}

	assert(evaluations == 1);
	assert(visits == 2);
}

/* Visit A and B in order without removing either node from [A, B]. */
static void test_foreach_visits_nodes_in_order(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	const struct lwc_linkedlist_node* node;
	const struct lwc_linkedlist_node* visited[2];
	size_t count = 0;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);

	LWC_FOREACH(lwc_linkedlist, &list, node) {
		assert(count < 2);
		visited[count++] = node;
	}

	assert(count == 2);
	assert(visited[0] == &a);
	assert(visited[1] == &b);
	assert(node == NULL);
	assert(lwc_linkedlist_get_count(&list) == 2);
	assert(a.next == &b);
	assert(b.prev == &a);
}

/* Nested loops over [A, B] must visit (A, A), (A, B), (B, A), (B, B) in order. */
static void test_nested_foreach_visits_all_node_pairs(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node* outer;
	struct lwc_linkedlist_node* inner;
	struct lwc_linkedlist_node* pairs[4][2];
	size_t count = 0;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);

	LWC_FOREACH(lwc_linkedlist, &list, outer) {
		LWC_FOREACH(lwc_linkedlist, &list, inner) {
			assert(count < 4);
			pairs[count][0] = outer;
			pairs[count][1] = inner;
			count++;
		}
	}

	assert(count == 4);
	assert(pairs[0][0] == &a && pairs[0][1] == &a);
	assert(pairs[1][0] == &a && pairs[1][1] == &b);
	assert(pairs[2][0] == &b && pairs[2][1] == &a);
	assert(pairs[3][0] == &b && pairs[3][1] == &b);
}

/* Remove each current node in [A, B, C] until both endpoints are empty. */
static void test_foreach_removes_all_nodes(void) {
	struct lwc_linkedlist list;
	struct lwc_linkedlist_node a = {0};
	struct lwc_linkedlist_node b = {0};
	struct lwc_linkedlist_node c = {0};
	struct lwc_linkedlist_node* node;
	int visits = 0;

	lwc_linkedlist_init(&list);
	lwc_linkedlist_add_last(&list, &a);
	lwc_linkedlist_add_last(&list, &b);
	lwc_linkedlist_add_last(&list, &c);

	LWC_FOREACH(lwc_linkedlist, &list, node) {
		lwc_linkedlist_remove(&list, node);
		visits++;
	}

	assert(visits == 3);
	assert(node == NULL);
	assert(lwc_linkedlist_get_count(&list) == 0);
	assert(lwc_linkedlist_get_first(&list) == NULL);
	assert(lwc_linkedlist_get_last(&list) == NULL);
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
	test_insert_before_head();
	test_insert_before_interior_link();
	test_insert_after_tail();
	test_insert_after_interior_link();
	test_mixed_insertions_preserve_both_links_at_each_step();
	test_remove_only_node();
	test_remove_head_by_address();
	test_remove_middle_node();
	test_remove_tail_by_address();
	test_remove_first_from_empty_list();
	test_remove_first_from_single_node_list();
	test_remove_first_from_multiple_nodes();
	test_remove_last_from_empty_list();
	test_remove_last_from_single_node_list();
	test_remove_last_from_multiple_nodes();
	test_reuse_removed_node_as_tail();
	test_get_next_from_head_to_tail();
	test_get_prev_from_tail_to_head();
	test_iter_next_on_empty_list();
	test_iter_next_stays_exhausted_after_tail();
	test_iterators_advance_independently();
	test_foreach_skips_empty_list();
	test_foreach_evaluates_list_once();
	test_foreach_visits_nodes_in_order();
	test_nested_foreach_visits_all_node_pairs();
	test_foreach_removes_all_nodes();

	return 0;
}
