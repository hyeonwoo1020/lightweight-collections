/**
 * @file
 * @brief Fixed-size blocks in a caller-owned buffer or dynamically allocated chunks.
 *
 * @note Keep the buffer at a stable address for the lifetime of the pool.
 *       Each free block stores a link to the next free block. The caller
 *       can use the entire block while it is allocated.
 * @note A fixed pool uses O(1) extra space. Initialization takes O(capacity)
 *       time and all other operations take O(1) time.
 */
#ifndef LWC_MEMPOOL_H
#define LWC_MEMPOOL_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Zero-initializes a typed memory pool.
 * @note Call the generated init function to link the blocks before use.
 */
#ifdef __cplusplus
#define LWC_MEMPOOL_INITIALIZER {}
#else
#define LWC_MEMPOOL_INITIALIZER { 0 }
#endif

/**
 * @brief Configures a typed memory pool for lwc/template.h.
 * @param pool_type Name of the pool type and prefix for its functions.
 * @param item_type Complete, writable object type to allocate.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per pool type.
 * @code{.c}
 * #include <lwc/mempool.h>
 *
 * struct item { int value; };
 *
 * #define LWC_TEMPLATE LWC_MEMPOOL(item_pool, struct item)
 * #include <lwc/template.h>
 * @endcode
 *
 * @par Generated API
 * @code{.c}
 * bool item_pool_init(item_pool* self, item_pool_block* blocks, size_t capacity);
 *
 * struct item* item_pool_alloc(item_pool* self);
 * void item_pool_free(item_pool* self, struct item* item);
 * bool item_pool_is_empty(const item_pool* self);
 * @endcode
 *
 * @note Pass an array of item_pool_block to item_pool_init. Each block
 *       is a union of the item and a free link. item_pool_alloc returns
 *       a struct item pointer for use with item_pool_free.
 * @note init rejects a NULL array, zero capacity or size overflow without
 *       changing the pool. alloc returns NULL when all blocks are in use.
 *       Returned blocks are reused in reverse order of return.
 * @note Pass NULL or a live item from this pool to free. Unlink the item
 *       from all collections before freeing it or reinitializing the pool.
 */
#define LWC_MEMPOOL(pool_type, item_type) \
	("lwc/mempool.h", pool_type, item_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a typed memory pool that grows in equal-sized chunks.
 * @param pool_type Name of the pool type and prefix for its functions.
 * @param item_type Complete, writable object type to allocate.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per pool type.
 *
 * @par Dynamic variant
 * For the LWC_MEMPOOL example above, this variant replaces init and adds fini and get_capacity.
 * @code{.c}
 * bool item_pool_init(item_pool* self, size_t blocks_per_chunk);
 * void item_pool_fini(item_pool* self);
 * size_t item_pool_get_capacity(const item_pool* self);
 * @endcode
 *
 * @note init(self, blocks_per_chunk) allocates the first chunk. When is_empty
 *       is true, alloc adds another chunk without moving live items. Each
 *       chunk takes O(blocks_per_chunk) time to initialize. Allocation takes
 *       O(1) amortized time and returns NULL on overflow or allocation failure.
 * @note get_capacity counts all blocks across all chunks. free returns a
 *       block for reuse in O(1) time. Only fini releases chunks and invalidates
 *       all outstanding items. Unlink them from other collections first.
 */
#define LWC_MEMPOOL_DYNAMIC(pool_type, item_type) \
	("lwc/mempool.h", pool_type, item_type, (), (), 1)
#endif

#endif /* LWC_MEMPOOL_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#include "internal/debug.h"

#if LWC_DYNAMIC
#include "lwc/allocator.h"
#endif

#include <stdint.h>
#if LWC_DYNAMIC
#include <string.h>
#endif

typedef union LWC_NAME(_block) {
	LWC_ITEM_TYPE item;
	union LWC_NAME(_block)* next;
} LWC_NAME(_block);

typedef struct LWC_TYPE {
	LWC_NAME(_block)* head;
#if LWC_DYNAMIC
	unsigned char* chunks;
	size_t blocks_per_chunk;
	size_t capacity;
#endif
} LWC_TYPE;

/* Link in reverse so the first allocation returns the first array element. */
static inline void LWC_NAME(_link_blocks)(LWC_TYPE* lwc_self, LWC_NAME(_block)* lwc_blocks,
		size_t lwc_count) {
	size_t lwc_i;

	lwc_self->head = NULL;
	for(lwc_i = lwc_count; lwc_i > 0; lwc_i--) {
		lwc_blocks[lwc_i - 1].next = lwc_self->head;
		lwc_self->head = &lwc_blocks[lwc_i - 1];
	}
}

#if LWC_DYNAMIC
/* Grow only when the free list is empty. Each chunk starts with its aligned
 * blocks and ends with a pointer to the previous chunk. Use memcpy so the
 * trailing link needs no padding or alignment of its own. */
static inline bool LWC_NAME(_grow)(LWC_TYPE* lwc_self) {
	unsigned char* lwc_chunk;
	size_t lwc_count = lwc_self->blocks_per_chunk;
	size_t lwc_bytes;

	if(lwc_count == 0)
		return false;

	if(lwc_count > SIZE_MAX - lwc_self->capacity)
		return false;

	lwc_bytes = lwc_count * sizeof(LWC_NAME(_block));
	lwc_chunk = (unsigned char*)lwc_get_allocator().allocate(lwc_bytes + sizeof(lwc_chunk));
	if(lwc_chunk == NULL)
		return false;

	/* The size is already checked. Build a fresh free list for the new blocks. */
	LWC_NAME(_link_blocks)(lwc_self, (LWC_NAME(_block)*)(void*)lwc_chunk, lwc_count);
	memcpy(lwc_chunk + lwc_bytes, &lwc_self->chunks, sizeof(lwc_self->chunks));
	lwc_self->chunks = lwc_chunk;
	lwc_self->capacity += lwc_count;
	return true;
}

/**
 * @brief Allocates the first chunk of a dynamic pool.
 * @param[out] lwc_self Pool to initialize.
 * @param[in] lwc_blocks_per_chunk Number of blocks in each chunk.
 * @return true on success, false on zero size, overflow or allocation failure.
 * @pre Call fini before reinitializing a pool that owns storage.
 * @pre The allocator must provide storage aligned for the block type.
 * @note Failure leaves the pool unchanged. Keep the allocator unchanged
 *       until fini and do not make shallow copies of an owning pool.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, size_t lwc_blocks_per_chunk) {
	LWC_TYPE lwc_pool = LWC_MEMPOOL_INITIALIZER;

	if(lwc_blocks_per_chunk > (SIZE_MAX - sizeof(lwc_pool.chunks)) / sizeof(LWC_NAME(_block)))
		return false;

	lwc_pool.blocks_per_chunk = lwc_blocks_per_chunk;
	if(!LWC_NAME(_grow)(&lwc_pool))
		return false;

	*lwc_self = lwc_pool;
	return true;
}

/**
 * @brief Releases every chunk and resets the pool.
 * @param[in,out] lwc_self Pool to finalize.
 * @pre The pool is initialized, zero-initialized or already finalized.
 * @pre Unlink live items from all other collections before calling fini.
 * @note All item pointers become invalid, including those still in use.
 */
static inline void LWC_NAME(_fini)(LWC_TYPE* lwc_self) {
	struct lwc_allocator lwc_alloc = lwc_get_allocator();
	LWC_TYPE lwc_empty = LWC_MEMPOOL_INITIALIZER;
	unsigned char* lwc_chunk = lwc_self->chunks;
	unsigned char* lwc_next;
	size_t lwc_bytes = lwc_self->blocks_per_chunk * sizeof(LWC_NAME(_block));

	while(lwc_chunk != NULL) {
		memcpy(&lwc_next, lwc_chunk + lwc_bytes, sizeof(lwc_next));
		lwc_alloc.deallocate(lwc_chunk);
		lwc_chunk = lwc_next;
	}

	*lwc_self = lwc_empty;
}

/**
 * @brief Gets the current pool capacity.
 * @param[in] lwc_self Pool to inspect.
 * @return Total number of blocks across all chunks.
 */
static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}
#else
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_NAME(_block)* lwc_blocks, size_t lwc_capacity) {
	if(lwc_blocks == NULL)
		return false;

	if(lwc_capacity == 0)
		return false;

	if(lwc_capacity > SIZE_MAX / sizeof(*lwc_blocks))
		return false;

	LWC_NAME(_link_blocks)(lwc_self, lwc_blocks, lwc_capacity);
	return true;
}
#endif

static inline LWC_ITEM_TYPE* LWC_NAME(_alloc)(LWC_TYPE* lwc_self) {
	LWC_NAME(_block)* lwc_block;

#if LWC_DYNAMIC
	if(lwc_self->head == NULL && !LWC_NAME(_grow)(lwc_self))
		return NULL;
#else
	if(lwc_self->head == NULL)
		return NULL;
#endif

	lwc_block = lwc_self->head;
	lwc_self->head = lwc_block->next;
	return &lwc_block->item;
}

static inline void LWC_NAME(_free)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	LWC_NAME(_block)* lwc_block = (LWC_NAME(_block)*)(void*)lwc_item;
#ifdef LWC_ENABLE_DEBUG_CHECKS
	LWC_NAME(_block)* lwc_current;
#endif

	if(lwc_item == NULL)
		return;

#ifdef LWC_ENABLE_DEBUG_CHECKS
	for(lwc_current = lwc_self->head; lwc_current != NULL; lwc_current = lwc_current->next) {
		LWC_DEBUG_ASSERT(lwc_current != lwc_block);
	}

#endif
	lwc_block->next = lwc_self->head;
	lwc_self->head = lwc_block;
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->head == NULL;
}

#endif /* LWC_TMPL_GENERATE */
