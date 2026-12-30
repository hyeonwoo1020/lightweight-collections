#include "lwc/mempool.h"

#include "lwc_debug.h"

#include <stdint.h>
#include <string.h>

#ifdef LWC_ENABLE_DEBUG_CHECKS
static bool is_free_block(const struct lwc_mempool* self, const void* block) {
	void* current = self->head;

	while(current != NULL) {
		if(current == block)
			return true;

		memcpy(&current, current, sizeof(current));
	}

	return false;
}
#endif

/* A block may start at an unaligned address. */
static void push_block(struct lwc_mempool* self, void* block) {
	memcpy(block, &self->head, sizeof(self->head));
	self->head = block;
}

bool lwc_mempool_init(struct lwc_mempool* self, void* buf, size_t block_size, size_t capacity) {
	unsigned char* bytes = buf;
	size_t i;

	if(buf == NULL)
		return false;

	if(block_size < sizeof(void*))
		return false;

	if(capacity == 0)
		return false;

	if(capacity > SIZE_MAX / block_size)
		return false;

	/* Link blocks in reverse order so allocation starts at buf. */
	self->head = NULL;
	for(i = capacity; i > 0; i--) {
		push_block(self, bytes + (i - 1) * block_size);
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

	LWC_DEBUG_ASSERT(!is_free_block(self, block));
	push_block(self, block);
}

bool lwc_mempool_is_empty(const struct lwc_mempool* self) {
	return self->head == NULL;
}
