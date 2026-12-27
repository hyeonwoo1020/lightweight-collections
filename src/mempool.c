#include "lwc/mempool.h"

#include <stdint.h>
#include <string.h>

bool lwc_mempool_init(struct lwc_mempool* self, void* buf, size_t block_size, size_t capacity) {
	unsigned char* bytes = buf;
	size_t i;

	if(buf == NULL || block_size < sizeof(void*) || capacity == 0 || capacity > SIZE_MAX / block_size)
		return false;

	/* Start full and return blocks in reverse order so allocation starts at buf. */
	self->head = NULL;
	for(i = capacity; i > 0; i--) {
		lwc_mempool_free(self, bytes + (i - 1) * block_size);
	}

	return true;
}

void* lwc_mempool_alloc(struct lwc_mempool* self) {
	void* block = self->head;

	if(block == NULL)
		return NULL;

	memcpy(&self->head, block, sizeof(self->head));
	return block;
}

void lwc_mempool_free(struct lwc_mempool* self, void* block) {
	if(block == NULL)
		return;

	/* A block may start at an unaligned address. */
	memcpy(block, &self->head, sizeof(self->head));
	self->head = block;
}

bool lwc_mempool_is_full(const struct lwc_mempool* self) {
	return self->head == NULL;
}
