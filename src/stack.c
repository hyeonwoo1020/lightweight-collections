#include "lwc/stack.h"

/* Convert a logical offset to an array index without overflowing head + offset. */
static size_t stack_slot(const struct lwc_stack* self, size_t offset) {
	size_t remaining = self->capacity - self->head;

	if(offset >= remaining)
		return offset - remaining;

	return self->head + offset;
}

bool lwc_stack_init(struct lwc_stack* self, void** items, size_t capacity) {
	if(items == NULL || capacity == 0)
		return false;

	self->items = items;
	self->capacity = capacity;
	self->count = 0;
	self->head = 0;
	return true;
}

void lwc_stack_clear(struct lwc_stack* self) {
	self->count = 0;
	self->head = 0;
}

bool lwc_stack_push(struct lwc_stack* self, void* item) {
	if(item == NULL || self->count == self->capacity)
		return false;

	/* A new top precedes the current one, wrapping from the first slot to the last. */
	if(self->count > 0)
		self->head = self->head == 0 ? self->capacity - 1 : self->head - 1;

	self->items[self->head] = item;
	self->count++;
	return true;
}

void* lwc_stack_pop(struct lwc_stack* self) {
	void* item;

	if(self->count == 0)
		return NULL;

	item = self->items[self->head];
	self->items[self->head] = NULL;
	self->head++;
	if(self->head == self->capacity)
		self->head = 0;

	self->count--;
	return item;
}

void* lwc_stack_get_top(const struct lwc_stack* self) {
	return self->count == 0 ? NULL : self->items[self->head];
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
	iter->next = 0;
}

void* lwc_stack_iter_next(struct lwc_stack_iter* iter) {
	const struct lwc_stack* self = iter->self;

	if(iter->next == self->count)
		return NULL;

	return self->items[stack_slot(self, iter->next++)];
}
