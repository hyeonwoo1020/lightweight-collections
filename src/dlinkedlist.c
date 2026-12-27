#include "lwc/dlinkedlist.h"

void lwc_dlinkedlist_init(struct lwc_dlinkedlist* self) {
	self->head = NULL;
	self->tail = NULL;
	self->count = 0;
}

void lwc_dlinkedlist_clear(struct lwc_dlinkedlist* self) {
	lwc_dlinkedlist_init(self);
}

void lwc_dlinkedlist_add_last(struct lwc_dlinkedlist* self, struct lwc_dlinkedlist_node* node) {
	node->prev = self->tail;
	node->next = NULL;

	if(self->tail != NULL) {
		self->tail->next = node;
	} else {
		self->head = node;
	}

	self->tail = node;
	self->count++;
}

void lwc_dlinkedlist_add_first(struct lwc_dlinkedlist* self, struct lwc_dlinkedlist_node* node) {
	node->prev = NULL;
	node->next = self->head;

	if(self->head != NULL) {
		self->head->prev = node;
	} else {
		self->tail = node;
	}

	self->head = node;
	self->count++;
}

void lwc_dlinkedlist_insert_before(struct lwc_dlinkedlist* self,
		struct lwc_dlinkedlist_node* position, struct lwc_dlinkedlist_node* node) {
	node->prev = position->prev;
	node->next = position;

	if(position->prev != NULL) {
		position->prev->next = node;
	} else {
		self->head = node;
	}

	position->prev = node;
	self->count++;
}

void lwc_dlinkedlist_insert_after(struct lwc_dlinkedlist* self,
		struct lwc_dlinkedlist_node* position, struct lwc_dlinkedlist_node* node) {
	node->prev = position;
	node->next = position->next;

	if(position->next != NULL) {
		position->next->prev = node;
	} else {
		self->tail = node;
	}

	position->next = node;
	self->count++;
}

void lwc_dlinkedlist_remove(struct lwc_dlinkedlist* self, struct lwc_dlinkedlist_node* node) {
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

struct lwc_dlinkedlist_node* lwc_dlinkedlist_remove_first(struct lwc_dlinkedlist* self) {
	struct lwc_dlinkedlist_node* node = self->head;

	if(node != NULL)
		lwc_dlinkedlist_remove(self, node);

	return node;
}

struct lwc_dlinkedlist_node* lwc_dlinkedlist_remove_last(struct lwc_dlinkedlist* self) {
	struct lwc_dlinkedlist_node* node = self->tail;

	if(node != NULL)
		lwc_dlinkedlist_remove(self, node);

	return node;
}

struct lwc_dlinkedlist_node* lwc_dlinkedlist_get_first(const struct lwc_dlinkedlist* self) {
	return self->head;
}

struct lwc_dlinkedlist_node* lwc_dlinkedlist_get_last(const struct lwc_dlinkedlist* self) {
	return self->tail;
}

struct lwc_dlinkedlist_node* lwc_dlinkedlist_get_next(const struct lwc_dlinkedlist_node* node) {
	return node->next;
}

struct lwc_dlinkedlist_node* lwc_dlinkedlist_get_prev(const struct lwc_dlinkedlist_node* node) {
	return node->prev;
}

size_t lwc_dlinkedlist_get_count(const struct lwc_dlinkedlist* self) {
	return self->count;
}

bool lwc_dlinkedlist_is_empty(const struct lwc_dlinkedlist* self) {
	return self->count == 0;
}

void lwc_dlinkedlist_get_iter(const struct lwc_dlinkedlist* self, struct lwc_dlinkedlist_iter* iter) {
	iter->next = self->head;
}

struct lwc_dlinkedlist_node* lwc_dlinkedlist_iter_next(struct lwc_dlinkedlist_iter* iter) {
	struct lwc_dlinkedlist_node* node = iter->next;

	if(node != NULL)
		iter->next = node->next;

	return node;
}
