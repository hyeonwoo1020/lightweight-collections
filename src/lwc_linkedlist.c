#include "lwc/linkedlist.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_linkedlist)

void lwc_linkedlist_init(struct lwc_linkedlist* self) {
	self->head = NULL;
	self->tail = NULL;
	self->count = 0;
}

void lwc_linkedlist_clear(struct lwc_linkedlist* self) {
	lwc_linkedlist_init(self);
}

/* A missing neighbor makes the new node the head or tail, or both in an empty list. */
static void link_node(struct lwc_linkedlist* self, struct lwc_linkedlist_node* prev,
		struct lwc_linkedlist_node* next, struct lwc_linkedlist_node* node) {
	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!lwc_linkedlist_contains_node(self, node));

	node->prev = prev;
	node->next = next;

	if(prev != NULL) {
		prev->next = node;
	} else {
		self->head = node;
	}

	if(next != NULL) {
		next->prev = node;
	} else {
		self->tail = node;
	}

	self->count++;
}

void lwc_linkedlist_add_last(struct lwc_linkedlist* self, struct lwc_linkedlist_node* node) {
	link_node(self, self->tail, NULL, node);
}

void lwc_linkedlist_add_first(struct lwc_linkedlist* self, struct lwc_linkedlist_node* node) {
	link_node(self, NULL, self->head, node);
}

void lwc_linkedlist_insert_before(struct lwc_linkedlist* self,
		struct lwc_linkedlist_node* position, struct lwc_linkedlist_node* node) {
	LWC_DEBUG_ASSERT(lwc_linkedlist_contains_node(self, position));
	link_node(self, position->prev, position, node);
}

void lwc_linkedlist_insert_after(struct lwc_linkedlist* self,
		struct lwc_linkedlist_node* position, struct lwc_linkedlist_node* node) {
	LWC_DEBUG_ASSERT(lwc_linkedlist_contains_node(self, position));
	link_node(self, position, position->next, node);
}

void lwc_linkedlist_remove(struct lwc_linkedlist* self, struct lwc_linkedlist_node* node) {
	LWC_DEBUG_ASSERT(lwc_linkedlist_contains_node(self, node));

	if(node->prev != NULL) {
		node->prev->next = node->next;
	} else {
		self->head = node->next;
	}

	if(node->next != NULL) {
		node->next->prev = node->prev;
	} else {
		self->tail = node->prev;
	}

	node->prev = NULL;
	node->next = NULL;
	self->count--;
}

struct lwc_linkedlist_node* lwc_linkedlist_remove_first(struct lwc_linkedlist* self) {
	struct lwc_linkedlist_node* node = self->head;

	if(node != NULL)
		lwc_linkedlist_remove(self, node);

	return node;
}

struct lwc_linkedlist_node* lwc_linkedlist_remove_last(struct lwc_linkedlist* self) {
	struct lwc_linkedlist_node* node = self->tail;

	if(node != NULL)
		lwc_linkedlist_remove(self, node);

	return node;
}

struct lwc_linkedlist_node* lwc_linkedlist_get_first(const struct lwc_linkedlist* self) {
	return self->head;
}

struct lwc_linkedlist_node* lwc_linkedlist_get_last(const struct lwc_linkedlist* self) {
	return self->tail;
}

struct lwc_linkedlist_node* lwc_linkedlist_get_next(const struct lwc_linkedlist_node* node) {
	LWC_DEBUG_ASSERT(node != NULL);
	return node->next;
}

struct lwc_linkedlist_node* lwc_linkedlist_get_prev(const struct lwc_linkedlist_node* node) {
	LWC_DEBUG_ASSERT(node != NULL);
	return node->prev;
}

size_t lwc_linkedlist_get_count(const struct lwc_linkedlist* self) {
	return self->count;
}

bool lwc_linkedlist_is_empty(const struct lwc_linkedlist* self) {
	return self->count == 0;
}

void lwc_linkedlist_get_iter(const struct lwc_linkedlist* self, struct lwc_linkedlist_iter* iter) {
	iter->next = self->head;
}

struct lwc_linkedlist_node* lwc_linkedlist_iter_next(struct lwc_linkedlist_iter* iter) {
	struct lwc_linkedlist_node* node = iter->next;

	if(node != NULL)
		iter->next = node->next;

	return node;
}
