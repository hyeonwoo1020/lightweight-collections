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
#define LWC_MEMPOOL_TMPL_INITIALIZER {}
#else
#define LWC_MEMPOOL_TMPL_INITIALIZER { 0 }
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
