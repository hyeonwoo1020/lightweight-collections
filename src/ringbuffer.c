#include "lwc/ringbuffer.h"

/* Convert a logical offset to an array index without overflowing head + offset. */
static size_t ringbuffer_slot(const struct lwc_ringbuffer* self, size_t offset) {
	size_t remaining = self->capacity - self->head;

	if(offset >= remaining)
		return offset - remaining;

	return self->head + offset;
}

bool lwc_ringbuffer_init(struct lwc_ringbuffer* self, void** items, size_t capacity) {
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

void lwc_ringbuffer_clear(struct lwc_ringbuffer* self) {
	self->count = 0;
	self->head = 0;
}

void* lwc_ringbuffer_push(struct lwc_ringbuffer* self, void* item) {
	void* evicted;

	if(item == NULL)
		return NULL;

	if(self->count == self->capacity) {
		evicted = self->items[self->head];
		self->items[self->head] = item;
		self->head = ringbuffer_slot(self, 1);
		return evicted;
	}

	self->items[ringbuffer_slot(self, self->count)] = item;
	self->count++;
	return NULL;
}

void* lwc_ringbuffer_pop(struct lwc_ringbuffer* self) {
	void* item;

	if(self->count == 0)
		return NULL;

	item = self->items[self->head];
	self->items[self->head] = NULL;
	self->head = ringbuffer_slot(self, 1);
	self->count--;
	return item;
}

void* lwc_ringbuffer_get_first(const struct lwc_ringbuffer* self) {
	return self->count == 0 ? NULL : self->items[self->head];
}

void* lwc_ringbuffer_get_last(const struct lwc_ringbuffer* self) {
	if(self->count == 0)
		return NULL;

	return self->items[ringbuffer_slot(self, self->count - 1)];
}

void* lwc_ringbuffer_get_at(const struct lwc_ringbuffer* self, size_t index) {
	if(index >= self->count)
		return NULL;

	return self->items[ringbuffer_slot(self, index)];
}

size_t lwc_ringbuffer_get_capacity(const struct lwc_ringbuffer* self) {
	return self->capacity;
}

size_t lwc_ringbuffer_get_count(const struct lwc_ringbuffer* self) {
	return self->count;
}

bool lwc_ringbuffer_is_empty(const struct lwc_ringbuffer* self) {
	return self->count == 0;
}

bool lwc_ringbuffer_is_full(const struct lwc_ringbuffer* self) {
	return self->count == self->capacity;
}

void lwc_ringbuffer_get_iter(const struct lwc_ringbuffer* self, struct lwc_ringbuffer_iter* iter) {
	iter->self = self;
	iter->next = 0;
}

void* lwc_ringbuffer_iter_next(struct lwc_ringbuffer_iter* iter) {
	const struct lwc_ringbuffer* self = iter->self;

	if(iter->next == self->count)
		return NULL;

	return self->items[ringbuffer_slot(self, iter->next++)];
}
