/**
 * @file
 * @brief Verifies red-black rotations, recoloring and links with fixed inputs.
 */
#include <lwc/rbtree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* An empty tree has no endpoints and its iterator stays exhausted. */
static void test_init_has_no_nodes(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_iter iter;
	struct lwc_rbtree_node* node;

	lwc_rbtree_init(&tree);

	assert(tree.root == NULL);
	assert(lwc_rbtree_is_empty(&tree));
	assert(lwc_rbtree_get_count(&tree) == 0);
	assert(lwc_rbtree_get_first(&tree) == NULL);
	assert(lwc_rbtree_get_last(&tree) == NULL);

	lwc_rbtree_get_iter(&tree, &iter);
	node = lwc_rbtree_iter_next(&iter);
	assert(node == NULL);
	node = lwc_rbtree_iter_next(&iter);
	assert(node == NULL);
}

/* Inserting the first node turns [] into a single black root [1]. */
static void test_insert_creates_black_root(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;

	lwc_rbtree_init(&tree);

	lwc_rbtree_insert(&tree, NULL, &tree.root, &one);

	assert(tree.root == &one);
	assert(!one.red);
	assert(one.parent == NULL);
	assert(one.left == NULL);
	assert(one.right == NULL);
	assert(!lwc_rbtree_is_empty(&tree));
	assert(lwc_rbtree_get_count(&tree) == 1);
	assert(lwc_rbtree_get_first(&tree) == &one);
	assert(lwc_rbtree_get_last(&tree) == &one);
}

/* The left chain 3, 2, 1 rotates to a black 2 with red children 1 and 3. */
static void test_insert_left_left_rotates_right(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &three);
	lwc_rbtree_insert(&tree, &three, &three.left, &two);

	lwc_rbtree_insert(&tree, &two, &two.left, &one);

	assert(tree.root == &two);
	assert(two.parent == NULL);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(one.parent == &two);
	assert(three.parent == &two);
	assert(three.left == NULL);
	assert(!two.red);
	assert(one.red);
	assert(three.red);
}

/* Inserting 2 between 1 and its parent 3 requires a left-right rotation. */
static void test_insert_left_right_promotes_new_node(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &three);
	lwc_rbtree_insert(&tree, &three, &three.left, &one);

	lwc_rbtree_insert(&tree, &one, &one.right, &two);

	assert(tree.root == &two);
	assert(two.parent == NULL);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(one.parent == &two);
	assert(three.parent == &two);
	assert(one.right == NULL);
	assert(three.left == NULL);
	assert(!two.red);
	assert(one.red);
	assert(three.red);
}

/* Inserting 2 between 3 and its parent 1 requires a right-left rotation. */
static void test_insert_right_left_promotes_new_node(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &one);
	lwc_rbtree_insert(&tree, &one, &one.right, &three);

	lwc_rbtree_insert(&tree, &three, &three.left, &two);

	assert(tree.root == &two);
	assert(two.parent == NULL);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(one.parent == &two);
	assert(three.parent == &two);
	assert(one.right == NULL);
	assert(three.left == NULL);
	assert(!two.red);
	assert(one.red);
	assert(three.red);
}

/* In [1..7] rooted at 2, adding 8 recolors 5 and 7, then promotes 4 over 2. */
static void test_insert_recolors_then_rotates_at_grandparent(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;
	struct lwc_rbtree_node four;
	struct lwc_rbtree_node five;
	struct lwc_rbtree_node six;
	struct lwc_rbtree_node seven;
	struct lwc_rbtree_node eight;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &one);
	lwc_rbtree_insert(&tree, &one, &one.right, &two);
	lwc_rbtree_insert(&tree, &two, &two.right, &three);
	lwc_rbtree_insert(&tree, &three, &three.right, &four);
	lwc_rbtree_insert(&tree, &four, &four.right, &five);
	lwc_rbtree_insert(&tree, &five, &five.right, &six);
	lwc_rbtree_insert(&tree, &six, &six.right, &seven);
	assert(tree.root == &two);

	lwc_rbtree_insert(&tree, &seven, &seven.right, &eight);

	assert(tree.root == &four);
	assert(!four.red);
	assert(four.left == &two);
	assert(four.right == &six);
	assert(two.red);
	assert(six.red);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(three.parent == &two);
	assert(six.left == &five);
	assert(six.right == &seven);
	assert(!one.red);
	assert(!three.red);
	assert(!five.red);
	assert(!seven.red);
	assert(seven.right == &eight);
	assert(eight.red);
	assert(lwc_rbtree_get_count(&tree) == 8);
}

/* In [1, 2, 3, 4, 5], links cross subtrees at 4 and stop at the endpoints. */
static void test_neighbors_descend_and_climb_across_subtrees(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;
	struct lwc_rbtree_node four;
	struct lwc_rbtree_node five;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &four);
	lwc_rbtree_insert(&tree, &four, &four.left, &two);
	lwc_rbtree_insert(&tree, &four, &four.right, &five);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);
	lwc_rbtree_insert(&tree, &two, &two.right, &three);

	assert(lwc_rbtree_get_first(&tree) == &one);
	assert(lwc_rbtree_get_last(&tree) == &five);
	assert(lwc_rbtree_get_prev(&one) == NULL);
	assert(lwc_rbtree_get_next(&one) == &two);
	assert(lwc_rbtree_get_prev(&four) == &three);
	assert(lwc_rbtree_get_next(&three) == &four);
	assert(lwc_rbtree_get_next(&four) == &five);
	assert(lwc_rbtree_get_prev(&five) == &four);
	assert(lwc_rbtree_get_next(&five) == NULL);
}

/* Removing the only black node changes [1] to [] with no parent to repair. */
static void test_remove_only_root(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &one);

	lwc_rbtree_remove(&tree, &one);

	assert(tree.root == NULL);
	assert(lwc_rbtree_is_empty(&tree));
	assert(lwc_rbtree_get_count(&tree) == 0);
}

/* Remove 2 from [1, 2] and turn its red left child into the new black root. */
static void test_remove_root_with_left_child(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &two);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);

	lwc_rbtree_remove(&tree, &two);

	assert(tree.root == &one);
	assert(one.parent == NULL);
	assert(!one.red);
	assert(two.left == NULL);
	assert(lwc_rbtree_get_count(&tree) == 1);
}

/* In [1, 2, 3, 4], removing 3 puts its red right child 4 under 2 as black. */
static void test_remove_black_node_with_right_child(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;
	struct lwc_rbtree_node four;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &two);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);
	lwc_rbtree_insert(&tree, &two, &two.right, &three);
	lwc_rbtree_insert(&tree, &three, &three.right, &four);

	lwc_rbtree_remove(&tree, &three);

	assert(two.right == &four);
	assert(four.parent == &two);
	assert(!four.red);
	assert(three.parent == NULL);
	assert(three.right == NULL);
}

/* Remove black 2 from [1, 2, 3]. Its direct successor 3 becomes root and 1 turns red. */
static void test_remove_root_repairs_under_direct_successor(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node zero;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &two);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);
	lwc_rbtree_insert(&tree, &two, &two.right, &three);
	lwc_rbtree_insert(&tree, &one, &one.left, &zero);
	lwc_rbtree_remove(&tree, &zero);

	lwc_rbtree_remove(&tree, &two);

	assert(tree.root == &three);
	assert(three.parent == NULL);
	assert(three.left == &one);
	assert(three.right == NULL);
	assert(!three.red);
	assert(one.parent == &three);
	assert(one.red);
	assert(two.left == NULL);
	assert(two.right == NULL);
	assert(lwc_rbtree_get_count(&tree) == 2);
}

/* Remove 2 from [1..6]. The successor 3 replaces 2 and its child 4 moves under 5. */
static void test_remove_transplants_deep_successor_with_right_child(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;
	struct lwc_rbtree_node four;
	struct lwc_rbtree_node five;
	struct lwc_rbtree_node six;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &two);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);
	lwc_rbtree_insert(&tree, &two, &two.right, &five);
	lwc_rbtree_insert(&tree, &five, &five.left, &three);
	lwc_rbtree_insert(&tree, &five, &five.right, &six);
	lwc_rbtree_insert(&tree, &three, &three.right, &four);

	lwc_rbtree_remove(&tree, &two);

	assert(tree.root == &three);
	assert(three.parent == NULL);
	assert(!three.red);
	assert(three.left == &one);
	assert(three.right == &five);
	assert(one.parent == &three);
	assert(five.parent == &three);
	assert(five.left == &four);
	assert(four.parent == &five);
	assert(!four.red);
	assert(five.right == &six);
	assert(lwc_rbtree_get_count(&tree) == 5);
}

/* Removing 1 from [1..6] promotes red sibling 4 and moves 3 under 2. */
static void test_remove_left_leaf_with_red_sibling(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;
	struct lwc_rbtree_node four;
	struct lwc_rbtree_node five;
	struct lwc_rbtree_node six;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &two);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);
	lwc_rbtree_insert(&tree, &two, &two.right, &four);
	lwc_rbtree_insert(&tree, &four, &four.left, &three);
	lwc_rbtree_insert(&tree, &four, &four.right, &five);
	lwc_rbtree_insert(&tree, &five, &five.right, &six);
	assert(four.red);

	lwc_rbtree_remove(&tree, &one);

	assert(tree.root == &four);
	assert(!four.red);
	assert(four.left == &two);
	assert(!two.red);
	assert(two.left == NULL);
	assert(two.right == &three);
	assert(three.parent == &two);
	assert(three.red);
	assert(four.right == &five);
	assert(five.right == &six);
}

/* Removing 6 from [1..6] promotes red sibling 3 and moves 4 under 5. */
static void test_remove_right_leaf_with_red_sibling(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;
	struct lwc_rbtree_node four;
	struct lwc_rbtree_node five;
	struct lwc_rbtree_node six;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &five);
	lwc_rbtree_insert(&tree, &five, &five.left, &three);
	lwc_rbtree_insert(&tree, &five, &five.right, &six);
	lwc_rbtree_insert(&tree, &three, &three.left, &two);
	lwc_rbtree_insert(&tree, &three, &three.right, &four);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);
	assert(three.red);

	lwc_rbtree_remove(&tree, &six);

	assert(tree.root == &three);
	assert(!three.red);
	assert(three.right == &five);
	assert(!five.red);
	assert(five.right == NULL);
	assert(five.left == &four);
	assert(four.parent == &five);
	assert(four.red);
	assert(three.left == &two);
	assert(two.left == &one);
}

/* In [1, 2, 3, 4] rooted at 2, removing 1 promotes the inner red child 3. */
static void test_remove_promotes_near_red_child(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;
	struct lwc_rbtree_node four;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &two);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);
	lwc_rbtree_insert(&tree, &two, &two.right, &four);
	lwc_rbtree_insert(&tree, &four, &four.left, &three);

	lwc_rbtree_remove(&tree, &one);

	assert(tree.root == &three);
	assert(!three.red);
	assert(three.left == &two);
	assert(three.right == &four);
	assert(two.parent == &three);
	assert(four.parent == &three);
	assert(!two.red);
	assert(!four.red);
}

/* In [1, 2, 3, 4] rooted at 3, removing 4 promotes 2 and blackens 1. */
static void test_remove_blackens_far_red_child(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;
	struct lwc_rbtree_node three;
	struct lwc_rbtree_node four;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &three);
	lwc_rbtree_insert(&tree, &three, &three.left, &two);
	lwc_rbtree_insert(&tree, &three, &three.right, &four);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);

	lwc_rbtree_remove(&tree, &four);

	assert(tree.root == &two);
	assert(!two.red);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(three.parent == &two);
	assert(three.left == NULL);
	assert(three.right == NULL);
	assert(!one.red);
	assert(!three.red);
}

/* Clearing [1, 2] leaves old links intact. Reinserting 2 creates a fresh [2]. */
static void test_clear_allows_reuse_of_former_root(void) {
	struct lwc_rbtree tree;
	struct lwc_rbtree_node one;
	struct lwc_rbtree_node two;

	lwc_rbtree_init(&tree);
	lwc_rbtree_insert(&tree, NULL, &tree.root, &two);
	lwc_rbtree_insert(&tree, &two, &two.left, &one);

	lwc_rbtree_clear(&tree);

	assert(tree.root == NULL);
	assert(lwc_rbtree_get_count(&tree) == 0);
	assert(two.left == &one);
	assert(one.parent == &two);

	lwc_rbtree_insert(&tree, NULL, &tree.root, &two);

	assert(tree.root == &two);
	assert(two.left == NULL);
	assert(lwc_rbtree_get_count(&tree) == 1);
}

int main(void) {
	test_init_has_no_nodes();
	test_insert_creates_black_root();
	test_insert_left_left_rotates_right();
	test_insert_left_right_promotes_new_node();
	test_insert_right_left_promotes_new_node();
	test_insert_recolors_then_rotates_at_grandparent();
	test_neighbors_descend_and_climb_across_subtrees();
	test_remove_only_root();
	test_remove_root_with_left_child();
	test_remove_black_node_with_right_child();
	test_remove_root_repairs_under_direct_successor();
	test_remove_transplants_deep_successor_with_right_child();
	test_remove_left_leaf_with_red_sibling();
	test_remove_right_leaf_with_red_sibling();
	test_remove_promotes_near_red_child();
	test_remove_blackens_far_red_child();
	test_clear_allows_reuse_of_former_root();

	return 0;
}
