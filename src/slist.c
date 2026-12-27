#include "lwc/slist.h"

void lwc_slist_init(struct lwc_slist* self) {
	self->head = NULL;
	self->tail = NULL;
	self->count = 0;
}

void lwc_slist_clear(struct lwc_slist* self) {
	lwc_slist_init(self);
}

void lwc_slist_add_first(struct lwc_slist* self, struct lwc_slist_node* node) {
	node->next = self->head;
	if(self->head == NULL)
		self->tail = node;

	self->head = node;
	self->count++;
}

void lwc_slist_add_last(struct lwc_slist* self, struct lwc_slist_node* node) {
	if(self->tail == NULL) {
		lwc_slist_add_first(self, node);
	} else {
		lwc_slist_insert_after(self, self->tail, node);
	}
}

void lwc_slist_insert_after(struct lwc_slist* self,
		struct lwc_slist_node* position, struct lwc_slist_node* node) {
	node->next = position->next;
	position->next = node;
	if(position == self->tail)
		self->tail = node;

	self->count++;
}

struct lwc_slist_node* lwc_slist_remove_first(struct lwc_slist* self) {
	struct lwc_slist_node* node = self->head;

	if(node == NULL)
		return NULL;

	self->head = node->next;
	if(self->head == NULL)
		self->tail = NULL;

	node->next = NULL;
	self->count--;
	return node;
}

struct lwc_slist_node* lwc_slist_remove_after(struct lwc_slist* self, struct lwc_slist_node* position) {
	struct lwc_slist_node* node = position->next;

	if(node == NULL)
		return NULL;

	position->next = node->next;
	if(node == self->tail)
		self->tail = position;

	node->next = NULL;
	self->count--;
	return node;
}

void lwc_slist_remove(struct lwc_slist* self, struct lwc_slist_node* node) {
	struct lwc_slist_node* prev;

	if(self->head == node) {
		lwc_slist_remove_first(self);
		return;
	}

	for(prev = self->head; prev != NULL; prev = prev->next) {
		if(prev->next == node) {
			lwc_slist_remove_after(self, prev);
			return;
		}
	}
}

struct lwc_slist_node* lwc_slist_get_first(const struct lwc_slist* self) {
	return self->head;
}

struct lwc_slist_node* lwc_slist_get_last(const struct lwc_slist* self) {
	return self->tail;
}

struct lwc_slist_node* lwc_slist_get_next(const struct lwc_slist_node* node) {
	return node->next;
}

size_t lwc_slist_get_count(const struct lwc_slist* self) {
	return self->count;
}

bool lwc_slist_is_empty(const struct lwc_slist* self) {
	return self->count == 0;
}

void lwc_slist_get_iter(const struct lwc_slist* self, struct lwc_slist_iter* iter) {
	iter->next = self->head;
}

struct lwc_slist_node* lwc_slist_iter_next(struct lwc_slist_iter* iter) {
	struct lwc_slist_node* node = iter->next;

	if(node != NULL)
		iter->next = node->next;

	return node;
}
