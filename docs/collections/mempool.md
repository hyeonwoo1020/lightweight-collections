# Memory pool

[All collections](../../README.md#collections) · [`mempool.h`](../../include/lwc/mempool.h) · [한국어](../ko/collections/mempool.md)

A fixed pool hands out equal-sized blocks from a caller-owned buffer. The pool stores just one pointer to the first free block. For n blocks, `init` takes O(n) time. `alloc`, `free` and `is_empty` each take O(1) time.

```c
#include <lwc/mempool.h>

struct job {
    int id;
};

#define LWC_TEMPLATE LWC_MEMPOOL(job_pool, struct job)
#include <lwc/template.h>

int main(void) {
    job_pool pool;
    job_pool_block blocks[2];
    struct job* job;

    if(!job_pool_init(&pool, blocks, 2))
        return 1;

    job = job_pool_alloc(&pool);
    if(job == NULL)
        return 1;

    job->id = 7;
    job_pool_free(&pool, job);
    return 0;
}
```

- **Typed storage** — The generated `job_pool_block` union provides space and alignment for both a job and a free link, even for items smaller than a pointer. `job_pool` embeds a `struct lwc_mempool` and uses `sizeof(job_pool_block)` as the block size.
- **Byte buffers** — Call `lwc_mempool_init(&pool, buf, block_size, capacity)` with a `struct lwc_mempool` and at least `block_size * capacity` writable bytes. The block size must be at least `sizeof(void*)`. The buffer needs no pointer alignment.
- **Linking** — Both APIs use the same implementation. Link against `lwc` or compile [`src/lwc_mempool.c`](../../src/lwc_mempool.c) with your program.
- **Initialization** — `init` links the blocks in array order, overwriting the first `sizeof(void*)` bytes of each block. Both APIs reject a `NULL` buffer, zero capacity and total sizes exceeding `SIZE_MAX` without changing the pool or buffer.
- **Allocation** — `alloc` returns uninitialized blocks in array order or `NULL` when the pool is empty. It reuses the most recently returned block first.
- **Lifetime** — Keep the buffer at a stable address. Unlink an item from every collection before returning it to its original pool with `free`. Returning a block overwrites its first bytes. Passing `NULL` has no effect.
- **Reset** — Unlink all items and call `init` again with the same arguments. This invalidates all previous allocations and restarts allocation at the first block. Never pass an invalidated pointer to `free`.
- **Status** — `is_empty` returns true when no free blocks remain. Keep any allocation counts you need in the caller.

**[Block reuse example](../../examples/src/mempool.c)** — Allocate both blocks for `sample` and `log`. A third allocation returns `NULL`. Return the `sample` block and check that `send` gets the same address. Returning `log` and `send` makes both blocks available again.

## Dynamic memory pool

[`LWC_MEMPOOL_DYNAMIC`](../templates.md#dynamic-storage) owns its storage. `init(self, blocks_per_chunk)` allocates the first chunk and sets the number of blocks in each subsequent chunk. `get_capacity` returns the total number of blocks across all chunks.

- **Allocation** — `alloc` reuses returned blocks across all chunks, most recent first. When `is_empty` is true, the next `alloc` adds a chunk without moving live items. If growth fails, `alloc` returns `NULL` and keeps the pool unchanged.
- **Lifetime** — `free` retains all chunks. Unlink live items from other collections before calling `fini`. This releases every chunk and invalidates all item pointers. Call `fini` before reinitializing the pool.
- **Cost** — Initializing a chunk of n blocks takes O(n) time. Allocation takes O(1) amortized time, `free` takes O(1) time and `fini` visits each chunk once.
