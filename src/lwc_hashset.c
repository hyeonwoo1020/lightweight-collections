#include "lwc/hashset.h"

#include "lwc_debug.h"

LWC_DEFINE_DEBUG_CONTAINS(lwc_hashset)

bool lwc_hashset_init(struct lwc_hashset* self, struct lwc_hashset_node** buckets, size_t bucket_count) {
	if(buckets == NULL)
		return false;

	if(bucket_count == 0)
		return false;

	self->buckets = buckets;
	self->bucket_count = bucket_count;
	lwc_hashset_clear(self);
	return true;
}

void lwc_hashset_clear(struct lwc_hashset* self) {
	size_t i;

	for(i = 0; i < self->bucket_count; i++) {
		self->buckets[i] = NULL;
	}

	self->count = 0;
}

bool lwc_hashset_insert(struct lwc_hashset* self, size_t index, struct lwc_hashset_node* node) {
	struct lwc_hashset_node** head;

	if(index >= self->bucket_count)
		return false;

	LWC_DEBUG_ASSERT(node != NULL);
	LWC_DEBUG_ASSERT(!lwc_hashset_contains_node(self, node));

	head = &self->buckets[index];
	node->next = *head;
	node->prev_next = head;
	if(node->next != NULL)
		node->next->prev_next = &node->next;

	*head = node;
	self->count++;
	return true;
}

void lwc_hashset_remove(struct lwc_hashset* self, struct lwc_hashset_node* node) {
	LWC_DEBUG_ASSERT(lwc_hashset_contains_node(self, node));

	*node->prev_next = node->next;
	if(node->next != NULL)
		node->next->prev_next = node->prev_next;

	node->next = NULL;
	node->prev_next = NULL;
	self->count--;
}

size_t lwc_hashset_get_count(const struct lwc_hashset* self) {
	return self->count;
}

bool lwc_hashset_is_empty(const struct lwc_hashset* self) {
	return self->count == 0;
}

void lwc_hashset_get_iter(const struct lwc_hashset* self, struct lwc_hashset_iter* iter) {
	iter->set = self;
	iter->next_bucket = 0;
	iter->next = NULL;
}

struct lwc_hashset_node* lwc_hashset_iter_next(struct lwc_hashset_iter* iter) {
	struct lwc_hashset_node* node = iter->next;

	while(node == NULL && iter->next_bucket < iter->set->bucket_count) {
		node = iter->set->buckets[iter->next_bucket];
		iter->next_bucket++;
	}

	if(node != NULL)
		iter->next = node->next;

	return node;
}
