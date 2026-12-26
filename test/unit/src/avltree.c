/**
 * @file
 * @brief Checks AVL rotations, balance factors and links with fixed inputs.
 */
#include <lwc/avltree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

/* Inserting into [] creates a single root with two empty subtrees. */
static void test_insert_first_node_initializes_all_links(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;

	lwc_avltree_init(&tree);

	lwc_avltree_insert(&tree, NULL, &tree.root, &one);

	assert(tree.root == &one);
	assert(one.parent == NULL);
	assert(one.left == NULL);
	assert(one.right == NULL);
	assert(one.balance == 0);
	assert(lwc_avltree_get_count(&tree) == 1);
	assert(!lwc_avltree_is_empty(&tree));
}

/* Inserting 1 below 3 -> 2 rotates right to give 2 children 1 and 3. */
static void test_insert_left_left_rotates_right(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &three);
	lwc_avltree_insert(&tree, &three, &three.left, &two);
	assert(three.balance == -1);

	lwc_avltree_insert(&tree, &two, &two.left, &one);

	assert(tree.root == &two);
	assert(two.parent == NULL);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(one.parent == &two);
	assert(three.parent == &two);
	assert(three.left == NULL);
	assert(one.balance == 0);
	assert(two.balance == 0);
	assert(three.balance == 0);
}

/* Inserting 3 below 1 -> 2 rotates left to give 2 children 1 and 3. */
static void test_insert_right_right_rotates_left(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &one);
	lwc_avltree_insert(&tree, &one, &one.right, &two);
	assert(one.balance == 1);

	lwc_avltree_insert(&tree, &two, &two.right, &three);

	assert(tree.root == &two);
	assert(two.parent == NULL);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(one.parent == &two);
	assert(three.parent == &two);
	assert(one.right == NULL);
	assert(one.balance == 0);
	assert(two.balance == 0);
	assert(three.balance == 0);
}

/* Inserting 2 between 1 and its parent 3 promotes 2 in a left-right rotation. */
static void test_insert_left_right_promotes_middle_key(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &three);
	lwc_avltree_insert(&tree, &three, &three.left, &one);

	lwc_avltree_insert(&tree, &one, &one.right, &two);

	assert(tree.root == &two);
	assert(two.parent == NULL);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(one.parent == &two);
	assert(three.parent == &two);
	assert(one.right == NULL);
	assert(three.left == NULL);
	assert(one.balance == 0);
	assert(two.balance == 0);
	assert(three.balance == 0);
}

/* Insert 3 into 5(2(1,4),6). Promoting 4 gives 4(2(1,3),5(-,6)). */
static void test_insert_left_right_transfers_left_subtree_of_pivot(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;
	struct lwc_avltree_node four;
	struct lwc_avltree_node five;
	struct lwc_avltree_node six;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &five);
	lwc_avltree_insert(&tree, &five, &five.left, &two);
	lwc_avltree_insert(&tree, &five, &five.right, &six);
	lwc_avltree_insert(&tree, &two, &two.left, &one);
	lwc_avltree_insert(&tree, &two, &two.right, &four);

	lwc_avltree_insert(&tree, &four, &four.left, &three);

	assert(tree.root == &four);
	assert(four.parent == NULL);
	assert(four.left == &two);
	assert(four.right == &five);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(three.parent == &two);
	assert(five.left == NULL);
	assert(five.right == &six);
	assert(two.balance == 0);
	assert(four.balance == 0);
	assert(five.balance == 1);
}

/* Insert 3 into 2(1,5(4,6)). Promoting 4 gives 4(2(1,3),5(-,6)). */
static void test_insert_right_left_transfers_left_subtree_of_pivot(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;
	struct lwc_avltree_node four;
	struct lwc_avltree_node five;
	struct lwc_avltree_node six;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &two);
	lwc_avltree_insert(&tree, &two, &two.left, &one);
	lwc_avltree_insert(&tree, &two, &two.right, &five);
	lwc_avltree_insert(&tree, &five, &five.left, &four);
	lwc_avltree_insert(&tree, &five, &five.right, &six);

	lwc_avltree_insert(&tree, &four, &four.left, &three);

	assert(tree.root == &four);
	assert(four.parent == NULL);
	assert(four.left == &two);
	assert(four.right == &five);
	assert(two.parent == &four);
	assert(five.parent == &four);
	assert(two.right == &three);
	assert(three.parent == &two);
	assert(five.left == NULL);
	assert(two.balance == 0);
	assert(four.balance == 0);
	assert(five.balance == 1);
}

/* In 4(2(1,3),5), crossing from 3 to 4 climbs two links and back descends two. */
static void test_neighbors_cross_subtree_boundaries(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;
	struct lwc_avltree_node four;
	struct lwc_avltree_node five;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &four);
	lwc_avltree_insert(&tree, &four, &four.left, &two);
	lwc_avltree_insert(&tree, &four, &four.right, &five);
	lwc_avltree_insert(&tree, &two, &two.left, &one);
	lwc_avltree_insert(&tree, &two, &two.right, &three);

	assert(lwc_avltree_get_first(&tree) == &one);
	assert(lwc_avltree_get_last(&tree) == &five);
	assert(lwc_avltree_get_prev(&one) == NULL);
	assert(lwc_avltree_get_next(&one) == &two);
	assert(lwc_avltree_get_next(&three) == &four);
	assert(lwc_avltree_get_prev(&four) == &three);
	assert(lwc_avltree_get_next(&four) == &five);
	assert(lwc_avltree_get_prev(&five) == &four);
	assert(lwc_avltree_get_next(&five) == NULL);
}

/* Removing 2 from [1, 2] promotes its only left child 1 to the root. */
static void test_remove_root_with_left_child(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &two);
	lwc_avltree_insert(&tree, &two, &two.left, &one);

	lwc_avltree_remove(&tree, &two);

	assert(tree.root == &one);
	assert(one.parent == NULL);
	assert(one.balance == 0);
	assert(two.left == NULL);
	assert(two.balance == 0);
	assert(lwc_avltree_get_count(&tree) == 1);
}

/* Removing 3 from 2(1,3(-,4)) links 4 to 2 and restores equal heights. */
static void test_remove_right_child_promotes_grandchild(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;
	struct lwc_avltree_node four;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &two);
	lwc_avltree_insert(&tree, &two, &two.left, &one);
	lwc_avltree_insert(&tree, &two, &two.right, &three);
	lwc_avltree_insert(&tree, &three, &three.right, &four);

	lwc_avltree_remove(&tree, &three);

	assert(two.right == &four);
	assert(four.parent == &two);
	assert(two.balance == 0);
	assert(three.parent == NULL);
	assert(three.right == NULL);
	assert(three.balance == 0);
}

/* Removing 2 from 2(1,3) leaves the direct successor 3 with a left child 1. */
static void test_remove_root_with_direct_successor(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &two);
	lwc_avltree_insert(&tree, &two, &two.left, &one);
	lwc_avltree_insert(&tree, &two, &two.right, &three);

	lwc_avltree_remove(&tree, &two);

	assert(tree.root == &three);
	assert(three.parent == NULL);
	assert(three.left == &one);
	assert(three.right == NULL);
	assert(three.balance == -1);
	assert(one.parent == &three);
	assert(two.left == NULL);
	assert(two.right == NULL);
	assert(lwc_avltree_get_count(&tree) == 2);
}

/* In [1..8] rooted at 4, move successor 5 to the root and its child 6 under 7. */
static void test_remove_transplants_successor_with_right_child(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;
	struct lwc_avltree_node four;
	struct lwc_avltree_node five;
	struct lwc_avltree_node six;
	struct lwc_avltree_node seven;
	struct lwc_avltree_node eight;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &four);
	lwc_avltree_insert(&tree, &four, &four.left, &two);
	lwc_avltree_insert(&tree, &four, &four.right, &seven);
	lwc_avltree_insert(&tree, &two, &two.left, &one);
	lwc_avltree_insert(&tree, &two, &two.right, &three);
	lwc_avltree_insert(&tree, &seven, &seven.left, &five);
	lwc_avltree_insert(&tree, &seven, &seven.right, &eight);
	lwc_avltree_insert(&tree, &five, &five.right, &six);

	lwc_avltree_remove(&tree, &four);

	assert(tree.root == &five);
	assert(five.parent == NULL);
	assert(five.left == &two);
	assert(five.right == &seven);
	assert(two.parent == &five);
	assert(seven.parent == &five);
	assert(seven.left == &six);
	assert(six.parent == &seven);
	assert(seven.balance == 0);
	assert(five.balance == 0);
	assert(lwc_avltree_get_count(&tree) == 7);
}

/* Under 6, deleting 1 changes 2(1,4(3,5)) to 4(2(-,3),5).
 * The subtree keeps its height, so the balance of 6 must stay unchanged. */
static void test_remove_rotation_with_balanced_child_stops_at_subtree(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;
	struct lwc_avltree_node four;
	struct lwc_avltree_node five;
	struct lwc_avltree_node six;
	struct lwc_avltree_node seven;
	struct lwc_avltree_node eight;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &six);
	lwc_avltree_insert(&tree, &six, &six.left, &two);
	lwc_avltree_insert(&tree, &six, &six.right, &seven);
	lwc_avltree_insert(&tree, &two, &two.left, &one);
	lwc_avltree_insert(&tree, &two, &two.right, &four);
	lwc_avltree_insert(&tree, &seven, &seven.right, &eight);
	lwc_avltree_insert(&tree, &four, &four.left, &three);
	lwc_avltree_insert(&tree, &four, &four.right, &five);
	assert(six.balance == -1);
	assert(four.balance == 0);

	lwc_avltree_remove(&tree, &one);

	assert(tree.root == &six);
	assert(six.balance == -1);
	assert(six.left == &four);
	assert(four.parent == &six);
	assert(four.left == &two);
	assert(four.right == &five);
	assert(four.balance == -1);
	assert(two.parent == &four);
	assert(two.left == NULL);
	assert(two.right == &three);
	assert(two.balance == 1);
	assert(three.parent == &two);
}

/* Removing 4 from 3(1(-,2),4) requires a double rotation to reach 2(1,3). */
static void test_remove_right_leaf_performs_left_right_rotation(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;
	struct lwc_avltree_node four;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &three);
	lwc_avltree_insert(&tree, &three, &three.left, &one);
	lwc_avltree_insert(&tree, &three, &three.right, &four);
	lwc_avltree_insert(&tree, &one, &one.right, &two);

	lwc_avltree_remove(&tree, &four);

	assert(tree.root == &two);
	assert(two.parent == NULL);
	assert(two.left == &one);
	assert(two.right == &three);
	assert(one.parent == &two);
	assert(three.parent == &two);
	assert(one.balance == 0);
	assert(two.balance == 0);
	assert(three.balance == 0);
}

/* Removing 1 from [1..12] first promotes 3 over 2, then 8 over the root 5. */
static void test_remove_rebalances_two_successive_ancestors(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;
	struct lwc_avltree_node two;
	struct lwc_avltree_node three;
	struct lwc_avltree_node four;
	struct lwc_avltree_node five;
	struct lwc_avltree_node six;
	struct lwc_avltree_node seven;
	struct lwc_avltree_node eight;
	struct lwc_avltree_node nine;
	struct lwc_avltree_node ten;
	struct lwc_avltree_node eleven;
	struct lwc_avltree_node twelve;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &five);
	lwc_avltree_insert(&tree, &five, &five.left, &two);
	lwc_avltree_insert(&tree, &five, &five.right, &eight);
	lwc_avltree_insert(&tree, &two, &two.left, &one);
	lwc_avltree_insert(&tree, &two, &two.right, &three);
	lwc_avltree_insert(&tree, &eight, &eight.left, &six);
	lwc_avltree_insert(&tree, &eight, &eight.right, &ten);
	lwc_avltree_insert(&tree, &three, &three.right, &four);
	lwc_avltree_insert(&tree, &six, &six.right, &seven);
	lwc_avltree_insert(&tree, &ten, &ten.left, &nine);
	lwc_avltree_insert(&tree, &ten, &ten.right, &eleven);
	lwc_avltree_insert(&tree, &eleven, &eleven.right, &twelve);
	assert(tree.root == &five);
	assert(five.left == &two);

	lwc_avltree_remove(&tree, &one);

	assert(tree.root == &eight);
	assert(eight.parent == NULL);
	assert(eight.left == &five);
	assert(eight.right == &ten);
	assert(eight.balance == 0);
	assert(five.parent == &eight);
	assert(five.left == &three);
	assert(five.right == &six);
	assert(five.balance == 0);
	assert(six.parent == &five);
	assert(three.parent == &five);
	assert(three.left == &two);
	assert(three.right == &four);
	assert(three.balance == 0);
	assert(two.parent == &three);
	assert(two.balance == 0);
	assert(lwc_avltree_get_count(&tree) == 11);
}

/* Removing the only node changes [1] to an empty tree with no endpoints. */
static void test_remove_only_node_empties_tree(void) {
	struct lwc_avltree tree;
	struct lwc_avltree_node one;

	lwc_avltree_init(&tree);
	lwc_avltree_insert(&tree, NULL, &tree.root, &one);

	lwc_avltree_remove(&tree, &one);

	assert(tree.root == NULL);
	assert(lwc_avltree_is_empty(&tree));
	assert(lwc_avltree_get_count(&tree) == 0);
	assert(lwc_avltree_get_first(&tree) == NULL);
	assert(lwc_avltree_get_last(&tree) == NULL);
}

int main(void) {
	test_insert_first_node_initializes_all_links();
	test_insert_left_left_rotates_right();
	test_insert_right_right_rotates_left();
	test_insert_left_right_promotes_middle_key();
	test_insert_left_right_transfers_left_subtree_of_pivot();
	test_insert_right_left_transfers_left_subtree_of_pivot();
	test_neighbors_cross_subtree_boundaries();
	test_remove_root_with_left_child();
	test_remove_right_child_promotes_grandchild();
	test_remove_root_with_direct_successor();
	test_remove_transplants_successor_with_right_child();
	test_remove_rotation_with_balanced_child_stops_at_subtree();
	test_remove_right_leaf_performs_left_right_rotation();
	test_remove_rebalances_two_successive_ancestors();
	test_remove_only_node_empties_tree();

	return 0;
}
