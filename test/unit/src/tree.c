/**
 * @file
 * @brief Checks ordered children, subtree moves and depth-first traversal.
 */
#include <lwc/tree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Initialization leaves no root and a count of zero. */
static void test_init_creates_empty_tree(void) {
	struct lwc_tree tree;

	lwc_tree_init(&tree);

	assert(lwc_tree_is_empty(&tree));
	assert(lwc_tree_get_root(&tree) == NULL);
	assert(lwc_tree_get_count(&tree) == 0);
}

/* A node with stale pointers must become a detached leaf. */
static void test_init_node_resets_all_links(void) {
	struct lwc_tree_node old = {0};
	struct lwc_tree_node node = { &old, &old, &old, &old, &old };

	lwc_tree_init_node(&node);

	assert(node.parent == NULL);
	assert(node.first_child == NULL);
	assert(node.last_child == NULL);
	assert(node.prev_sibling == NULL);
	assert(node.next_sibling == NULL);
	assert(lwc_tree_is_leaf(&node));
}

/* Setting A as the root of [] produces a single leaf at depth zero. */
static void test_set_root_creates_single_node_tree(void) {
	struct lwc_tree tree;
	struct lwc_tree_node a = {0};
	bool inserted;

	lwc_tree_init(&tree);

	inserted = lwc_tree_set_root(&tree, &a);

	assert(inserted);
	assert(!lwc_tree_is_empty(&tree));
	assert(lwc_tree_get_root(&tree) == &a);
	assert(lwc_tree_get_count(&tree) == 1);
	assert(lwc_tree_get_depth(&a) == 0);
	assert(lwc_tree_get_parent(&a) == NULL);
	assert(lwc_tree_is_leaf(&a));
}

/* A second root B must leave the existing root A in place. */
static void test_set_root_rejects_second_root(void) {
	struct lwc_tree tree;
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &a);
	assert(inserted);

	inserted = lwc_tree_set_root(&tree, &b);

	assert(!inserted);
	assert(lwc_tree_get_root(&tree) == &a);
	assert(lwc_tree_get_count(&tree) == 1);
	assert(b.parent == NULL);
}

/* B in A(B) cannot also become the root of an empty tree. */
static void test_set_root_rejects_child_in_another_tree(void) {
	struct lwc_tree tree;
	struct lwc_tree other;
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	lwc_tree_init(&other);
	inserted = lwc_tree_set_root(&tree, &a);
	assert(inserted);
	inserted = lwc_tree_add_first_child(&tree, &a, &b);
	assert(inserted);

	inserted = lwc_tree_set_root(&other, &b);

	assert(!inserted);
	assert(lwc_tree_is_empty(&other));
	assert(lwc_tree_get_first_child(&a) == &b);
	assert(lwc_tree_get_parent(&b) == &a);
}

/* Clearing A(B) empties the tree handle and leaves the nodes untouched. */
static void test_clear_preserves_links(void) {
	struct lwc_tree tree;
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &a);
	assert(inserted);
	inserted = lwc_tree_add_first_child(&tree, &a, &b);
	assert(inserted);

	lwc_tree_clear(&tree);

	assert(lwc_tree_is_empty(&tree));
	assert(lwc_tree_get_root(&tree) == NULL);
	assert(lwc_tree_get_count(&tree) == 0);
	assert(a.first_child == &b);
	assert(a.last_child == &b);
	assert(b.parent == &a);
}

/* Adding A to R makes it both endpoints of R's child list. */
static void test_add_first_child_to_leaf(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);

	inserted = lwc_tree_add_first_child(&tree, &root, &a);

	assert(inserted);
	assert(lwc_tree_get_first_child(&root) == &a);
	assert(lwc_tree_get_last_child(&root) == &a);
	assert(lwc_tree_get_parent(&a) == &root);
	assert(lwc_tree_get_prev_sibling(&a) == NULL);
	assert(lwc_tree_get_next_sibling(&a) == NULL);
	assert(!lwc_tree_is_leaf(&root));
	assert(lwc_tree_is_leaf(&a));
}

/* Prepending A to R(B) gives R(A, B) and keeps B last. */
static void test_add_first_child_before_existing_child(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	inserted = lwc_tree_add_first_child(&tree, &root, &a);

	assert(inserted);
	assert(root.first_child == &a);
	assert(root.last_child == &b);
	assert(a.parent == &root);
	assert(a.prev_sibling == NULL);
	assert(a.next_sibling == &b);
	assert(b.prev_sibling == &a);
	assert(b.next_sibling == NULL);
}

/* Appending B to R(A) gives R(A, B) and keeps A first. */
static void test_add_last_child_after_existing_child(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_first_child(&tree, &root, &a);
	assert(inserted);

	inserted = lwc_tree_add_last_child(&tree, &root, &b);

	assert(inserted);
	assert(root.first_child == &a);
	assert(root.last_child == &b);
	assert(b.parent == &root);
	assert(lwc_tree_get_next_sibling(&a) == &b);
	assert(lwc_tree_get_prev_sibling(&b) == &a);
	assert(b.next_sibling == NULL);
	assert(lwc_tree_get_count(&tree) == 3);
}

/* Inserting A before B in R(B) changes the first child to A. */
static void test_insert_before_first_child(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	inserted = lwc_tree_insert_before(&tree, &b, &a);

	assert(inserted);
	assert(root.first_child == &a);
	assert(root.last_child == &b);
	assert(a.parent == &root);
	assert(a.prev_sibling == NULL);
	assert(a.next_sibling == &b);
	assert(b.prev_sibling == &a);
}

/* Inserting B after A in R(A) changes the last child to B. */
static void test_insert_after_last_child(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);

	inserted = lwc_tree_insert_after(&tree, &a, &b);

	assert(inserted);
	assert(root.first_child == &a);
	assert(root.last_child == &b);
	assert(b.parent == &root);
	assert(a.next_sibling == &b);
	assert(b.prev_sibling == &a);
	assert(b.next_sibling == NULL);
}

/* Inserting B before C turns R(A, C) into R(A, B, C). */
static void test_insert_before_interior_child(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node c = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &c);
	assert(inserted);

	inserted = lwc_tree_insert_before(&tree, &c, &b);

	assert(inserted);
	assert(root.first_child == &a);
	assert(root.last_child == &c);
	assert(b.parent == &root);
	assert(a.next_sibling == &b);
	assert(b.prev_sibling == &a);
	assert(b.next_sibling == &c);
	assert(c.prev_sibling == &b);
}

/* Inserting B after A turns R(A, C) into R(A, B, C). */
static void test_insert_after_interior_child(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node c = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &c);
	assert(inserted);

	inserted = lwc_tree_insert_after(&tree, &a, &b);

	assert(inserted);
	assert(root.first_child == &a);
	assert(root.last_child == &c);
	assert(b.parent == &root);
	assert(a.next_sibling == &b);
	assert(b.prev_sibling == &a);
	assert(b.next_sibling == &c);
	assert(c.prev_sibling == &b);
}

static void check_node_links(const struct lwc_tree_node* node, const struct lwc_tree_node* parent,
		const struct lwc_tree_node* prev, const struct lwc_tree_node* next,
		const struct lwc_tree_node* first_child, const struct lwc_tree_node* last_child) {
	assert(node->parent == parent);
	assert(node->prev_sibling == prev);
	assert(node->next_sibling == next);
	assert(node->first_child == first_child);
	assert(node->last_child == last_child);
}

/* Preserve C's child X as R(C(X)) grows to R(A,C(X)), R(A,B,C(X)) and R(A,B,C(X),D). */
static void test_mixed_sibling_insertions_preserve_every_level(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node c = {0};
	struct lwc_tree_node d = {0};
	struct lwc_tree_node x = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	assert(tree.root == &root);
	check_node_links(&root, NULL, NULL, NULL, NULL, NULL);

	inserted = lwc_tree_add_last_child(&tree, &root, &c);

	assert(inserted);
	assert(tree.root == &root);
	check_node_links(&root, NULL, NULL, NULL, &c, &c);
	check_node_links(&c, &root, NULL, NULL, NULL, NULL);

	inserted = lwc_tree_add_first_child(&tree, &c, &x);

	assert(inserted);
	assert(tree.root == &root);
	check_node_links(&root, NULL, NULL, NULL, &c, &c);
	check_node_links(&c, &root, NULL, NULL, &x, &x);
	check_node_links(&x, &c, NULL, NULL, NULL, NULL);

	inserted = lwc_tree_add_first_child(&tree, &root, &a);

	assert(inserted);
	assert(tree.root == &root);
	check_node_links(&root, NULL, NULL, NULL, &a, &c);
	check_node_links(&a, &root, NULL, &c, NULL, NULL);
	check_node_links(&c, &root, &a, NULL, &x, &x);
	check_node_links(&x, &c, NULL, NULL, NULL, NULL);

	inserted = lwc_tree_insert_before(&tree, &c, &b);

	assert(inserted);
	assert(tree.root == &root);
	check_node_links(&root, NULL, NULL, NULL, &a, &c);
	check_node_links(&a, &root, NULL, &b, NULL, NULL);
	check_node_links(&b, &root, &a, &c, NULL, NULL);
	check_node_links(&c, &root, &b, NULL, &x, &x);
	check_node_links(&x, &c, NULL, NULL, NULL, NULL);

	inserted = lwc_tree_insert_after(&tree, &c, &d);

	assert(inserted);
	assert(tree.root == &root);
	check_node_links(&root, NULL, NULL, NULL, &a, &d);
	check_node_links(&a, &root, NULL, &b, NULL, NULL);
	check_node_links(&b, &root, &a, &c, NULL, NULL);
	check_node_links(&c, &root, &b, &d, &x, &x);
	check_node_links(&x, &c, NULL, NULL, NULL, NULL);
	check_node_links(&d, &root, &c, NULL, NULL, NULL);
	assert(lwc_tree_get_count(&tree) == 6);
}

/* A root cannot have a preceding sibling. A and B stay separate. */
static void test_insert_before_root_fails(void) {
	struct lwc_tree tree;
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &a);
	assert(inserted);

	inserted = lwc_tree_insert_before(&tree, &a, &b);

	assert(!inserted);
	assert(lwc_tree_get_root(&tree) == &a);
	assert(a.prev_sibling == NULL);
	assert(b.next_sibling == NULL);
	assert(b.parent == NULL);
}

/* A root cannot have a following sibling. A and B stay separate. */
static void test_insert_after_root_fails(void) {
	struct lwc_tree tree;
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &a);
	assert(inserted);

	inserted = lwc_tree_insert_after(&tree, &a, &b);

	assert(!inserted);
	assert(lwc_tree_get_root(&tree) == &a);
	assert(a.next_sibling == NULL);
	assert(b.prev_sibling == NULL);
	assert(b.parent == NULL);
}

/* Trying to attach R below B must preserve R(A(B)) without a cycle. */
static void test_cannot_attach_root_below_descendant(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_first_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &a, &b);
	assert(inserted);

	inserted = lwc_tree_add_last_child(&tree, &b, &root);

	assert(!inserted);
	assert(root.parent == NULL);
	assert(root.first_child == &a);
	assert(a.first_child == &b);
	assert(b.first_child == NULL);
	assert(lwc_tree_get_depth(&b) == 2);
}

/* Adding A as a child of B must leave R(A, B) intact until A is detached. */
static void test_cannot_attach_linked_child_twice(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	inserted = lwc_tree_add_first_child(&tree, &b, &a);

	assert(!inserted);
	assert(a.parent == &root);
	assert(a.next_sibling == &b);
	assert(b.prev_sibling == &a);
	assert(lwc_tree_is_leaf(&b));
	assert(lwc_tree_get_count(&tree) == 3);
}

/* Detaching A from R(A) leaves R and A as separate leaves. */
static void test_detach_only_child_restores_leaf(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);

	lwc_tree_detach(&tree, &a);

	assert(root.first_child == NULL);
	assert(root.last_child == NULL);
	assert(a.parent == NULL);
	assert(a.prev_sibling == NULL);
	assert(a.next_sibling == NULL);
	assert(lwc_tree_get_count(&tree) == 1);
}

/* Detaching A from R(A, B) makes B both first and last. */
static void test_detach_first_child(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	lwc_tree_detach(&tree, &a);

	assert(root.first_child == &b);
	assert(root.last_child == &b);
	assert(b.prev_sibling == NULL);
	assert(b.parent == &root);
	assert(a.parent == NULL);
	assert(a.next_sibling == NULL);
}

/* Detaching B from R(A, B) makes A both first and last. */
static void test_detach_last_child(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	lwc_tree_detach(&tree, &b);

	assert(root.first_child == &a);
	assert(root.last_child == &a);
	assert(a.next_sibling == NULL);
	assert(a.parent == &root);
	assert(b.parent == NULL);
	assert(b.prev_sibling == NULL);
}

/* Detaching B from R(A, B(X), C) leaves R(A, C) and B(X). */
static void test_detach_middle_subtree(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node c = {0};
	struct lwc_tree_node x = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &c);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &b, &x);
	assert(inserted);

	lwc_tree_detach(&tree, &b);

	assert(root.first_child == &a);
	assert(root.last_child == &c);
	assert(a.next_sibling == &c);
	assert(c.prev_sibling == &a);
	assert(b.parent == NULL);
	assert(b.prev_sibling == NULL);
	assert(b.next_sibling == NULL);
	assert(b.first_child == &x);
	assert(b.last_child == &x);
	assert(x.parent == &b);
	assert(lwc_tree_get_depth(&x) == 1);
	assert(lwc_tree_get_count(&tree) == 3);
}

/* Detaching R from R(A, B) empties the tree and preserves both children. */
static void test_detach_root_preserves_descendants(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);

	lwc_tree_detach(&tree, &root);

	assert(lwc_tree_is_empty(&tree));
	assert(lwc_tree_get_root(&tree) == NULL);
	assert(root.first_child == &a);
	assert(root.last_child == &b);
	assert(a.parent == &root);
	assert(b.parent == &root);
	assert(a.next_sibling == &b);
	assert(b.prev_sibling == &a);
}

/* Move A(X) from R(A(X), B) to R(B(A(X))). X must now have depth three. */
static void test_reattach_subtree_at_new_depth(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node x = {0};
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &a, &x);
	assert(inserted);
	lwc_tree_detach(&tree, &a);

	inserted = lwc_tree_add_first_child(&tree, &b, &a);

	assert(inserted);
	assert(root.first_child == &b);
	assert(root.last_child == &b);
	assert(b.first_child == &a);
	assert(a.parent == &b);
	assert(a.first_child == &x);
	assert(x.parent == &a);
	assert(lwc_tree_get_depth(&x) == 3);
	assert(lwc_tree_get_count(&tree) == 4);
}

/* Move A(X) from R(A(X), B) to the root of an empty tree, leaving R(B). */
static void test_move_subtree_to_another_tree(void) {
	struct lwc_tree tree;
	struct lwc_tree other;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node x = {0};
	bool inserted;

	lwc_tree_init(&tree);
	lwc_tree_init(&other);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &a, &x);
	assert(inserted);
	lwc_tree_detach(&tree, &a);

	inserted = lwc_tree_set_root(&other, &a);

	assert(inserted);
	assert(lwc_tree_get_count(&tree) == 2);
	assert(lwc_tree_get_root(&other) == &a);
	assert(lwc_tree_get_count(&other) == 2);
	assert(a.first_child == &x);
	assert(x.parent == &a);
	assert(lwc_tree_get_depth(&x) == 1);
}

/* Preorder on an empty tree must immediately return NULL. */
static void test_preorder_empty_tree(void) {
	struct lwc_tree tree;
	struct lwc_tree_iter iter;
	struct lwc_tree_node* current;

	lwc_tree_init(&tree);
	lwc_tree_get_iter(&tree, &iter);

	current = lwc_tree_iter_next(&iter);

	assert(current == NULL);
}

/* Postorder on an empty tree must return NULL without descending. */
static void test_postorder_empty_tree(void) {
	struct lwc_tree tree;
	struct lwc_tree_iter iter;
	struct lwc_tree_node* current;

	lwc_tree_init(&tree);
	lwc_tree_get_postorder_iter(&tree, &iter);

	current = lwc_tree_iter_next(&iter);

	assert(current == NULL);
}

/* Preorder of R(A(X), B(Y)) is R, A, X, B, Y. Exhaustion is stable. */
static void test_preorder_visits_parent_before_children(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node x = {0};
	struct lwc_tree_node y = {0};
	struct lwc_tree_iter iter;
	struct lwc_tree_node* current;
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &a, &x);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &b, &y);
	assert(inserted);
	lwc_tree_get_iter(&tree, &iter);

	current = lwc_tree_iter_next(&iter);
	assert(current == &root);

	current = lwc_tree_iter_next(&iter);
	assert(current == &a);

	current = lwc_tree_iter_next(&iter);
	assert(current == &x);

	current = lwc_tree_iter_next(&iter);
	assert(current == &b);

	current = lwc_tree_iter_next(&iter);
	assert(current == &y);

	current = lwc_tree_iter_next(&iter);
	assert(current == NULL);

	current = lwc_tree_iter_next(&iter);
	assert(current == NULL);
}

/* Postorder of R(A(X), B(Y)) is X, A, Y, B, R. Exhaustion is stable. */
static void test_postorder_visits_parent_after_children(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node x = {0};
	struct lwc_tree_node y = {0};
	struct lwc_tree_iter iter;
	struct lwc_tree_node* current;
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &a, &x);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &b, &y);
	assert(inserted);
	lwc_tree_get_postorder_iter(&tree, &iter);

	current = lwc_tree_iter_next(&iter);
	assert(current == &x);

	current = lwc_tree_iter_next(&iter);
	assert(current == &a);

	current = lwc_tree_iter_next(&iter);
	assert(current == &y);

	current = lwc_tree_iter_next(&iter);
	assert(current == &b);

	current = lwc_tree_iter_next(&iter);
	assert(current == &root);

	current = lwc_tree_iter_next(&iter);
	assert(current == NULL);

	current = lwc_tree_iter_next(&iter);
	assert(current == NULL);
}

/* In R(A(X), B), preorder from A visits only A and X. */
static void test_subtree_preorder_stops_before_next_sibling(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node x = {0};
	struct lwc_tree_iter iter;
	struct lwc_tree_node* current;
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = lwc_tree_add_first_child(&tree, &a, &x);
	assert(inserted);
	lwc_tree_get_subtree_iter(&a, LWC_TREE_PREORDER, &iter);

	current = lwc_tree_iter_next(&iter);
	assert(current == &a);

	current = lwc_tree_iter_next(&iter);
	assert(current == &x);

	current = lwc_tree_iter_next(&iter);
	assert(current == NULL);
}

/* In R(A(X), B), postorder from A visits only X and A. */
static void test_subtree_postorder_stops_before_next_sibling(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_node x = {0};
	struct lwc_tree_iter iter;
	struct lwc_tree_node* current;
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	inserted = lwc_tree_add_first_child(&tree, &a, &x);
	assert(inserted);
	lwc_tree_get_subtree_iter(&a, LWC_TREE_POSTORDER, &iter);

	current = lwc_tree_iter_next(&iter);
	assert(current == &x);

	current = lwc_tree_iter_next(&iter);
	assert(current == &a);

	current = lwc_tree_iter_next(&iter);
	assert(current == NULL);
}

/* Detach A, B, then R during postorder of R(A, B). All nodes end up separate. */
static void test_postorder_allows_detaching_each_current_node(void) {
	struct lwc_tree tree;
	struct lwc_tree_node root = {0};
	struct lwc_tree_node a = {0};
	struct lwc_tree_node b = {0};
	struct lwc_tree_iter iter;
	struct lwc_tree_node* current;
	bool inserted;

	lwc_tree_init(&tree);
	inserted = lwc_tree_set_root(&tree, &root);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &a);
	assert(inserted);
	inserted = lwc_tree_add_last_child(&tree, &root, &b);
	assert(inserted);
	lwc_tree_get_postorder_iter(&tree, &iter);

	current = lwc_tree_iter_next(&iter);
	assert(current == &a);
	lwc_tree_detach(&tree, current);

	current = lwc_tree_iter_next(&iter);
	assert(current == &b);
	lwc_tree_detach(&tree, current);

	current = lwc_tree_iter_next(&iter);
	assert(current == &root);
	lwc_tree_detach(&tree, current);

	current = lwc_tree_iter_next(&iter);

	assert(current == NULL);
	assert(lwc_tree_is_empty(&tree));
	assert(lwc_tree_is_leaf(&root));
	assert(a.parent == NULL);
	assert(b.parent == NULL);
}

int main(void) {
	test_init_creates_empty_tree();
	test_init_node_resets_all_links();
	test_set_root_creates_single_node_tree();
	test_set_root_rejects_second_root();
	test_set_root_rejects_child_in_another_tree();
	test_clear_preserves_links();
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
