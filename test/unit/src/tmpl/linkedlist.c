/**
 * @file
 * @brief Checks that the generated list functions preserve item identity.
 *
 * Items may have equal values. Comparing addresses verifies that each
 * wrapper returns the exact object supplied by the caller.
 */
#include "linkedlist_tmpl.h"

/* Keep assertions active even when the build defines NDEBUG. */
#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initialization leaves both endpoints empty and the count at zero. */
static void test_init_creates_empty_list(void) {
	item_list list;

	item_list_init(&list);

	assert(item_list_is_empty(&list));
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);
}

/* Clear [A, B] while the same items remain in [B, A] via their other nodes. */
static void test_clear_leaves_other_list_intact(void) {
	item_list forward;
	reverse_list reverse;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&forward);
	reverse_list_init(&reverse);
	item_list_add_last(&forward, &a);
	item_list_add_last(&forward, &b);
	reverse_list_add_last(&reverse, &b);
	reverse_list_add_last(&reverse, &a);

	item_list_clear(&forward);

	assert(item_list_is_empty(&forward));
	assert(item_list_get_count(&forward) == 0);
	assert(item_list_get_first(&forward) == NULL);
	assert(item_list_get_last(&forward) == NULL);
	assert(reverse_list_get_count(&reverse) == 2);
	assert(reverse_list_get_first(&reverse) == &b);
	assert(reverse_list_get_next(&b) == &a);
	assert(reverse_list_get_prev(&a) == &b);
	assert(reverse_list_get_last(&reverse) == &a);
}

/* Append A to [] and verify that A is both the head and the tail. */
static void test_add_last_to_empty_list(void) {
	item_list list;
	struct item a = {0};

	item_list_init(&list);

	item_list_add_last(&list, &a);

	assert(!item_list_is_empty(&list));
	assert(item_list_get_count(&list) == 1);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &a);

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

	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &b);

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

	assert(item_list_get_count(&list) == 1);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &a);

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

	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &b);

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

	assert(item_list_get_count(&list) == 3);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &c);

	assert(item_list_get_next(&a) == &b);
	assert(item_list_get_prev(&b) == &a);
	assert(item_list_get_next(&b) == &c);
	assert(item_list_get_prev(&c) == &b);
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

	assert(item_list_get_count(&list) == 3);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &c);

	assert(item_list_get_next(&a) == &b);
	assert(item_list_get_prev(&b) == &a);
	assert(item_list_get_next(&b) == &c);
	assert(item_list_get_prev(&c) == &b);
}

/* Remove A from [A] by address. Both endpoints must become NULL. */
static void test_remove_only_node(void) {
	item_list list;
	struct item a = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);

	item_list_remove(&list, &a);

	assert(item_list_is_empty(&list));
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);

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

	assert(item_list_get_count(&list) == 1);
	assert(item_list_get_first(&list) == &b);
	assert(item_list_get_last(&list) == &b);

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

	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &c);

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

	assert(item_list_get_count(&list) == 1);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &a);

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
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);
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
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);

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
	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_first(&list) == &b);
	assert(item_list_get_last(&list) == &c);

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
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);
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
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);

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
	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &b);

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

	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_first(&list) == &b);
	assert(item_list_get_last(&list) == &a);

	assert(b.node.prev == NULL);
	assert(b.node.next == &a.node);
	assert(a.node.prev == &b.node);
	assert(a.node.next == NULL);
}

/* In [A, B], the successor of A is item B and B has no successor. */
static void test_get_next_returns_item_or_null_at_tail(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	assert(item_list_get_next(&a) == &b);
	assert(item_list_get_next(&b) == NULL);
}

/* In [A, B], the predecessor of B is item A and A has no predecessor. */
static void test_get_prev_returns_item_or_null_at_head(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	assert(item_list_get_prev(&b) == &a);
	assert(item_list_get_prev(&a) == NULL);
}

/* Reinitializing an exhausted iterator over [A] must make it return A again. */
static void test_get_iter_restarts_single_item_list(void) {
	item_list list;
	struct item a = {0};
	item_list_iter iter;
	struct item* current;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_get_iter(&list, &iter);

	current = item_list_iter_next(&iter);
	assert(current == &a);

	current = item_list_iter_next(&iter);
	assert(current == NULL);

	current = item_list_iter_next(&iter);
	assert(current == NULL);

	item_list_get_iter(&list, &iter);
	current = item_list_iter_next(&iter);
	assert(current == &a);
}

/* Breaking at B in [A, B, C] must leave the item pointer at B. */
static void test_foreach_break_keeps_current_item(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item* item;
	int visits = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	LWC_FOREACH(item_list, &list, item) {
		visits++;
		if(item == &b)
			break;
	}

	assert(visits == 2);
	assert(item == &b);
}

/* Skipping 2 in [1, 2, 3] must still visit 3 and yield a sum of 4. */
static void test_foreach_continue_advances_to_next_item(void) {
	item_list list;
	struct item a = { .value = 1 };
	struct item b = { .value = 2 };
	struct item c = { .value = 3 };
	const struct item* item;
	int sum = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	LWC_FOREACH(item_list, &list, item) {
		if(item == &b)
			continue;

		sum += item->value;
	}

	assert(sum == 4);
	assert(item == NULL);
}

/* Remove B from [A, B, C] and continue. C must still be visited in [A, C]. */
static void test_foreach_continue_after_removal(void) {
	item_list list;
	struct item a = { .value = 1 };
	struct item b = { .value = 2 };
	struct item c = { .value = 3 };
	struct item* item;
	int sum = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	LWC_FOREACH(item_list, &list, item) {
		if(item == &b) {
			item_list_remove(&list, item);
			continue;
		}

		sum += item->value;
	}

	assert(sum == 4);
	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_next(&a) == &c);
	assert(item_list_get_prev(&c) == &a);
}

/* Remove A from [A, B] and break before advancing to the saved item B. */
static void test_foreach_break_after_removal(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	LWC_FOREACH(item_list, &list, item) {
		item_list_remove(&list, item);
		break;
	}

	assert(item == &a);
	assert(item_list_get_count(&list) == 1);
	assert(item_list_get_first(&list) == &b);
	assert(item_list_get_last(&list) == &b);
}

/* Breaking the inner loop at A must still let the outer loop visit both A and B. */
static void test_nested_foreach_break_only_stops_inner_loop(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item* outer;
	struct item* inner;
	int visits = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	LWC_FOREACH(item_list, &list, outer) {
		LWC_FOREACH(item_list, &list, inner) {
			break;
		}

		assert(inner == &a);
		visits++;
	}

	assert(visits == 2);
	assert(outer == NULL);
}

/* Removing A from [A, B] must leave the second list [B, A] intact. */
static void test_two_lists_use_independent_node_members(void) {
	item_list forward;
	reverse_list reverse;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&forward);
	reverse_list_init(&reverse);
	item_list_add_last(&forward, &a);
	item_list_add_last(&forward, &b);
	reverse_list_add_last(&reverse, &b);
	reverse_list_add_last(&reverse, &a);

	item_list_remove(&forward, &a);

	assert(item_list_get_first(&forward) == &b);
	assert(item_list_get_next(&b) == NULL);
	assert(reverse_list_get_first(&reverse) == &b);
	assert(reverse_list_get_next(&b) == &a);
	assert(reverse_list_get_next(&a) == NULL);
}

/* A missing node has no enclosing item. Conversion must preserve NULL. */
static void test_from_node_preserves_null(void) {
	assert(item_list_from_node(NULL) == NULL);
}

/* The node follows the value field, so conversion must account for its offset. */
static void test_from_node_recovers_enclosing_item(void) {
	struct item a = {0};

	assert(item_list_from_node(&a.node) == &a);
}

/* Clearing [] leaves both endpoints empty and the count at zero. */
static void test_clear_empty_list(void) {
	item_list list;

	item_list_init(&list);

	item_list_clear(&list);

	assert(item_list_is_empty(&list));
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);
}

/* Clearing [A, B] produces [] without writing to either node. */
static void test_clear_preserves_node_links(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	item_list_clear(&list);

	assert(item_list_is_empty(&list));
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);
	assert(a.node.prev == NULL);
	assert(a.node.next == &b.node);
	assert(b.node.prev == &a.node);
	assert(b.node.next == NULL);
}

/* Reinsert B after clearing [A, B, C]. Both old links must be gone in [B]. */
static void test_reinsert_middle_node_after_clear(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);
	item_list_clear(&list);

	item_list_add_last(&list, &b);

	assert(item_list_get_count(&list) == 1);
	assert(item_list_get_first(&list) == &b);
	assert(item_list_get_last(&list) == &b);
	assert(b.node.prev == NULL);
	assert(b.node.next == NULL);
}

/* Follow [A, B, C] from A to C and stop at the tail. */
static void test_get_next_from_head_to_tail(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	assert(item_list_get_next(&a) == &b);
	assert(item_list_get_next(&b) == &c);
	assert(item_list_get_next(&c) == NULL);
}

/* Follow [A, B, C] from C to A and stop at the head. */
static void test_get_prev_from_tail_to_head(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	assert(item_list_get_prev(&c) == &b);
	assert(item_list_get_prev(&b) == &a);
	assert(item_list_get_prev(&a) == NULL);
}

int main(void) {
	test_clear_empty_list();
	test_clear_preserves_node_links();
	test_reinsert_middle_node_after_clear();
	test_get_next_from_head_to_tail();
	test_get_prev_from_tail_to_head();
	test_init_creates_empty_list();
	test_clear_leaves_other_list_intact();
	test_add_last_to_empty_list();
	test_add_last_to_nonempty_list();
	test_add_first_to_empty_list();
	test_add_first_to_nonempty_list();
	test_insert_before_interior_link();
	test_insert_after_interior_link();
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
	test_get_next_returns_item_or_null_at_tail();
	test_get_prev_returns_item_or_null_at_head();
	test_get_iter_restarts_single_item_list();
	test_foreach_break_keeps_current_item();
	test_foreach_continue_advances_to_next_item();
	test_foreach_continue_after_removal();
	test_foreach_break_after_removal();
	test_nested_foreach_break_only_stops_inner_loop();
	test_two_lists_use_independent_node_members();

	test_from_node_preserves_null();
	test_from_node_recovers_enclosing_item();

	return 0;
}
