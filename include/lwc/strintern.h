/**
 * @file
 * @brief Reference-counted string interning.
 * @note Available when LWC_ENABLE_ALLOCATOR is defined. Each table owns
 *       one immutable copy of each distinct string. The caller supplies
 *       the bucket array, with one AVL tree per bucket.
 * @note All tables use the library-wide allocator. Keep it unchanged
 *       while any table contains strings. See lwc_set_allocator().
 * @note Synchronize concurrent access to the same table when acquiring
 *       or releasing references or clearing the table.
 */
#ifndef LWC_STRINTERN_H
#define LWC_STRINTERN_H

#include "lwc/avltree.h"

#include <stdbool.h>
#include <stddef.h>

#ifdef LWC_ENABLE_ALLOCATOR

/** @brief A table of shared, null-terminated strings. */
struct lwc_strintern {
	struct lwc_avltree* buckets; /**< Caller-provided AVL trees indexed by hash. */
	size_t bucket_count; /**< Number of buckets. */
	size_t count; /**< Total number of distinct strings across all buckets. */
};

/**
 * @brief Zero-initializes a struct lwc_strintern.
 * @note Call lwc_strintern_init() to set up the buckets before interning.
 */
#define LWC_STRINTERN_INITIALIZER { NULL, 0, 0 }

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty string intern table.
 * @param[out] self Table to initialize.
 * @param[out] buckets Array of AVL trees to initialize.
 * @param[in] bucket_count Number of elements in the array.
 * @return true on success, false if buckets is NULL or bucket_count is zero.
 * @pre Clear a nonempty table before reinitializing it.
 * @note Keep the array at a stable address and dedicated to this table while
 *       in use. The bucket count does not limit the number of strings.
 * @note On failure the table and array are unchanged.
 */
bool lwc_strintern_init(struct lwc_strintern* self, struct lwc_avltree* buckets, size_t bucket_count);

/**
 * @brief Acquires a reference to an interned string.
 * @param[in,out] self Table to search or update.
 * @param[in] value Null-terminated string to intern.
 * @return An immutable table-owned string, or NULL for a NULL input, a table
 *         without buckets, more than UINT32_MAX bytes before the terminator,
 *         allocation failure, size overflow or reference count overflow.
 * @pre A custom allocator must provide storage aligned for pointers, size_t
 *      and uint64_t.
 * @note Lookup visits O(log n) nodes for n strings in the selected bucket.
 *       Each bucket orders its strings by byte length, then by 32-bit hash.
 *       The table compares string bytes only when both match.
 * @note Equal byte strings in the same table share a pointer while any
 *       reference remains. Only the first call copies the input. Call
 *       lwc_strintern_release() once per successful acquisition or call
 *       lwc_strintern_clear() to invalidate all references.
 */
const char* lwc_strintern_acquire(struct lwc_strintern* self, const char* value);

/**
 * @brief Releases one reference to an interned string.
 * @param[in,out] self Table that returned the string.
 * @param[in] value Interned pointer or NULL to do nothing.
 * @pre A non-NULL value must be the exact pointer returned by a successful
 *      lwc_strintern_acquire() on this table with a reference still held.
 * @note Release takes O(1) time while other references remain. The last
 *       release removes the entry in O(log n) time for n strings in the
 *       selected bucket and frees the string.
 */
void lwc_strintern_release(struct lwc_strintern* self, const char* value);

/**
 * @brief Frees all strings and empties the table.
 * @param[in,out] self Table to clear.
 * @note Invalidates all outstanding references regardless of their counts.
 *       Clearing visits all buckets and entries and retains the bucket
 *       array for reuse.
 */
void lwc_strintern_clear(struct lwc_strintern* self);

/**
 * @brief Counts distinct strings in the table.
 * @param[in] self Table to inspect.
 * @return Number of distinct strings with at least one reference.
 */
size_t lwc_strintern_get_count(const struct lwc_strintern* self);

/**
 * @brief Checks whether the table is empty.
 * @param[in] self Table to inspect.
 * @return true if the table contains no strings, false otherwise.
 */
bool lwc_strintern_is_empty(const struct lwc_strintern* self);

#ifdef __cplusplus
}
#endif

#endif /* LWC_ENABLE_ALLOCATOR */
#endif /* LWC_STRINTERN_H */
