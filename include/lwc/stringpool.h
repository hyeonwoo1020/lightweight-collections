/**
 * @file
 * @brief Reference-counted string interning.
 * @note Available when LWC_ENABLE_ALLOCATOR is defined. Each pool owns
 *       one immutable copy of each distinct string in an AVL tree.
 *       No separate storage is needed to initialize the pool.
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
	struct lwc_avltree tree; /**< One entry per distinct string. */
};

/** @brief Initializes an empty string pool ready for use. */
#define LWC_STRINGPOOL_INITIALIZER { LWC_AVLTREE_INITIALIZER }

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty string pool.
 * @param[out] self Pool to initialize.
 * @pre Clear a nonempty pool before reinitializing it.
 */
void lwc_stringpool_init(struct lwc_stringpool* self);

/**
 * @brief Acquires a reference to a shared string.
 * @param[in,out] self Pool to search or update.
 * @param[in] value Null-terminated string to intern.
 * @return An immutable pool-owned string, or NULL for a NULL input, more than
 *         UINT32_MAX bytes before the terminator, allocation failure, size
 *         overflow or reference count overflow.
 * @pre A custom allocator must provide storage aligned for pointers, size_t
 *      and uint64_t.
 * @note Lookup visits O(log n) nodes. The pool compares string bytes when
 *       both the length and the 32-bit hash match.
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
 *       release removes the entry in O(log n) time and frees the string.
 */
void lwc_stringpool_release(struct lwc_stringpool* self, const char* value);

/**
 * @brief Frees all strings and empties the pool.
 * @param[in,out] self Pool to clear.
 * @note Invalidates all outstanding references regardless of their counts.
 *       Clearing takes O(n) time and leaves the pool ready for reuse.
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
