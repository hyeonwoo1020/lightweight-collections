#include "lwc/stack.h"

bool lwc_stack_init(struct lwc_stack* self, void** items, size_t capacity) {
	if(items == NULL)
		return false;

	if(capacity == 0)
		return false;

	self->items = items;
	self->capacity = capacity;
	self->count = 0;
	return true;
}

void lwc_stack_clear(struct lwc_stack* self) {
	self->count = 0;
}

bool lwc_stack_push(struct lwc_stack* self, void* item) {
	if(item == NULL)
		return false;

	if(self->count == self->capacity)
		return false;

	self->items[self->count] = item;
	self->count++;
	return true;
}

void* lwc_stack_pop(struct lwc_stack* self) {
	void* item;

	if(self->count == 0)
		return NULL;

	self->count--;
	item = self->items[self->count];
	self->items[self->count] = NULL;
	return item;
}

void* lwc_stack_get_top(const struct lwc_stack* self) {
	return self->count == 0 ? NULL : self->items[self->count - 1];
}

size_t lwc_stack_get_capacity(const struct lwc_stack* self) {
	return self->capacity;
}

size_t lwc_stack_get_count(const struct lwc_stack* self) {
	return self->count;
}

bool lwc_stack_is_empty(const struct lwc_stack* self) {
	return self->count == 0;
}

bool lwc_stack_is_full(const struct lwc_stack* self) {
	return self->count == self->capacity;
}

void lwc_stack_get_iter(const struct lwc_stack* self, struct lwc_stack_iter* iter) {
	iter->self = self;
	iter->next = self->count;
}

void* lwc_stack_iter_next(struct lwc_stack_iter* iter) {
	if(iter->next == 0)
		return NULL;

	return iter->self->items[--iter->next];
}
