/**
 * @file
 * @brief Verifies typed N-ary tree operations with embedded nodes.
 */
#include <lwc/tree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct item {
	int value;
	struct lwc_tree_node node;
	struct lwc_tree_node other_node;
};

#define LWC_TEMPLATE LWC_TREE(item_tree, struct item, node)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_TREE(other_tree, struct item, other_node)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a tree"
#endif

/* The embedded node follows the value field. Recover the enclosing item. */
static void test_from_node_preserves_item_address(void) {
	struct item a = {0};

	assert(item_tree_from_node(&a.node) == &a);
}

/* A missing node has no enclosing item. */
static void test_from_node_preserves_null(void) {
	assert(item_tree_from_node(NULL) == NULL);
}

/* Initializing the selected node leaves the item's value untouched. */
static void test_init_node_preserves_payload(void) {
	struct item a = { .value = 42 };

	item_tree_init_node(&a);

	assert(a.value == 42);
	assert(item_tree_get_parent(&a) == NULL);
	assert(item_tree_is_leaf(&a));
}

/* Setting A as the root of [] returns access to A through the typed API. */
static void test_set_root_returns_original_item(void) {
	item_tree tree;
	struct item a = {0};
	bool inserted;

	item_tree_init(&tree);

	inserted = item_tree_set_root(&tree, &a);

	assert(inserted);
	assert(!item_tree_is_empty(&tree));
	assert(item_tree_get_root(&tree) == &a);
	assert(item_tree_get_count(&tree) == 1);
	assert(item_tree_get_depth(&a) == 0);
}

/* Prepending A to R(B) gives R(A, B) with distinct item addresses. */
static void test_add_first_child_keeps_last_child(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	inserted = item_tree_add_first_child(&tree, &root, &a);

	assert(inserted);
	assert(item_tree_get_first_child(&root) == &a);
	assert(item_tree_get_last_child(&root) == &b);
	assert(item_tree_get_parent(&a) == &root);
	assert(item_tree_get_prev_sibling(&a) == NULL);
	assert(item_tree_get_next_sibling(&a) == &b);
	assert(item_tree_get_prev_sibling(&b) == &a);
	assert(item_tree_get_next_sibling(&b) == NULL);
}

/* Inserting B before C in R(A, C) gives R(A, B, C). */
static void test_insert_before_preserves_order(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &c);
	assert(inserted);

	inserted = item_tree_insert_before(&tree, &c, &b);

	assert(inserted);
	assert(item_tree_get_parent(&b) == &root);
	assert(item_tree_get_prev_sibling(&b) == &a);
	assert(item_tree_get_next_sibling(&b) == &c);
}

/* Inserting B after A in R(A) makes B the last child. */
static void test_insert_after_updates_last_child(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &a);
	assert(inserted);

	inserted = item_tree_insert_after(&tree, &a, &b);

	assert(inserted);
	assert(item_tree_get_last_child(&root) == &b);
	assert(item_tree_get_prev_sibling(&b) == &a);
	assert(item_tree_get_next_sibling(&a) == &b);
}

/* An attempted cycle A(B(A)) must fail and leave A(B) intact. */
static void test_add_last_child_propagates_rejection(void) {
	item_tree tree;
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &a);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &a, &b);
	assert(inserted);

	inserted = item_tree_add_last_child(&tree, &b, &a);

	assert(!inserted);
	assert(item_tree_get_root(&tree) == &a);
	assert(item_tree_get_parent(&a) == NULL);
	assert(item_tree_get_parent(&b) == &a);
	assert(item_tree_is_leaf(&b));
}

/* Clearing A(B) must preserve B(A) through a second embedded node. */
static void test_clear_preserves_second_tree(void) {
	item_tree tree;
	struct item a = {0};
	struct item b = {0};
	other_tree other;
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &a);
	assert(inserted);
	inserted = item_tree_add_first_child(&tree, &a, &b);
	assert(inserted);
	other_tree_init(&other);
	inserted = other_tree_set_root(&other, &b);
	assert(inserted);
	inserted = other_tree_add_first_child(&other, &b, &a);
	assert(inserted);

	item_tree_clear(&tree);

	assert(item_tree_is_empty(&tree));
	assert(item_tree_get_root(&tree) == NULL);
	assert(other_tree_get_root(&other) == &b);
	assert(other_tree_get_first_child(&b) == &a);
	assert(other_tree_get_parent(&a) == &b);
	assert(other_tree_get_parent(&b) == NULL);
}

/* Visit R(A(X), B) as R, A, X, B with the typed foreach macro. */
static void test_foreach_visits_preorder(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item x = {0};
	struct item* item;
	struct item* visited[4];
	size_t count = 0;
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &a, &x);
	assert(inserted);

	LWC_FOREACH(item_tree, &tree, item) {
		assert(count < 4);
		visited[count++] = item;
	}

	assert(count == 4);
	assert(visited[0] == &root);
	assert(visited[1] == &a);
	assert(visited[2] == &x);
	assert(visited[3] == &b);
	assert(item == NULL);
}

/* In R(A(X), B), detaching A(X) after visiting X and A leaves B and R to visit. */
static void test_postorder_continues_after_detaching_subtree(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item x = {0};
	item_tree_iter iter;
	struct item* current;
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &a, &x);
	assert(inserted);
	item_tree_get_postorder_iter(&tree, &iter);
	current = item_tree_iter_next(&iter);
	assert(current == &x);
	current = item_tree_iter_next(&iter);
	assert(current == &a);

	item_tree_detach(&tree, current);

	current = item_tree_iter_next(&iter);
	assert(current == &b);

	current = item_tree_iter_next(&iter);
	assert(current == &root);

	current = item_tree_iter_next(&iter);
	assert(current == NULL);

	assert(item_tree_get_first_child(&a) == &x);
	assert(item_tree_get_count(&tree) == 2);
	assert(item_tree_get_parent(&a) == NULL);
}

/* Only X and A belong to the subtree at A in R(A(X), B). */
static void test_subtree_iter_stops_at_boundary(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item x = {0};
	item_tree_iter iter;
	struct item* current;
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &a, &x);
	assert(inserted);
	item_tree_get_subtree_iter(&a, LWC_TREE_POSTORDER, &iter);

	current = item_tree_iter_next(&iter);
	assert(current == &x);

	current = item_tree_iter_next(&iter);
	assert(current == &a);

	current = item_tree_iter_next(&iter);

	assert(current == NULL);
}

/* A NULL subtree root produces an empty iterator. */
static void test_subtree_iter_accepts_null(void) {
	item_tree_iter iter;
	struct item* current;

	item_tree_get_subtree_iter(NULL, LWC_TREE_PREORDER, &iter);

	current = item_tree_iter_next(&iter);

	assert(current == NULL);
}

/* Clearing A(B) empties the tree handle and leaves the nodes untouched. */
static void test_clear_preserves_links(void) {
	item_tree tree;
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &a);
	assert(inserted);
	inserted = item_tree_add_first_child(&tree, &a, &b);
	assert(inserted);

	item_tree_clear(&tree);

	assert(item_tree_is_empty(&tree));
	assert(item_tree_get_root(&tree) == NULL);
	assert(item_tree_get_count(&tree) == 0);
	assert(a.node.first_child == &b.node);
	assert(a.node.last_child == &b.node);
	assert(b.node.parent == &a.node);
}

int main(void) {
	test_clear_preserves_links();
	test_from_node_preserves_item_address();
	test_from_node_preserves_null();
	test_init_node_preserves_payload();
	test_set_root_returns_original_item();
	test_add_first_child_keeps_last_child();
	test_insert_before_preserves_order();
	test_insert_after_updates_last_child();
	test_add_last_child_propagates_rejection();
	test_clear_preserves_second_tree();
	test_foreach_visits_preorder();
	test_postorder_continues_after_detaching_subtree();
	test_subtree_iter_stops_at_boundary();
	test_subtree_iter_accepts_null();

	return 0;
}
