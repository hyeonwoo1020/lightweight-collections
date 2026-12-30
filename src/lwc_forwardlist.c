#include "lwc/forwardlist.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_forwardlist)

void lwc_forwardlist_init(struct lwc_forwardlist* self) {
	self->head = NULL;
	self->tail = NULL;
	self->count = 0;
}

void lwc_forwardlist_clear(struct lwc_forwardlist* self) {
	lwc_forwardlist_init(self);
}

void lwc_forwardlist_add_first(struct lwc_forwardlist* self, struct lwc_forwardlist_node* node) {
	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!lwc_forwardlist_contains_node(self, node));

	node->next = self->head;
	if(self->head == NULL)
		self->tail = node;

	self->head = node;
	self->count++;
}

void lwc_forwardlist_add_last(struct lwc_forwardlist* self, struct lwc_forwardlist_node* node) {
	if(self->tail == NULL) {
		lwc_forwardlist_add_first(self, node);
	} else {
		lwc_forwardlist_insert_after(self, self->tail, node);
	}
}

void lwc_forwardlist_insert_after(struct lwc_forwardlist* self,
		struct lwc_forwardlist_node* position, struct lwc_forwardlist_node* node) {
	LWC_DEBUG_ASSERT(lwc_forwardlist_contains_node(self, position));
	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!lwc_forwardlist_contains_node(self, node));

	node->next = position->next;
	position->next = node;
	if(position == self->tail)
		self->tail = node;

	self->count++;
}

struct lwc_forwardlist_node* lwc_forwardlist_remove_first(struct lwc_forwardlist* self) {
	struct lwc_forwardlist_node* node = self->head;

	if(node == NULL)
		return NULL;

	self->head = node->next;
	if(self->head == NULL)
		self->tail = NULL;

	node->next = NULL;
	self->count--;
	return node;
}

struct lwc_forwardlist_node* lwc_forwardlist_remove_after(struct lwc_forwardlist* self, struct lwc_forwardlist_node* position) {
	struct lwc_forwardlist_node* node;

	LWC_DEBUG_ASSERT(lwc_forwardlist_contains_node(self, position));

	node = position->next;
	if(node == NULL)
		return NULL;

	position->next = node->next;
	if(node == self->tail)
		self->tail = position;

	node->next = NULL;
	self->count--;
	return node;
}

void lwc_forwardlist_remove(struct lwc_forwardlist* self, struct lwc_forwardlist_node* node) {
	struct lwc_forwardlist_node* prev;

	LWC_DEBUG_ASSERT(node != NULL);

	if(self->head == node) {
		lwc_forwardlist_remove_first(self);
		return;
	}

	for(prev = self->head; prev != NULL; prev = prev->next) {
		if(prev->next == node) {
			lwc_forwardlist_remove_after(self, prev);
			return;
		}
	}
}

struct lwc_forwardlist_node* lwc_forwardlist_get_first(const struct lwc_forwardlist* self) {
	return self->head;
}

struct lwc_forwardlist_node* lwc_forwardlist_get_last(const struct lwc_forwardlist* self) {
	return self->tail;
}

struct lwc_forwardlist_node* lwc_forwardlist_get_next(const struct lwc_forwardlist_node* node) {
	LWC_DEBUG_ASSERT(node != NULL);
	return node->next;
}

size_t lwc_forwardlist_get_count(const struct lwc_forwardlist* self) {
	return self->count;
}

bool lwc_forwardlist_is_empty(const struct lwc_forwardlist* self) {
	return self->count == 0;
}

void lwc_forwardlist_get_iter(const struct lwc_forwardlist* self, struct lwc_forwardlist_iter* iter) {
	iter->next = self->head;
}

struct lwc_forwardlist_node* lwc_forwardlist_iter_next(struct lwc_forwardlist_iter* iter) {
	struct lwc_forwardlist_node* node = iter->next;

	if(node != NULL)
		iter->next = node->next;

	return node;
}
