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

/** @brief A pool of equal-sized blocks. */
struct lwc_mempool {
	void* head; /**< First free block or NULL when all blocks are in use. */
};

/**
 * @brief Zero-initializes a struct lwc_mempool.
 * @note Call lwc_mempool_init() to link the blocks before use.
 */
#define LWC_MEMPOOL_INITIALIZER { NULL }

/**
 * @brief Zero-initializes a typed memory pool.
 * @note Call the generated init function to link the blocks before use.
 */
#ifdef __cplusplus
#define LWC_MEMPOOL_TMPL_INITIALIZER {}
#else
#define LWC_MEMPOOL_TMPL_INITIALIZER { 0 }
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes a pool with all blocks available.
 * @param[out] self Pool to initialize.
 * @param[out] buf Writable buffer for capacity consecutive blocks.
 * @param[in] block_size Exact size of each block in bytes, including any padding.
 * @param[in] capacity Number of blocks in the buffer.
 * @return true on success, false for a NULL buffer, a block smaller than
 *         sizeof(void*), zero capacity or a total size that exceeds SIZE_MAX.
 * @pre For valid sizes, a non-NULL buffer must provide at least
 *      block_size * capacity bytes separate from the pool itself.
 * @note Byte buffers require no pointer alignment. For typed objects, use
 *       LWC_MEMPOOL to provide suitable block size and alignment.
 * @note Success writes a link into the first sizeof(void*) bytes of each
 *       block and invalidates previous allocations. Unlink all items before
 *       reinitializing the pool. Failure preserves the pool and buffer.
 */
bool lwc_mempool_init(struct lwc_mempool* self, void* buf, size_t block_size, size_t capacity);

/**
 * @brief Allocates one block from the pool.
 * @param[in,out] self Pool to allocate from.
 * @return An uninitialized block or NULL if all blocks are in use.
 * @note Blocks are initially allocated in array order. Returned blocks are
 *       reused first, starting with the most recently returned block.
 */
void* lwc_mempool_alloc(struct lwc_mempool* self);

/**
 * @brief Returns a block to the pool.
 * @param[in,out] self Pool to update.
 * @param[in,out] block Block to return or NULL to do nothing.
 * @pre A non-NULL block must be a live allocation from this pool. Remove
 *      all references from other collections before returning it.
 * @note This overwrites the start of the block. Do not access the block
 *       again until it is allocated anew.
 */
void lwc_mempool_free(struct lwc_mempool* self, void* block);

/**
 * @brief Checks whether the pool has run out of free blocks.
 * @param[in] self Pool to inspect.
 * @return true if no free blocks remain, false otherwise.
 */
bool lwc_mempool_is_empty(const struct lwc_mempool* self);

#ifdef __cplusplus
}
#endif

/**
 * @brief Configures a typed memory pool for lwc/template.h.
 * @param pool_type Name of the pool type and prefix for its functions.
 * @param item_type Complete, writable object type to allocate.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per pool type.
 * @code{.c}
 * #include <lwc/mempool.h>
 *
 * struct event { int id; };
 *
 * #define LWC_TEMPLATE LWC_MEMPOOL(event_pool, struct event)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of event_pool_block to event_pool_init. Each block
 *       is a union of the item and a free link. event_pool_alloc returns
 *       a struct event pointer for use with event_pool_free.
 * @note The generated type embeds a struct lwc_mempool. Its initializer
 *       passes sizeof(event_pool_block) to lwc_mempool_init().
 */
#define LWC_MEMPOOL(pool_type, item_type) \
	("lwc/tmpl/mempool.h", pool_type, item_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a typed memory pool that grows in equal-sized chunks.
 * @param pool_type Name of the pool type and prefix for its functions.
 * @param item_type Complete, writable object type to allocate.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per pool type.
 * @note init(self, blocks_per_chunk) allocates the first chunk. When is_empty
 *       is true, alloc adds another chunk without moving live items. Each
 *       chunk takes O(blocks_per_chunk) time to initialize. Allocation takes
 *       O(1) amortized time and returns NULL on overflow or allocation failure.
 * @note get_capacity counts all blocks across all chunks. free returns a
 *       block for reuse in O(1) time. Only fini releases chunks and invalidates
 *       all outstanding items. Unlink them from other collections first.
 */
#define LWC_MEMPOOL_DYNAMIC(pool_type, item_type) \
	("lwc/tmpl/mempool.h", pool_type, item_type, (), (), 1)
#endif

#endif /* LWC_MEMPOOL_H */
