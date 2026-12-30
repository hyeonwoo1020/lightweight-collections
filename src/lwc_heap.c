#include "lwc/heap.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_heap)

static void heap_set_node(struct lwc_heap* self, size_t index, struct lwc_heap_node* node) {
	self->nodes[index] = node;
	node->index = index;
}

/* Fill the vacant slot by moving ancestors or descendants one level at a time. */
static void heap_sift(struct lwc_heap* self, size_t start, struct lwc_heap_node* node,
		lwc_heap_compare_fn compare) {
	size_t index = start;
	size_t parent;
	size_t child;

	while(index > 0) {
		parent = (index - 1) / 2;
		if(compare(node, self->nodes[parent]) >= 0)
			break;

		heap_set_node(self, index, self->nodes[parent]);
		index = parent;
	}

	/* A node that moved up already precedes both of its new children. */
	if(index == start) {
		while(index < self->count / 2) {
			child = index * 2 + 1;
			if(child + 1 < self->count && compare(self->nodes[child + 1], self->nodes[child]) < 0)
				child++;

			if(compare(node, self->nodes[child]) <= 0)
				break;

			heap_set_node(self, index, self->nodes[child]);
			index = child;
		}
	}

	heap_set_node(self, index, node);
}

bool lwc_heap_init(struct lwc_heap* self, struct lwc_heap_node** nodes, size_t capacity) {
	if(nodes == NULL)
		return false;

	if(capacity == 0)
		return false;

	self->nodes = nodes;
	self->capacity = capacity;
	self->count = 0;
	return true;
}

void lwc_heap_clear(struct lwc_heap* self) {
	self->count = 0;
}

bool lwc_heap_insert(struct lwc_heap* self, struct lwc_heap_node* node, lwc_heap_compare_fn compare) {
	if(lwc_heap_is_full(self))
		return false;

	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!lwc_heap_contains_node(self, node));

	self->count++;
	heap_sift(self, self->count - 1, node, compare);
	return true;
}

struct lwc_heap_node* lwc_heap_get_top(const struct lwc_heap* self) {
	if(lwc_heap_is_empty(self))
		return NULL;

	return self->nodes[0];
}

struct lwc_heap_node* lwc_heap_pop(struct lwc_heap* self, lwc_heap_compare_fn compare) {
	struct lwc_heap_node* top = lwc_heap_get_top(self);

	if(top != NULL)
		lwc_heap_remove(self, top, compare);

	return top;
}

void lwc_heap_remove(struct lwc_heap* self, struct lwc_heap_node* node, lwc_heap_compare_fn compare) {
	LWC_DEBUG_ASSERT(lwc_heap_contains_node(self, node));
	LWC_DEBUG_ASSERT(node->index < self->count);
	LWC_DEBUG_ASSERT(self->nodes[node->index] == node);

	self->count--;
	if(node->index != self->count)
		heap_sift(self, node->index, self->nodes[self->count], compare);

	self->nodes[self->count] = NULL;
	node->index = SIZE_MAX;
}

void lwc_heap_update(struct lwc_heap* self, struct lwc_heap_node* node, lwc_heap_compare_fn compare) {
	LWC_DEBUG_ASSERT(lwc_heap_contains_node(self, node));
	LWC_DEBUG_ASSERT(node->index < self->count);
	LWC_DEBUG_ASSERT(self->nodes[node->index] == node);

	heap_sift(self, node->index, node, compare);
}

size_t lwc_heap_get_capacity(const struct lwc_heap* self) {
	return self->capacity;
}

size_t lwc_heap_get_count(const struct lwc_heap* self) {
	return self->count;
}

bool lwc_heap_is_empty(const struct lwc_heap* self) {
	return self->count == 0;
}

bool lwc_heap_is_full(const struct lwc_heap* self) {
	return self->count == self->capacity;
}

void lwc_heap_get_iter(const struct lwc_heap* self, struct lwc_heap_iter* iter) {
	iter->heap = self;
	iter->next = 0;
}

struct lwc_heap_node* lwc_heap_iter_next(struct lwc_heap_iter* iter) {
	if(iter->next == iter->heap->count)
		return NULL;

	return iter->heap->nodes[iter->next++];
}
