#include "lwc/queue.h"

/* Convert a logical offset to an array index without overflowing head + offset. */
static size_t queue_slot(const struct lwc_queue* self, size_t offset) {
	size_t remaining = self->capacity - self->head;

	if(offset >= remaining)
		return offset - remaining;

	return self->head + offset;
}

bool lwc_queue_init(struct lwc_queue* self, void** items, size_t capacity) {
	if(items == NULL)
		return false;

	if(capacity == 0)
		return false;

	self->items = items;
	self->capacity = capacity;
	self->count = 0;
	self->head = 0;
	return true;
}

void lwc_queue_clear(struct lwc_queue* self) {
	self->count = 0;
	self->head = 0;
}

bool lwc_queue_push(struct lwc_queue* self, void* item) {
	if(item == NULL)
		return false;

	if(self->count == self->capacity)
		return false;

	self->items[queue_slot(self, self->count)] = item;
	self->count++;
	return true;
}

void* lwc_queue_pop(struct lwc_queue* self) {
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

void* lwc_queue_get_first(const struct lwc_queue* self) {
	return self->count == 0 ? NULL : self->items[self->head];
}

void* lwc_queue_get_last(const struct lwc_queue* self) {
	if(self->count == 0)
		return NULL;

	return self->items[queue_slot(self, self->count - 1)];
}

size_t lwc_queue_get_capacity(const struct lwc_queue* self) {
	return self->capacity;
}

size_t lwc_queue_get_count(const struct lwc_queue* self) {
	return self->count;
}

bool lwc_queue_is_empty(const struct lwc_queue* self) {
	return self->count == 0;
}

bool lwc_queue_is_full(const struct lwc_queue* self) {
	return self->count == self->capacity;
}

void lwc_queue_get_iter(const struct lwc_queue* self, struct lwc_queue_iter* iter) {
	iter->self = self;
	iter->next = 0;
}

void* lwc_queue_iter_next(struct lwc_queue_iter* iter) {
	const struct lwc_queue* self = iter->self;

	if(iter->next == self->count)
		return NULL;

	return self->items[queue_slot(self, iter->next++)];
}
