/**
 * @file
 * @brief Reference-counted string interning.
 * @note Available when LWC_ENABLE_ALLOCATOR is defined. Each pool owns
 *       one immutable copy of each distinct string. The caller supplies
 *       the bucket array, with one AVL tree per bucket.
 * @note All pools use the library-wide allocator. Keep it unchanged
 *       while any pool contains strings. See lwc_set_allocator().
 * @note Synchronize concurrent access to the same pool when acquiring
 *       or releasing references or clearing the pool.
 */
#ifndef LWC_STRINGPOOL_H
#define LWC_STRINGPOOL_H

#include "lwc/avltree.h"

#include <stdbool.h>
#include <stddef.h>

#ifdef LWC_ENABLE_ALLOCATOR

/** @brief A pool of shared, null-terminated strings. */
struct lwc_stringpool {
	struct lwc_avltree* buckets; /**< Caller-provided AVL trees indexed by hash. */
	size_t bucket_count; /**< Number of buckets. */
	size_t count; /**< Total number of distinct strings across all buckets. */
};

/**
 * @brief Zero-initializes a struct lwc_stringpool.
 * @note Call lwc_stringpool_init() to set up the buckets before interning.
 */
#define LWC_STRINGPOOL_INITIALIZER { NULL, 0, 0 }

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty string pool.
 * @param[out] self Pool to initialize.
 * @param[out] buckets Array of AVL trees to initialize.
 * @param[in] bucket_count Number of elements in the array.
 * @return true on success, false if buckets is NULL or bucket_count is zero.
 * @pre Clear a nonempty pool before reinitializing it.
 * @note Keep the array at a stable address and dedicated to this pool while
 *       in use. The bucket count does not limit the number of strings.
 * @note On failure the pool and array are unchanged.
 */
bool lwc_stringpool_init(struct lwc_stringpool* self, struct lwc_avltree* buckets, size_t bucket_count);

/**
 * @brief Acquires a reference to a shared string.
 * @param[in,out] self Pool to search or update.
 * @param[in] value Null-terminated string to intern.
 * @return An immutable pool-owned string, or NULL for a NULL input, a pool
 *         without buckets, more than UINT32_MAX bytes before the terminator,
 *         allocation failure, size overflow or reference count overflow.
 * @pre A custom allocator must provide storage aligned for pointers, size_t
 *      and uint64_t.
 * @note Lookup visits O(log n) nodes for n strings in the selected bucket.
 *       Each bucket orders its strings by byte length, then by 32-bit hash.
 *       The pool compares string bytes only when both match.
 * @note Equal byte strings in the same pool share a pointer while any
 *       reference remains. Only the first call copies the input. Release
 *       each successful result once or clear the entire pool.
 */
const char* lwc_stringpool_intern(struct lwc_stringpool* self, const char* value);

/**
 * @brief Releases one reference to an interned string.
 * @param[in,out] self Pool that returned the string.
 * @param[in] value Interned pointer or NULL to do nothing.
 * @pre A non-NULL value must be the exact pointer returned by a successful
 *      lwc_stringpool_intern() on this pool with a reference still held.
 * @note Release takes O(1) time while other references remain. The last
 *       release removes the entry in O(log n) time for n strings in the
 *       selected bucket and frees the string.
 */
void lwc_stringpool_release(struct lwc_stringpool* self, const char* value);

/**
 * @brief Frees all strings and empties the pool.
 * @param[in,out] self Pool to clear.
 * @note Invalidates all outstanding references regardless of their counts.
 *       Clearing visits all buckets and entries and retains the bucket
 *       array for reuse.
 */
void lwc_stringpool_clear(struct lwc_stringpool* self);

/**
 * @brief Counts distinct strings in the pool.
 * @param[in] self Pool to inspect.
 * @return Number of distinct strings with at least one reference.
 */
size_t lwc_stringpool_get_count(const struct lwc_stringpool* self);

/**
 * @brief Checks whether the pool is empty.
 * @param[in] self Pool to inspect.
 * @return true if the pool contains no strings, false otherwise.
 */
bool lwc_stringpool_is_empty(const struct lwc_stringpool* self);

#ifdef __cplusplus
}
#endif

#endif /* LWC_ENABLE_ALLOCATOR */
#endif /* LWC_STRINGPOOL_H */
