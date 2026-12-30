# String interning

[All collections](../../README.md#collections) · [Allocator configuration](../allocator.md) · [`strintern.h`](../../include/lwc/strintern.h) · [한국어](../ko/collections/strintern.md)

Build with `-DLWC_ENABLE_ALLOCATOR=ON`, include [`<lwc/strintern.h>`](../../include/lwc/strintern.h) and link `lwc::lwc`. Each `struct lwc_strintern` stores one immutable copy of each distinct C string. Two callers can compare live pointers from the same table for equality.

In the [shared topic example](../../examples/basic/src/strintern.c), a writer and a reader each call `lwc_strintern_acquire` with `"temperature"`. They get the same pointer and each holds one reference. Releasing the writer's reference leaves the reader's string valid. Releasing the reader's reference frees the copy.

- **Initialization** — Call `lwc_strintern_init(&table, buckets, bucket_count)` with a caller-owned array of `struct lwc_avltree`. Initialization allocates no memory and returns `false` for a `NULL` array or zero buckets. Keep the array dedicated to the table at a stable address while in use. `LWC_STRINTERN_INITIALIZER` only zero-initializes the table.
- **Lookup** — The table selects a bucket using `hash % bucket_count` with the 32-bit djb2 hash. Its AVL tree visits O(log M) nodes for M distinct strings in that bucket. Each key stores the byte length in its upper 32 bits and the hash in its lower 32 bits. Length ordering applies within each bucket. When both fields match, the table compares the bytes to distinguish colliding strings.
- **Sharing** — `lwc_strintern_acquire` acquires one reference per successful call. It accepts empty strings and distinguishes case. A `NULL` input, a length above `UINT32_MAX` bytes before the terminator, allocation failure or overflow returns `NULL` without changing the table. `lwc_strintern_get_count` counts distinct strings.
- **Lifetime** — For each successful `lwc_strintern_acquire` call, pass the returned pointer to `lwc_strintern_release` once on the same table. This takes O(1) time while other references remain. The last release uses the stored hash to remove the entry from its bucket in O(log M) time. `lwc_strintern_clear` visits all buckets, invalidates all references and keeps the bucket array for reuse.
