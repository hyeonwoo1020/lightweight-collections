/**
 * @file
 * @brief Verifies list operations with fixed node identities and explicit links.
 */
#include <lwc/linkedlist.h>

/* Keep assertions active even when the build defines NDEBUG. */
#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct item {
	struct lwc_linkedlist_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>

/* Initialization leaves both endpoints empty and the count at zero. */
static void test_init_creates_empty_list(void) {
	item_list list;

	item_list_init(&list);

	assert(list.count == 0);
	assert(list.head == NULL);
	assert(list.tail == NULL);
}

/* Append A to [] and verify that A is both the head and the tail. */
static void test_add_last_to_empty_list(void) {
	item_list list;
	struct item a = {0};

	item_list_init(&list);

	item_list_add_last(&list, &a);

	assert(list.count == 1);
	assert(list.head == &a.node);
	assert(list.tail == &a.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == NULL);
}

/* Append B to [A]. The head stays at A and both links between A and B must agree. */
static void test_add_last_to_nonempty_list(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);

	item_list_add_last(&list, &b);

	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &b.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
	assert(b.node.next == NULL);
}

/* Prepend A to [] and verify that the new head is also the tail. */
static void test_add_first_to_empty_list(void) {
	item_list list;
	struct item a = {0};

	item_list_init(&list);

	item_list_add_first(&list, &a);

	assert(list.count == 1);
	assert(list.head == &a.node);
	assert(list.tail == &a.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == NULL);
}

/* Prepend A to [B]. The old head B becomes the successor of A and remains the tail. */
static void test_add_first_to_nonempty_list(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &b);

	item_list_add_first(&list, &a);

	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &b.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
	assert(b.node.next == NULL);
}

/* Insert A before B in [B]. A becomes the head of [A, B]. */
static void test_insert_before_head(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &b);

	item_list_insert_before(&list, &b, &a);

	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &b.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
	assert(b.node.next == NULL);
}

/* Insert B before C in [A, C] to link A and C through B. */
static void test_insert_before_interior_link(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &c);

	item_list_insert_before(&list, &c, &b);

	assert(list.count == 3);
	assert(list.head == &a.node);
	assert(list.tail == &c.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
	assert(b.node.next == &c.node);
	assert(c.node.prev == &b.node);
	assert(c.node.next == NULL);
}

/* Insert B after A in [A]. B becomes the tail of [A, B]. */
static void test_insert_after_tail(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);

	item_list_insert_after(&list, &a, &b);

	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &b.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
	assert(b.node.next == NULL);
}

/* Insert B after A in [A, C] to link A and C through B. */
static void test_insert_after_interior_link(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &c);

	item_list_insert_after(&list, &a, &b);

	assert(list.count == 3);
	assert(list.head == &a.node);
	assert(list.tail == &c.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
	assert(b.node.next == &c.node);
	assert(c.node.prev == &b.node);
	assert(c.node.next == NULL);
}

/* Check both links after each insertion in [D] -> [A,D] -> [A,C,D] -> [A,B,C,D]. */
static void test_mixed_insertions_preserve_both_links_at_each_step(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item d = {0};

	item_list_init(&list);

	item_list_add_last(&list, &d);

	assert(list.count == 1);
	assert(list.head == &d.node && list.tail == &d.node);
	assert(d.node.prev == NULL && d.node.next == NULL);

	item_list_add_first(&list, &a);

	assert(list.count == 2);
	assert(list.head == &a.node && list.tail == &d.node);
	assert(a.node.prev == NULL && a.node.next == &d.node);
	assert(d.node.prev == &a.node && d.node.next == NULL);

	item_list_insert_before(&list, &d, &c);

	assert(list.count == 3);
	assert(list.head == &a.node && list.tail == &d.node);
	assert(a.node.prev == NULL && a.node.next == &c.node);
	assert(c.node.prev == &a.node && c.node.next == &d.node);
	assert(d.node.prev == &c.node && d.node.next == NULL);

	item_list_insert_after(&list, &a, &b);

	assert(list.count == 4);
	assert(list.head == &a.node && list.tail == &d.node);
	assert(a.node.prev == NULL && a.node.next == &b.node);
	assert(b.node.prev == &a.node && b.node.next == &c.node);
	assert(c.node.prev == &b.node && c.node.next == &d.node);
	assert(d.node.prev == &c.node && d.node.next == NULL);
}

/* Remove A from [A] by address. Both endpoints must become NULL. */
static void test_remove_only_node(void) {
	item_list list;
	struct item a = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);

	item_list_remove(&list, &a);

	assert(list.count == 0);
	assert(list.head == NULL);
	assert(list.tail == NULL);

	assert(a.node.prev == NULL);
	assert(a.node.next == NULL);
}

/* Remove A from [A, B]. B becomes the sole node and must have no predecessor. */
static void test_remove_head_by_address(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	item_list_remove(&list, &a);

	assert(list.count == 1);
	assert(list.head == &b.node);
	assert(list.tail == &b.node);

	assert(b.node.prev == NULL);
	assert(b.node.next == NULL);

	assert(a.node.prev == NULL);
	assert(a.node.next == NULL);
}

/* Remove B from [A, B, C]. A and C must link directly to each other in both directions. */
static void test_remove_middle_node(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	item_list_remove(&list, &b);

	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &c.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == &c.node);
	assert(c.node.prev == &a.node);
	assert(c.node.next == NULL);

	assert(b.node.prev == NULL);
	assert(b.node.next == NULL);
}

/* Remove B from [A, B]. A becomes the sole node and must have no successor. */
static void test_remove_tail_by_address(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	item_list_remove(&list, &b);

	assert(list.count == 1);
	assert(list.head == &a.node);
	assert(list.tail == &a.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == NULL);

	assert(b.node.prev == NULL);
	assert(b.node.next == NULL);
}

/* Removing the head of [] must return NULL and leave the list empty. */
static void test_remove_first_from_empty_list(void) {
	item_list list;
	struct item* removed;

	item_list_init(&list);

	removed = item_list_remove_first(&list);

	assert(removed == NULL);
	assert(list.count == 0);
	assert(list.head == NULL);
	assert(list.tail == NULL);
}

/* Removing the head of [A] must return A and clear the tail as well. */
static void test_remove_first_from_single_node_list(void) {
	item_list list;
	struct item a = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);

	removed = item_list_remove_first(&list);

	assert(removed == &a);
	assert(list.count == 0);
	assert(list.head == NULL);
	assert(list.tail == NULL);

	assert(a.node.prev == NULL);
	assert(a.node.next == NULL);
}

/* Removing the head of [A, B, C] must return A and leave [B, C] intact. */
static void test_remove_first_from_multiple_nodes(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	removed = item_list_remove_first(&list);

	assert(removed == &a);
	assert(list.count == 2);
	assert(list.head == &b.node);
	assert(list.tail == &c.node);

	assert(b.node.prev == NULL);
	assert(b.node.next == &c.node);
	assert(c.node.prev == &b.node);
	assert(c.node.next == NULL);

	assert(a.node.prev == NULL);
	assert(a.node.next == NULL);
}

/* Removing the tail of [] must return NULL and leave the list empty. */
static void test_remove_last_from_empty_list(void) {
	item_list list;
	struct item* removed;

	item_list_init(&list);

	removed = item_list_remove_last(&list);

	assert(removed == NULL);
	assert(list.count == 0);
	assert(list.head == NULL);
	assert(list.tail == NULL);
}

/* Removing the tail of [A] must return A and clear the head as well. */
static void test_remove_last_from_single_node_list(void) {
	item_list list;
	struct item a = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);

	removed = item_list_remove_last(&list);

	assert(removed == &a);
	assert(list.count == 0);
	assert(list.head == NULL);
	assert(list.tail == NULL);

	assert(a.node.prev == NULL);
	assert(a.node.next == NULL);
}

/* Removing the tail of [A, B, C] must return C and leave [A, B] intact. */
static void test_remove_last_from_multiple_nodes(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	removed = item_list_remove_last(&list);

	assert(removed == &c);
	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &b.node);

	assert(a.node.prev == NULL);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
	assert(b.node.next == NULL);

	assert(c.node.prev == NULL);
	assert(c.node.next == NULL);
}

/* Move A from the head of [A, B] to the tail. Reusing A must produce [B, A]. */
static void test_reuse_removed_node_as_tail(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_remove(&list, &a);

	item_list_add_last(&list, &a);

	assert(list.count == 2);
	assert(list.head == &b.node);
	assert(list.tail == &a.node);

	assert(b.node.prev == NULL);
	assert(b.node.next == &a.node);
	assert(a.node.prev == &b.node);
	assert(a.node.next == NULL);
}

/* An iterator over [] returns NULL on its first step. */
static void test_iter_next_on_empty_list(void) {
	item_list list;
	item_list_iter iter;
	struct item* node;

	item_list_init(&list);
	item_list_get_iter(&list, &iter);

	node = item_list_iter_next(&iter);

	assert(node == NULL);
}

/* Visit A and B in order. Once past B, the iterator must stay exhausted. */
static void test_iter_next_stays_exhausted_after_tail(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	item_list_iter iter;
	struct item* node;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_get_iter(&list, &iter);

	node = item_list_iter_next(&iter);
	assert(node == &a);

	node = item_list_iter_next(&iter);
	assert(node == &b);

	node = item_list_iter_next(&iter);
	assert(node == NULL);

	node = item_list_iter_next(&iter);
	assert(node == NULL);
}

/* Advancing one iterator over [A, B] must not advance the other. */
static void test_iterators_advance_independently(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	item_list_iter first;
	item_list_iter second;
	struct item* node;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_get_iter(&list, &first);
	item_list_get_iter(&list, &second);

	node = item_list_iter_next(&first);
	assert(node == &a);

	node = item_list_iter_next(&second);
	assert(node == &a);

	node = item_list_iter_next(&first);
	assert(node == &b);
}

/* An empty list skips the loop body and clears the node pointer. */
static void test_foreach_skips_empty_list(void) {
	item_list list;
	struct item a = {0};
	struct item* node = &a;
	int visits = 0;

	item_list_init(&list);

	LWC_FOREACH(item_list, &list, node) {
		visits++;
	}

	assert(visits == 0);
	assert(node == NULL);
}

/* Traversing [A, B] must evaluate the list expression only once. */
static void test_foreach_evaluates_list_once(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item* node;
	int evaluations = 0;
	int visits = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	LWC_FOREACH(item_list, (evaluations++, &list), node) {
		visits++;
	}

	assert(evaluations == 1);
	assert(visits == 2);
}

/* Visit A and B in order without removing either node from [A, B]. */
static void test_foreach_visits_nodes_in_order(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	const struct item* node;
	const struct item* visited[2];
	size_t count = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	LWC_FOREACH(item_list, &list, node) {
		assert(count < 2);
		visited[count++] = node;
	}

	assert(count == 2);
	assert(visited[0] == &a);
	assert(visited[1] == &b);
	assert(node == NULL);
	assert(list.count == 2);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
}

/* Nested loops over [A, B] must visit (A, A), (A, B), (B, A), (B, B) in order. */
static void test_nested_foreach_visits_all_node_pairs(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item* outer;
	struct item* inner;
	struct item* pairs[4][2];
	size_t count = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	LWC_FOREACH(item_list, &list, outer) {
		LWC_FOREACH(item_list, &list, inner) {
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
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item* node;
	int visits = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	LWC_FOREACH(item_list, &list, node) {
		item_list_remove(&list, node);
		visits++;
	}

	assert(visits == 3);
	assert(node == NULL);
	assert(list.count == 0);
	assert(list.head == NULL);
	assert(list.tail == NULL);
}

int main(void) {
	test_init_creates_empty_list();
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
