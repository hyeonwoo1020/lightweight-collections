/**
 * @file
 * @brief Verifies singly linked list operations with fixed node identities and links.
 */
#include <lwc/forwardlist.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct item {
	struct lwc_forwardlist_node node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(item_list, struct item, node)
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

	assert(a.node.next == NULL);
}

/* Append B to [A]. The head stays at A and A must point to B. */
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

	assert(a.node.next == &b.node);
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

	assert(a.node.next == &b.node);
	assert(b.node.next == NULL);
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

	assert(a.node.next == &b.node);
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

	assert(a.node.next == &b.node);
	assert(b.node.next == &c.node);
	assert(c.node.next == NULL);
}

/* Check every link as [C] -> [A,C] -> [A,B,C] -> [A,B,C,D] extends the tail. */
static void test_mixed_insertions_preserve_the_chain_at_each_step(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item d = {0};

	item_list_init(&list);

	item_list_add_last(&list, &c);

	assert(list.count == 1);
	assert(list.head == &c.node && list.tail == &c.node);
	assert(c.node.next == NULL);

	item_list_add_first(&list, &a);

	assert(list.count == 2);
	assert(list.head == &a.node && list.tail == &c.node);
	assert(a.node.next == &c.node && c.node.next == NULL);

	item_list_insert_after(&list, &a, &b);

	assert(list.count == 3);
	assert(list.head == &a.node && list.tail == &c.node);
	assert(a.node.next == &b.node && b.node.next == &c.node && c.node.next == NULL);

	item_list_insert_after(&list, &c, &d);

	assert(list.count == 4);
	assert(list.head == &a.node && list.tail == &d.node);
	assert(a.node.next == &b.node && b.node.next == &c.node);
	assert(c.node.next == &d.node && d.node.next == NULL);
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

	assert(a.node.next == NULL);
}

/* Remove A from [A, B]. B becomes the sole node and A must be detached. */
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

	assert(b.node.next == NULL);

	assert(a.node.next == NULL);
}

/* Remove B from [A, B, C]. A must point directly to C in [A, C]. */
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

	assert(a.node.next == &c.node);
	assert(c.node.next == NULL);

	assert(b.node.next == NULL);
}

/* Remove C from [A, B, C] by address. The search must reach B and make it the new tail. */
static void test_remove_tail_by_address(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	item_list_remove(&list, &c);

	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &b.node);
	assert(a.node.next == &b.node);
	assert(b.node.next == NULL);
	assert(c.node.next == NULL);
}

/* Removing a missing node from [] must leave both endpoints empty. */
static void test_remove_from_empty_list(void) {
	item_list list;
	struct item missing = {0};

	item_list_init(&list);

	item_list_remove(&list, &missing);

	assert(list.count == 0);
	assert(list.head == NULL);
	assert(list.tail == NULL);
}

/* Removing C from [A, B] must preserve [A, B] and C's link in [C, D]. */
static void test_remove_node_from_another_list_leaves_both_intact(void) {
	item_list list;
	item_list other;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item d = {0};

	item_list_init(&list);
	item_list_init(&other);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&other, &c);
	item_list_add_last(&other, &d);

	item_list_remove(&list, &c);

	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &b.node);
	assert(a.node.next == &b.node);
	assert(b.node.next == NULL);
	assert(other.count == 2);
	assert(other.head == &c.node);
	assert(other.tail == &d.node);
	assert(c.node.next == &d.node);
	assert(d.node.next == NULL);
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

	assert(b.node.next == &c.node);
	assert(c.node.next == NULL);

	assert(a.node.next == NULL);
}

/* There is no successor after B in [A, B]. Keep both nodes linked. */
static void test_remove_after_tail_returns_null(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	removed = item_list_remove_after(&list, &b);

	assert(removed == NULL);
	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &b.node);
	assert(a.node.next == &b.node);
	assert(b.node.next == NULL);
}

/* Removing A's successor in [A, B] must return B and make A the new tail. */
static void test_remove_after_unlinks_tail(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	removed = item_list_remove_after(&list, &a);

	assert(removed == &b);
	assert(list.count == 1);
	assert(list.head == &a.node);
	assert(list.tail == &a.node);
	assert(a.node.next == NULL);
	assert(b.node.next == NULL);
}

/* Removing A's successor in [A, B, C] must detach B and leave [A, C]. */
static void test_remove_after_unlinks_middle_node(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	removed = item_list_remove_after(&list, &a);

	assert(removed == &b);
	assert(list.count == 2);
	assert(list.head == &a.node);
	assert(list.tail == &c.node);
	assert(a.node.next == &c.node);
	assert(b.node.next == NULL);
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

	assert(b.node.next == &a.node);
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
	test_iter_next_on_empty_list();
	test_iter_next_stays_exhausted_after_tail();
	test_iterators_advance_independently();
	test_foreach_removes_all_nodes();

	return 0;
}
