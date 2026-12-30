/**
 * @file
 * @brief Checks subtree moves against independent arrays of child indices.
 */
#include <lwc/tree.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

struct item {
	struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(item_tree, struct item, node)
#include <lwc/template.h>

enum { NODE_COUNT = 16 };

struct children {
	size_t ids[NODE_COUNT];
	size_t count;
};

struct fixture {
	item_tree tree;
	struct item nodes[NODE_COUNT];
	size_t parent[NODE_COUNT];
	struct children children[NODE_COUNT];
};

/* The reference walk recurses only through the fixed-size array model. */
static void check_subtree(struct fixture* state, size_t id, size_t depth,
		item_tree_iter* preorder, item_tree_iter* postorder) {
	struct children* children = &state->children[id];
	struct item* node = &state->nodes[id];
	struct item* child;
	struct item* visited;
	size_t count = children->count;
	size_t i;

	visited = item_tree_iter_next(preorder);
	assert(visited == node);
	assert(item_tree_get_depth(node) == depth);
	if(count == 0) {
		assert(item_tree_is_leaf(node));
	} else {
		assert(!item_tree_is_leaf(node));
	}

	assert(item_tree_get_first_child(node) == (count == 0 ? NULL : &state->nodes[children->ids[0]]));
	assert(item_tree_get_last_child(node) == (count == 0 ? NULL : &state->nodes[children->ids[count - 1]]));

	for(i = 0; i < count; i++) {
		child = &state->nodes[children->ids[i]];
		assert(item_tree_get_parent(child) == node);
		assert(item_tree_get_prev_sibling(child) == (i == 0 ? NULL : &state->nodes[children->ids[i - 1]]));
		assert(item_tree_get_next_sibling(child) == (i + 1 == count ? NULL : &state->nodes[children->ids[i + 1]]));
		check_subtree(state, children->ids[i], depth + 1, preorder, postorder);
	}

	visited = item_tree_iter_next(postorder);
	assert(visited == node);
}

/* Both independent iterators must stop immediately after the expected visits. */
static void check_tree(struct fixture* state) {
	item_tree_iter preorder;
	item_tree_iter postorder;
	struct item* visited;

	assert(item_tree_get_root(&state->tree) == &state->nodes[0]);
	assert(state->nodes[0].node.parent == NULL);
	assert(state->nodes[0].node.prev_sibling == NULL);
	assert(state->nodes[0].node.next_sibling == NULL);
	item_tree_get_iter(&state->tree, &preorder);
	item_tree_get_postorder_iter(&state->tree, &postorder);
	check_subtree(state, 0, 0, &preorder, &postorder);

	visited = item_tree_iter_next(&preorder);
	assert(visited == NULL);
	visited = item_tree_iter_next(&postorder);
	assert(visited == NULL);
	assert(item_tree_get_count(&state->tree) == NODE_COUNT);
}

/* Select a parent outside the moving subtree by following model links to root 0. */
static size_t choose_parent(const struct fixture* state, size_t moving) {
	size_t parent;
	size_t ancestor;

	do {
		parent = (size_t)rand() % NODE_COUNT;
		ancestor = parent;
		while(ancestor != 0 && ancestor != moving) {
			ancestor = state->parent[ancestor];
		}
	} while(ancestor == moving);

	return parent;
}

/* Detach one branch and insert it at a random position under a valid parent. */
static void move_subtree(struct fixture* state) {
	size_t moving = 1 + (size_t)rand() % (NODE_COUNT - 1);
	size_t parent = choose_parent(state, moving);
	struct children* old = &state->children[state->parent[moving]];
	struct children* target = &state->children[parent];
	struct item* node = &state->nodes[moving];
	struct item* position;
	size_t index;
	size_t i;
	bool inserted;

	item_tree_detach(&state->tree, node);
	assert(item_tree_get_parent(node) == NULL);
	assert(item_tree_get_prev_sibling(node) == NULL);
	assert(item_tree_get_next_sibling(node) == NULL);

	for(i = 0; i < old->count; i++) {
		if(old->ids[i] == moving)
			break;
	}

	assert(i < old->count);
	old->count--;
	for(; i < old->count; i++) {
		old->ids[i] = old->ids[i + 1];
	}

	index = (size_t)rand() % (target->count + 1);
	if(index == 0) {
		inserted = item_tree_add_first_child(&state->tree, &state->nodes[parent], node);
	} else if(index == target->count) {
		inserted = item_tree_add_last_child(&state->tree, &state->nodes[parent], node);
	} else if(rand() % 2 == 0) {
		position = &state->nodes[target->ids[index]];
		inserted = item_tree_insert_before(&state->tree, position, node);
	} else {
		position = &state->nodes[target->ids[index - 1]];
		inserted = item_tree_insert_after(&state->tree, position, node);
	}

	assert(inserted);
	for(i = target->count; i > index; i--) {
		target->ids[i] = target->ids[i - 1];
	}

	target->ids[index] = moving;
	target->count++;
	state->parent[moving] = parent;
}

/* Start with all children under root 0 and verify the full tree after every move. */
int main(void) {
	struct fixture state = {0};
	bool inserted;
	size_t i;
	int step;

	item_tree_init(&state.tree);
	inserted = item_tree_set_root(&state.tree, &state.nodes[0]);
	assert(inserted);
	for(i = 1; i < NODE_COUNT; i++) {
		inserted = item_tree_add_last_child(&state.tree, &state.nodes[0], &state.nodes[i]);
		assert(inserted);
		state.children[0].ids[i - 1] = i;
		state.children[0].count++;
	}

	check_tree(&state);
	srand(42);
	for(step = 0; step < 10000; step++) {
		move_subtree(&state);
		check_tree(&state);
	}

	return 0;
}
