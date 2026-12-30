#include "../include/lwc/internal/hashtable.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_hashtable, lwc_hashset_node)

bool lwc_hashtable_init(struct lwc_hashtable* self, struct lwc_hashset_node** buckets, size_t bucket_count) {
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

void lwc_hashtable_link(struct lwc_hashtable* self, size_t index, struct lwc_hashset_node* node) {
	struct lwc_hashset_node** head;

	LWC_DEBUG_ASSERT(index < self->bucket_count);
	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!lwc_hashtable_contains_node(self, node));

	head = &self->buckets[index];
	node->next = *head;
	node->prev_next = head;
	if(node->next != NULL)
		node->next->prev_next = &node->next;

	*head = node;
	self->count++;
}

void lwc_hashtable_unlink(struct lwc_hashtable* self, struct lwc_hashset_node* node) {
	LWC_DEBUG_ASSERT(lwc_hashtable_contains_node(self, node));

	*node->prev_next = node->next;
	if(node->next != NULL)
		node->next->prev_next = node->prev_next;

	node->next = NULL;
	node->prev_next = NULL;
	self->count--;
}

struct lwc_hashset_node* lwc_hashtable_iter_next(struct lwc_hashtable_iter* iter) {
	struct lwc_hashset_node* node = iter->next;

	while(node == NULL && iter->next_bucket < iter->table->bucket_count) {
		node = iter->table->buckets[iter->next_bucket];
		iter->next_bucket++;
	}

	if(node != NULL)
		iter->next = node->next;

	return node;
}
