#include "lwc/arraylist.h"

#include <string.h>

bool lwc_arraylist_init(struct lwc_arraylist* self, void** items, size_t capacity) {
	if(items == NULL)
		return false;

	if(capacity == 0)
		return false;

	self->items = items;
	self->capacity = capacity;
	self->count = 0;
	return true;
}

void lwc_arraylist_clear(struct lwc_arraylist* self) {
	self->count = 0;
}

bool lwc_arraylist_insert_at(struct lwc_arraylist* self, size_t index, void* item) {
	if(item == NULL)
		return false;

	if(index > self->count)
		return false;

	if(self->count == self->capacity)
		return false;

	if(index < self->count) {
		memmove(&self->items[index + 1], &self->items[index],
				(self->count - index) * sizeof(*self->items));
	}

	self->items[index] = item;
	self->count++;
	return true;
}

bool lwc_arraylist_add_first(struct lwc_arraylist* self, void* item) {
	return lwc_arraylist_insert_at(self, 0, item);
}

bool lwc_arraylist_add_last(struct lwc_arraylist* self, void* item) {
	return lwc_arraylist_insert_at(self, self->count, item);
}

void* lwc_arraylist_remove_at(struct lwc_arraylist* self, size_t index) {
	void* item;

	if(index >= self->count)
		return NULL;

	item = self->items[index];
	self->count--;
	if(index < self->count) {
		memmove(&self->items[index], &self->items[index + 1],
				(self->count - index) * sizeof(*self->items));
	}

	self->items[self->count] = NULL;
	return item;
}

void* lwc_arraylist_remove_first(struct lwc_arraylist* self) {
	return lwc_arraylist_remove_at(self, 0);
}

void* lwc_arraylist_remove_last(struct lwc_arraylist* self) {
	if(self->count == 0)
		return NULL;

	return lwc_arraylist_remove_at(self, self->count - 1);
}

void* lwc_arraylist_swap_remove_at(struct lwc_arraylist* self, size_t index) {
	void* item;

	if(index >= self->count)
		return NULL;

	item = self->items[index];
	self->count--;
	self->items[index] = self->items[self->count];
	self->items[self->count] = NULL;
	return item;
}

void* lwc_arraylist_get_first(const struct lwc_arraylist* self) {
	return self->count == 0 ? NULL : self->items[0];
}

void* lwc_arraylist_get_last(const struct lwc_arraylist* self) {
	return self->count == 0 ? NULL : self->items[self->count - 1];
}

void* lwc_arraylist_get_at(const struct lwc_arraylist* self, size_t index) {
	return index >= self->count ? NULL : self->items[index];
}

bool lwc_arraylist_set_at(struct lwc_arraylist* self, size_t index, void* item) {
	if(item == NULL)
		return false;

	if(index >= self->count)
		return false;

	self->items[index] = item;
	return true;
}

size_t lwc_arraylist_get_capacity(const struct lwc_arraylist* self) {
	return self->capacity;
}

size_t lwc_arraylist_get_count(const struct lwc_arraylist* self) {
	return self->count;
}

bool lwc_arraylist_is_empty(const struct lwc_arraylist* self) {
	return self->count == 0;
}

bool lwc_arraylist_is_full(const struct lwc_arraylist* self) {
	return self->count == self->capacity;
}

void lwc_arraylist_get_iter(const struct lwc_arraylist* self, struct lwc_arraylist_iter* iter) {
	iter->self = self;
	iter->next = 0;
}

void* lwc_arraylist_iter_next(struct lwc_arraylist_iter* iter) {
	const struct lwc_arraylist* self = iter->self;

	if(iter->next == self->count)
		return NULL;

	return self->items[iter->next++];
}
