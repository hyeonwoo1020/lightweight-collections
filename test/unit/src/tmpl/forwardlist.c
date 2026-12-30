/**
 * @file
 * @brief Checks item identity and traversal for typed singly linked lists.
 */
#include <lwc/forwardlist.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct item {
	int value;
	struct lwc_forwardlist_node node;
	struct lwc_forwardlist_node other_node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(item_list, struct item, node)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_FORWARDLIST(other_list, struct item, other_node)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a singly linked list"
#endif

/* The node follows the value field. Conversion must recover the original item. */
static void test_from_node_recovers_enclosing_item(void) {
	struct item a = { .value = 1 };

	assert(item_list_from_node(&a.node) == &a);
}

/* A missing node has no enclosing item. */
static void test_from_node_preserves_null(void) {
	assert(item_list_from_node(NULL) == NULL);
}

/* A new list has no first or last item. */
static void test_init_creates_empty_list(void) {
	item_list list;

	item_list_init(&list);

	assert(item_list_is_empty(&list));
	assert(item_list_get_count(&list) == 0);
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);
}

/* Prepending A to [B] produces [A, B] even when the values are equal. */
static void test_add_first_preserves_distinct_items_with_equal_values(void) {
	item_list list;
	struct item a = { .value = 1 };
	struct item b = { .value = 1 };

	item_list_init(&list);
	item_list_add_last(&list, &b);

	item_list_add_first(&list, &a);

	assert(!item_list_is_empty(&list));
	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_next(&a) == &b);
	assert(item_list_get_last(&list) == &b);
	assert(item_list_get_next(&b) == NULL);
}

/* Inserting B after A in [A, C] must yield [A, B, C]. */
static void test_insert_after_preserves_original_successor(void) {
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
	assert(item_list_get_next(&a) == &b);
	assert(item_list_get_next(&b) == &c);
	assert(item_list_get_last(&list) == &c);
}

/* Removing the first item of [] returns NULL and leaves the list empty. */
static void test_remove_first_from_empty_list(void) {
	item_list list;
	struct item* removed;

	item_list_init(&list);

	removed = item_list_remove_first(&list);

	assert(removed == NULL);
	assert(item_list_is_empty(&list));
}

/* Removing A from [A, B] returns A and leaves B at both ends. */
static void test_remove_first_returns_original_item(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	removed = item_list_remove_first(&list);

	assert(removed == &a);
	assert(a.node.next == NULL);
	assert(item_list_get_first(&list) == &b);
	assert(item_list_get_last(&list) == &b);
	assert(item_list_get_count(&list) == 1);
}

/* Removing B after A in [A, B] returns B and leaves [A]. */
static void test_remove_after_returns_tail_item(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);

	removed = item_list_remove_after(&list, &a);

	assert(removed == &b);
	assert(item_list_get_count(&list) == 1);
	assert(item_list_get_last(&list) == &a);
	assert(item_list_get_next(&a) == NULL);
}

/* A has no successor in [A]. Removing after A must return NULL and keep [A]. */
static void test_remove_after_tail_returns_null(void) {
	item_list list;
	struct item a = {0};
	struct item* removed;

	item_list_init(&list);
	item_list_add_last(&list, &a);

	removed = item_list_remove_after(&list, &a);

	assert(removed == NULL);
	assert(item_list_get_count(&list) == 1);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_last(&list) == &a);
}

/* Clearing [A, B] must leave [B, A] linked through the other node member. */
static void test_clear_preserves_independent_list_on_same_items(void) {
	item_list list;
	other_list other;
	struct item a = {0};
	struct item b = {0};

	item_list_init(&list);
	other_list_init(&other);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	other_list_add_last(&other, &b);
	other_list_add_last(&other, &a);

	item_list_clear(&list);

	assert(item_list_is_empty(&list));
	assert(item_list_get_first(&list) == NULL);
	assert(item_list_get_last(&list) == NULL);
	assert(other_list_get_count(&other) == 2);
	assert(other_list_get_first(&other) == &b);
	assert(other_list_get_next(&b) == &a);
	assert(other_list_get_next(&a) == NULL);
	assert(other_list_get_last(&other) == &a);
}

/* Removing the current item B from [A, B, C] must still visit C and leave [A, C]. */
static void test_foreach_continues_after_removing_middle_item(void) {
	item_list list;
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item* item;
	struct item* visited[3];
	size_t count = 0;

	item_list_init(&list);
	item_list_add_last(&list, &a);
	item_list_add_last(&list, &b);
	item_list_add_last(&list, &c);

	LWC_FOREACH(item_list, &list, item) {
		assert(count < 3);
		visited[count++] = item;
		if(item == &b)
			item_list_remove(&list, item);
	}

	assert(count == 3);
	assert(visited[0] == &a);
	assert(visited[1] == &b);
	assert(visited[2] == &c);
	assert(item == NULL);
	assert(item_list_get_count(&list) == 2);
	assert(item_list_get_first(&list) == &a);
	assert(item_list_get_next(&a) == &c);
	assert(item_list_get_last(&list) == &c);
	assert(b.node.next == NULL);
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
	assert(a.node.next == &b.node);
	assert(b.node.next == NULL);
}

/* Reinsert B after clearing [A, B, C]. The old link to C must be gone in [B]. */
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

int main(void) {
	test_clear_empty_list();
	test_clear_preserves_node_links();
	test_reinsert_middle_node_after_clear();
	test_get_next_from_head_to_tail();
	test_from_node_recovers_enclosing_item();
	test_from_node_preserves_null();
	test_init_creates_empty_list();
	test_add_first_preserves_distinct_items_with_equal_values();
	test_insert_after_preserves_original_successor();
	test_remove_first_from_empty_list();
	test_remove_first_returns_original_item();
	test_remove_after_returns_tail_item();
	test_remove_after_tail_returns_null();
	test_clear_preserves_independent_list_on_same_items();
	test_foreach_continues_after_removing_middle_item();

	return 0;
}
