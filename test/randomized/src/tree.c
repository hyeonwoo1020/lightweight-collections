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

enum { NODE_COUNT = 16 };

struct children {
	size_t ids[NODE_COUNT];
	size_t count;
};

struct fixture {
	struct lwc_tree tree;
	struct lwc_tree_node nodes[NODE_COUNT];
	size_t parent[NODE_COUNT];
	struct children children[NODE_COUNT];
};

/* The reference walk recurses only through the fixed-size array model. */
static void check_subtree(struct fixture* state, size_t id, size_t depth,
		struct lwc_tree_iter* preorder, struct lwc_tree_iter* postorder) {
	struct children* children = &state->children[id];
	struct lwc_tree_node* node = &state->nodes[id];
	struct lwc_tree_node* child;
	struct lwc_tree_node* visited;
	size_t count = children->count;
	size_t i;

	visited = lwc_tree_iter_next(preorder);
	assert(visited == node);
	assert(lwc_tree_get_depth(node) == depth);
	assert(lwc_tree_is_leaf(node) == (count == 0));
	assert(node->first_child == (count == 0 ? NULL : &state->nodes[children->ids[0]]));
	assert(node->last_child == (count == 0 ? NULL : &state->nodes[children->ids[count - 1]]));

	for(i = 0; i < count; i++) {
		child = &state->nodes[children->ids[i]];
		assert(child->parent == node);
		assert(child->prev_sibling == (i == 0 ? NULL : &state->nodes[children->ids[i - 1]]));
		assert(child->next_sibling == (i + 1 == count ? NULL : &state->nodes[children->ids[i + 1]]));
		check_subtree(state, children->ids[i], depth + 1, preorder, postorder);
	}

	visited = lwc_tree_iter_next(postorder);
	assert(visited == node);
}

/* Both independent iterators must stop immediately after the expected visits. */
static void check_tree(struct fixture* state) {
	struct lwc_tree_iter preorder;
	struct lwc_tree_iter postorder;
	struct lwc_tree_node* visited;

	assert(lwc_tree_get_root(&state->tree) == &state->nodes[0]);
	assert(state->nodes[0].parent == NULL);
	assert(state->nodes[0].prev_sibling == NULL);
	assert(state->nodes[0].next_sibling == NULL);
	lwc_tree_get_iter(&state->tree, &preorder);
	lwc_tree_get_postorder_iter(&state->tree, &postorder);
	check_subtree(state, 0, 0, &preorder, &postorder);

	visited = lwc_tree_iter_next(&preorder);
	assert(visited == NULL);
	visited = lwc_tree_iter_next(&postorder);
	assert(visited == NULL);
	assert(lwc_tree_get_count(&state->tree) == NODE_COUNT);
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
	struct lwc_tree_node* node = &state->nodes[moving];
	struct lwc_tree_node* position;
	size_t index;
	size_t i;
	bool inserted;

	lwc_tree_detach(&state->tree, node);
	assert(node->parent == NULL);
	assert(node->prev_sibling == NULL);
	assert(node->next_sibling == NULL);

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
		inserted = lwc_tree_add_first_child(&state->tree, &state->nodes[parent], node);
	} else if(index == target->count) {
		inserted = lwc_tree_add_last_child(&state->tree, &state->nodes[parent], node);
	} else if(rand() % 2 == 0) {
		position = &state->nodes[target->ids[index]];
		inserted = lwc_tree_insert_before(&state->tree, position, node);
	} else {
		position = &state->nodes[target->ids[index - 1]];
		inserted = lwc_tree_insert_after(&state->tree, position, node);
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

	lwc_tree_init(&state.tree);
	inserted = lwc_tree_set_root(&state.tree, &state.nodes[0]);
	assert(inserted);
	for(i = 1; i < NODE_COUNT; i++) {
		inserted = lwc_tree_add_last_child(&state.tree, &state.nodes[0], &state.nodes[i]);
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
