#include "lwc/deque.h"

#include "../include/lwc/internal/circular.h"

bool lwc_deque_init(struct lwc_deque* self, void** items, size_t capacity) {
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

void lwc_deque_clear(struct lwc_deque* self) {
	self->count = 0;
	self->head = 0;
}

bool lwc_deque_push_first(struct lwc_deque* self, void* item) {
	if(item == NULL)
		return false;

	if(self->count == self->capacity)
		return false;

	self->head = lwc_circular_prev(self->head, self->capacity);
	self->items[self->head] = item;
	self->count++;
	return true;
}

bool lwc_deque_push_last(struct lwc_deque* self, void* item) {
	if(item == NULL)
		return false;

	if(self->count == self->capacity)
		return false;

	self->items[lwc_circular_slot(self->head, self->capacity, self->count)] = item;
	self->count++;
	return true;
}

void* lwc_deque_pop_first(struct lwc_deque* self) {
	void* item;

	if(self->count == 0)
		return NULL;

	item = self->items[self->head];
	self->items[self->head] = NULL;
	self->head = lwc_circular_slot(self->head, self->capacity, 1);
	self->count--;
	return item;
}

void* lwc_deque_pop_last(struct lwc_deque* self) {
	size_t slot;
	void* item;

	if(self->count == 0)
		return NULL;

	self->count--;
	slot = lwc_circular_slot(self->head, self->capacity, self->count);
	item = self->items[slot];
	self->items[slot] = NULL;
	return item;
}

void* lwc_deque_get_first(const struct lwc_deque* self) {
	return self->count == 0 ? NULL : self->items[self->head];
}

void* lwc_deque_get_last(const struct lwc_deque* self) {
	if(self->count == 0)
		return NULL;

	return self->items[lwc_circular_slot(self->head, self->capacity, self->count - 1)];
}

void* lwc_deque_get_at(const struct lwc_deque* self, size_t index) {
	if(index >= self->count)
		return NULL;

	return self->items[lwc_circular_slot(self->head, self->capacity, index)];
}

size_t lwc_deque_get_capacity(const struct lwc_deque* self) {
	return self->capacity;
}

size_t lwc_deque_get_count(const struct lwc_deque* self) {
	return self->count;
}

bool lwc_deque_is_empty(const struct lwc_deque* self) {
	return self->count == 0;
}

bool lwc_deque_is_full(const struct lwc_deque* self) {
	return self->count == self->capacity;
}

void lwc_deque_get_iter(const struct lwc_deque* self, struct lwc_deque_iter* iter) {
	iter->self = self;
	iter->next = 0;
}

void* lwc_deque_iter_next(struct lwc_deque_iter* iter) {
	const struct lwc_deque* self = iter->self;

	if(iter->next == self->count)
		return NULL;

	return self->items[lwc_circular_slot(self->head, self->capacity, iter->next++)];
}
