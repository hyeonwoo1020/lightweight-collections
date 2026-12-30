/**
 * @file
 * @brief Checks ordered children, subtree moves and depth-first traversal.
 */
#include <lwc/tree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct item {
	struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(item_tree, struct item, node)
#include <lwc/template.h>

/* Initialization leaves no root and a count of zero. */
static void test_init_creates_empty_tree(void) {
	item_tree tree;

	item_tree_init(&tree);

	assert(tree.root == NULL);
	assert(item_tree_get_count(&tree) == 0);
}

/* A node with stale pointers must become a detached leaf. */
static void test_init_node_resets_all_links(void) {
	struct item old = {0};
	struct item node = { { &old.node, &old.node, &old.node, &old.node, &old.node } };

	item_tree_init_node(&node);

	assert(node.node.parent == NULL);
	assert(node.node.first_child == NULL);
	assert(node.node.last_child == NULL);
	assert(node.node.prev_sibling == NULL);
	assert(node.node.next_sibling == NULL);
}

/* Setting A as the root of [] produces a single leaf at depth zero. */
static void test_set_root_creates_single_node_tree(void) {
	item_tree tree;
	struct item a = {0};
	bool inserted;

	item_tree_init(&tree);

	inserted = item_tree_set_root(&tree, &a);

	assert(inserted);
	assert(tree.root == &a.node);
	assert(item_tree_get_count(&tree) == 1);
	assert(item_tree_get_depth(&a) == 0);
	assert(a.node.parent == NULL);
	assert(a.node.first_child == NULL);
}

/* A second root B must leave the existing root A in place. */
static void test_set_root_rejects_second_root(void) {
	item_tree tree;
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &a);
	assert(inserted);

	inserted = item_tree_set_root(&tree, &b);

	assert(!inserted);
	assert(tree.root == &a.node);
	assert(item_tree_get_count(&tree) == 1);
	assert(b.node.parent == NULL);
}

/* B in A(B) cannot also become the root of an empty tree. */
static void test_set_root_rejects_child_in_another_tree(void) {
	item_tree tree;
	item_tree other;
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	item_tree_init(&other);
	inserted = item_tree_set_root(&tree, &a);
	assert(inserted);
	inserted = item_tree_add_first_child(&tree, &a, &b);
	assert(inserted);

	inserted = item_tree_set_root(&other, &b);

	assert(!inserted);
	assert(other.root == NULL);
	assert(a.node.first_child == &b.node);
	assert(b.node.parent == &a.node);
}

/* Adding A to R makes it both endpoints of R's child list. */
static void test_add_first_child_to_leaf(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);

	inserted = item_tree_add_first_child(&tree, &root, &a);

	assert(inserted);
	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &a.node);
	assert(a.node.parent == &root.node);
	assert(a.node.prev_sibling == NULL);
	assert(a.node.next_sibling == NULL);
	assert(a.node.first_child == NULL);
}

/* Prepending A to R(B) gives R(A, B) and keeps B last. */
static void test_add_first_child_before_existing_child(void) {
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
	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &b.node);
	assert(a.node.parent == &root.node);
	assert(a.node.prev_sibling == NULL);
	assert(a.node.next_sibling == &b.node);
	assert(b.node.prev_sibling == &a.node);
	assert(b.node.next_sibling == NULL);
}

/* Appending B to R(A) gives R(A, B) and keeps A first. */
static void test_add_last_child_after_existing_child(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_first_child(&tree, &root, &a);
	assert(inserted);

	inserted = item_tree_add_last_child(&tree, &root, &b);

	assert(inserted);
	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &b.node);
	assert(b.node.parent == &root.node);
	assert(a.node.next_sibling == &b.node);
	assert(b.node.prev_sibling == &a.node);
	assert(b.node.next_sibling == NULL);
	assert(item_tree_get_count(&tree) == 3);
}

/* Inserting A before B in R(B) changes the first child to A. */
static void test_insert_before_first_child(void) {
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

	inserted = item_tree_insert_before(&tree, &b, &a);

	assert(inserted);
	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &b.node);
	assert(a.node.parent == &root.node);
	assert(a.node.prev_sibling == NULL);
	assert(a.node.next_sibling == &b.node);
	assert(b.node.prev_sibling == &a.node);
}

/* Inserting B after A in R(A) changes the last child to B. */
static void test_insert_after_last_child(void) {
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
	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &b.node);
	assert(b.node.parent == &root.node);
	assert(a.node.next_sibling == &b.node);
	assert(b.node.prev_sibling == &a.node);
	assert(b.node.next_sibling == NULL);
}

/* Inserting B before C turns R(A, C) into R(A, B, C). */
static void test_insert_before_interior_child(void) {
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
	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &c.node);
	assert(b.node.parent == &root.node);
	assert(a.node.next_sibling == &b.node);
	assert(b.node.prev_sibling == &a.node);
	assert(b.node.next_sibling == &c.node);
	assert(c.node.prev_sibling == &b.node);
}

/* Inserting B after A turns R(A, C) into R(A, B, C). */
static void test_insert_after_interior_child(void) {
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

	inserted = item_tree_insert_after(&tree, &a, &b);

	assert(inserted);
	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &c.node);
	assert(b.node.parent == &root.node);
	assert(a.node.next_sibling == &b.node);
	assert(b.node.prev_sibling == &a.node);
	assert(b.node.next_sibling == &c.node);
	assert(c.node.prev_sibling == &b.node);
}

static void check_node_links(const struct item* node, const struct item* parent,
		const struct item* prev, const struct item* next,
		const struct item* first_child, const struct item* last_child) {
	assert(item_tree_get_parent(node) == parent);
	assert(item_tree_get_prev_sibling(node) == prev);
	assert(item_tree_get_next_sibling(node) == next);
	assert(item_tree_get_first_child(node) == first_child);
	assert(item_tree_get_last_child(node) == last_child);
}

/* Preserve C's child X as R(C(X)) grows to R(A,C(X)), R(A,B,C(X)) and R(A,B,C(X),D). */
static void test_mixed_sibling_insertions_preserve_every_level(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item d = {0};
	struct item x = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	assert(tree.root == &root.node);
	check_node_links(&root, NULL, NULL, NULL, NULL, NULL);

	inserted = item_tree_add_last_child(&tree, &root, &c);

	assert(inserted);
	assert(tree.root == &root.node);
	check_node_links(&root, NULL, NULL, NULL, &c, &c);
	check_node_links(&c, &root, NULL, NULL, NULL, NULL);

	inserted = item_tree_add_first_child(&tree, &c, &x);

	assert(inserted);
	assert(tree.root == &root.node);
	check_node_links(&root, NULL, NULL, NULL, &c, &c);
	check_node_links(&c, &root, NULL, NULL, &x, &x);
	check_node_links(&x, &c, NULL, NULL, NULL, NULL);

	inserted = item_tree_add_first_child(&tree, &root, &a);

	assert(inserted);
	assert(tree.root == &root.node);
	check_node_links(&root, NULL, NULL, NULL, &a, &c);
	check_node_links(&a, &root, NULL, &c, NULL, NULL);
	check_node_links(&c, &root, &a, NULL, &x, &x);
	check_node_links(&x, &c, NULL, NULL, NULL, NULL);

	inserted = item_tree_insert_before(&tree, &c, &b);

	assert(inserted);
	assert(tree.root == &root.node);
	check_node_links(&root, NULL, NULL, NULL, &a, &c);
	check_node_links(&a, &root, NULL, &b, NULL, NULL);
	check_node_links(&b, &root, &a, &c, NULL, NULL);
	check_node_links(&c, &root, &b, NULL, &x, &x);
	check_node_links(&x, &c, NULL, NULL, NULL, NULL);

	inserted = item_tree_insert_after(&tree, &c, &d);

	assert(inserted);
	assert(tree.root == &root.node);
	check_node_links(&root, NULL, NULL, NULL, &a, &d);
	check_node_links(&a, &root, NULL, &b, NULL, NULL);
	check_node_links(&b, &root, &a, &c, NULL, NULL);
	check_node_links(&c, &root, &b, &d, &x, &x);
	check_node_links(&x, &c, NULL, NULL, NULL, NULL);
	check_node_links(&d, &root, &c, NULL, NULL, NULL);
	assert(item_tree_get_count(&tree) == 6);
}

/* A root cannot have a preceding sibling. A and B stay separate. */
static void test_insert_before_root_fails(void) {
	item_tree tree;
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &a);
	assert(inserted);

	inserted = item_tree_insert_before(&tree, &a, &b);

	assert(!inserted);
	assert(tree.root == &a.node);
	assert(a.node.prev_sibling == NULL);
	assert(b.node.next_sibling == NULL);
	assert(b.node.parent == NULL);
}

/* A root cannot have a following sibling. A and B stay separate. */
static void test_insert_after_root_fails(void) {
	item_tree tree;
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &a);
	assert(inserted);

	inserted = item_tree_insert_after(&tree, &a, &b);

	assert(!inserted);
	assert(tree.root == &a.node);
	assert(a.node.next_sibling == NULL);
	assert(b.node.prev_sibling == NULL);
	assert(b.node.parent == NULL);
}

/* Trying to attach R below B must preserve R(A(B)) without a cycle. */
static void test_cannot_attach_root_below_descendant(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_first_child(&tree, &root, &a);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &a, &b);
	assert(inserted);

	inserted = item_tree_add_last_child(&tree, &b, &root);

	assert(!inserted);
	assert(root.node.parent == NULL);
	assert(root.node.first_child == &a.node);
	assert(a.node.first_child == &b.node);
	assert(b.node.first_child == NULL);
	assert(item_tree_get_depth(&b) == 2);
}

/* Adding A as a child of B must leave R(A, B) intact until A is detached. */
static void test_cannot_attach_linked_child_twice(void) {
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
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	inserted = item_tree_add_first_child(&tree, &b, &a);

	assert(!inserted);
	assert(a.node.parent == &root.node);
	assert(a.node.next_sibling == &b.node);
	assert(b.node.prev_sibling == &a.node);
	assert(b.node.first_child == NULL);
	assert(item_tree_get_count(&tree) == 3);
}

/* Detaching A from R(A) leaves R and A as separate leaves. */
static void test_detach_only_child_restores_leaf(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &a);
	assert(inserted);

	item_tree_detach(&tree, &a);

	assert(root.node.first_child == NULL);
	assert(root.node.last_child == NULL);
	assert(a.node.parent == NULL);
	assert(a.node.prev_sibling == NULL);
	assert(a.node.next_sibling == NULL);
	assert(item_tree_get_count(&tree) == 1);
}

/* Detaching A from R(A, B) makes B both first and last. */
static void test_detach_first_child(void) {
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
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	item_tree_detach(&tree, &a);

	assert(root.node.first_child == &b.node);
	assert(root.node.last_child == &b.node);
	assert(b.node.prev_sibling == NULL);
	assert(b.node.parent == &root.node);
	assert(a.node.parent == NULL);
	assert(a.node.next_sibling == NULL);
}

/* Detaching B from R(A, B) makes A both first and last. */
static void test_detach_last_child(void) {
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
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	item_tree_detach(&tree, &b);

	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &a.node);
	assert(a.node.next_sibling == NULL);
	assert(a.node.parent == &root.node);
	assert(b.node.parent == NULL);
	assert(b.node.prev_sibling == NULL);
}

/* Detaching B from R(A, B(X), C) leaves R(A, C) and B(X). */
static void test_detach_middle_subtree(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item c = {0};
	struct item x = {0};
	bool inserted;

	item_tree_init(&tree);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &c);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &b, &x);
	assert(inserted);

	item_tree_detach(&tree, &b);

	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &c.node);
	assert(a.node.next_sibling == &c.node);
	assert(c.node.prev_sibling == &a.node);
	assert(b.node.parent == NULL);
	assert(b.node.prev_sibling == NULL);
	assert(b.node.next_sibling == NULL);
	assert(b.node.first_child == &x.node);
	assert(b.node.last_child == &x.node);
	assert(x.node.parent == &b.node);
	assert(item_tree_get_depth(&x) == 1);
	assert(item_tree_get_count(&tree) == 3);
}

/* Detaching R from R(A, B) empties the tree and preserves both children. */
static void test_detach_root_preserves_descendants(void) {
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
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	item_tree_detach(&tree, &root);

	assert(tree.root == NULL);
	assert(root.node.first_child == &a.node);
	assert(root.node.last_child == &b.node);
	assert(a.node.parent == &root.node);
	assert(b.node.parent == &root.node);
	assert(a.node.next_sibling == &b.node);
	assert(b.node.prev_sibling == &a.node);
}

/* Move A(X) from R(A(X), B) to R(B(A(X))). X must now have depth three. */
static void test_reattach_subtree_at_new_depth(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item x = {0};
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
	item_tree_detach(&tree, &a);

	inserted = item_tree_add_first_child(&tree, &b, &a);

	assert(inserted);
	assert(root.node.first_child == &b.node);
	assert(root.node.last_child == &b.node);
	assert(b.node.first_child == &a.node);
	assert(a.node.parent == &b.node);
	assert(a.node.first_child == &x.node);
	assert(x.node.parent == &a.node);
	assert(item_tree_get_depth(&x) == 3);
	assert(item_tree_get_count(&tree) == 4);
}

/* Move A(X) from R(A(X), B) to the root of an empty tree, leaving R(B). */
static void test_move_subtree_to_another_tree(void) {
	item_tree tree;
	item_tree other;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item x = {0};
	bool inserted;

	item_tree_init(&tree);
	item_tree_init(&other);
	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = item_tree_add_last_child(&tree, &a, &x);
	assert(inserted);
	item_tree_detach(&tree, &a);

	inserted = item_tree_set_root(&other, &a);

	assert(inserted);
	assert(item_tree_get_count(&tree) == 2);
	assert(other.root == &a.node);
	assert(item_tree_get_count(&other) == 2);
	assert(a.node.first_child == &x.node);
	assert(x.node.parent == &a.node);
	assert(item_tree_get_depth(&x) == 1);
}

/* Preorder on an empty tree must immediately return NULL. */
static void test_preorder_empty_tree(void) {
	item_tree tree;
	item_tree_iter iter;
	struct item* current;

	item_tree_init(&tree);
	item_tree_get_iter(&tree, &iter);

	current = item_tree_iter_next(&iter);

	assert(current == NULL);
}

/* Postorder on an empty tree must return NULL without descending. */
static void test_postorder_empty_tree(void) {
	item_tree tree;
	item_tree_iter iter;
	struct item* current;

	item_tree_init(&tree);
	item_tree_get_postorder_iter(&tree, &iter);

	current = item_tree_iter_next(&iter);

	assert(current == NULL);
}

/* Preorder of R(A(X), B(Y)) is R, A, X, B, Y. Exhaustion is stable. */
static void test_preorder_visits_parent_before_children(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item x = {0};
	struct item y = {0};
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
	inserted = item_tree_add_last_child(&tree, &b, &y);
	assert(inserted);
	item_tree_get_iter(&tree, &iter);

	current = item_tree_iter_next(&iter);
	assert(current == &root);

	current = item_tree_iter_next(&iter);
	assert(current == &a);

	current = item_tree_iter_next(&iter);
	assert(current == &x);

	current = item_tree_iter_next(&iter);
	assert(current == &b);

	current = item_tree_iter_next(&iter);
	assert(current == &y);

	current = item_tree_iter_next(&iter);
	assert(current == NULL);

	current = item_tree_iter_next(&iter);
	assert(current == NULL);
}

/* Postorder of R(A(X), B(Y)) is X, A, Y, B, R. Exhaustion is stable. */
static void test_postorder_visits_parent_after_children(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
	struct item x = {0};
	struct item y = {0};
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
	inserted = item_tree_add_last_child(&tree, &b, &y);
	assert(inserted);
	item_tree_get_postorder_iter(&tree, &iter);

	current = item_tree_iter_next(&iter);
	assert(current == &x);

	current = item_tree_iter_next(&iter);
	assert(current == &a);

	current = item_tree_iter_next(&iter);
	assert(current == &y);

	current = item_tree_iter_next(&iter);
	assert(current == &b);

	current = item_tree_iter_next(&iter);
	assert(current == &root);

	current = item_tree_iter_next(&iter);
	assert(current == NULL);

	current = item_tree_iter_next(&iter);
	assert(current == NULL);
}

/* In R(A(X), B), preorder from A visits only A and X. */
static void test_subtree_preorder_stops_before_next_sibling(void) {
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
	inserted = item_tree_add_first_child(&tree, &a, &x);
	assert(inserted);
	item_tree_get_subtree_iter(&a, LWC_TREE_PREORDER, &iter);

	current = item_tree_iter_next(&iter);
	assert(current == &a);

	current = item_tree_iter_next(&iter);
	assert(current == &x);

	current = item_tree_iter_next(&iter);
	assert(current == NULL);
}

/* In R(A(X), B), postorder from A visits only X and A. */
static void test_subtree_postorder_stops_before_next_sibling(void) {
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
	inserted = item_tree_add_first_child(&tree, &a, &x);
	assert(inserted);
	item_tree_get_subtree_iter(&a, LWC_TREE_POSTORDER, &iter);

	current = item_tree_iter_next(&iter);
	assert(current == &x);

	current = item_tree_iter_next(&iter);
	assert(current == &a);

	current = item_tree_iter_next(&iter);
	assert(current == NULL);
}

/* Detach A, B, then R during postorder of R(A, B). All nodes end up separate. */
static void test_postorder_allows_detaching_each_current_node(void) {
	item_tree tree;
	struct item root = {0};
	struct item a = {0};
	struct item b = {0};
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
	item_tree_get_postorder_iter(&tree, &iter);

	current = item_tree_iter_next(&iter);
	assert(current == &a);
	item_tree_detach(&tree, current);

	current = item_tree_iter_next(&iter);
	assert(current == &b);
	item_tree_detach(&tree, current);

	current = item_tree_iter_next(&iter);
	assert(current == &root);
	item_tree_detach(&tree, current);

	current = item_tree_iter_next(&iter);

	assert(current == NULL);
	assert(tree.root == NULL);
	assert(root.node.first_child == NULL);
	assert(a.node.parent == NULL);
	assert(b.node.parent == NULL);
}

int main(void) {
	test_init_creates_empty_tree();
	test_init_node_resets_all_links();
	test_set_root_creates_single_node_tree();
	test_set_root_rejects_second_root();
	test_set_root_rejects_child_in_another_tree();
	test_add_first_child_to_leaf();
	test_add_first_child_before_existing_child();
	test_add_last_child_after_existing_child();
	test_insert_before_first_child();
	test_insert_after_last_child();
	test_insert_before_interior_child();
	test_insert_after_interior_child();
	test_mixed_sibling_insertions_preserve_every_level();
	test_insert_before_root_fails();
	test_insert_after_root_fails();
	test_cannot_attach_root_below_descendant();
	test_cannot_attach_linked_child_twice();
	test_detach_only_child_restores_leaf();
	test_detach_first_child();
	test_detach_last_child();
	test_detach_middle_subtree();
	test_detach_root_preserves_descendants();
	test_reattach_subtree_at_new_depth();
	test_move_subtree_to_another_tree();
	test_preorder_empty_tree();
	test_postorder_empty_tree();
	test_preorder_visits_parent_before_children();
	test_postorder_visits_parent_after_children();
	test_subtree_preorder_stops_before_next_sibling();
	test_subtree_postorder_stops_before_next_sibling();
	test_postorder_allows_detaching_each_current_node();

	return 0;
}
