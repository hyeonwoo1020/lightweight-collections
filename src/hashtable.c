#include "lwc/hashtable.h"

bool lwc_hashtable_init(struct lwc_hashtable* self, struct lwc_hashtable_node** buckets, size_t bucket_count) {
	if(buckets == NULL)
		return false;

	if(bucket_count == 0)
		return false;

	self->buckets = buckets;
	self->bucket_count = bucket_count;
	lwc_hashtable_clear(self);
	return true;
}

void lwc_hashtable_clear(struct lwc_hashtable* self) {
	size_t i;

	for(i = 0; i < self->bucket_count; i++) {
		self->buckets[i] = NULL;
	}

	self->count = 0;
}

bool lwc_hashtable_insert(struct lwc_hashtable* self, size_t index, struct lwc_hashtable_node* node) {
	struct lwc_hashtable_node** head;

	if(index >= self->bucket_count)
		return false;

	head = &self->buckets[index];
	node->next = *head;
	node->prev_next = head;
	if(node->next != NULL)
		node->next->prev_next = &node->next;

	*head = node;
	self->count++;
	return true;
}

void lwc_hashtable_remove(struct lwc_hashtable* self, struct lwc_hashtable_node* node) {
	*node->prev_next = node->next;
	if(node->next != NULL)
		node->next->prev_next = node->prev_next;

	node->next = NULL;
	node->prev_next = NULL;
	self->count--;
}

size_t lwc_hashtable_get_count(const struct lwc_hashtable* self) {
	return self->count;
}

bool lwc_hashtable_is_empty(const struct lwc_hashtable* self) {
	return self->count == 0;
}

void lwc_hashtable_get_iter(const struct lwc_hashtable* self, struct lwc_hashtable_iter* iter) {
	iter->table = self;
	iter->next_bucket = 0;
	iter->next = NULL;
}

struct lwc_hashtable_node* lwc_hashtable_iter_next(struct lwc_hashtable_iter* iter) {
	struct lwc_hashtable_node* node = iter->next;

	while(node == NULL && iter->next_bucket < iter->table->bucket_count) {
		node = iter->table->buckets[iter->next_bucket];
		iter->next_bucket++;
	}

	if(node != NULL)
		iter->next = node->next;

	return node;
}
