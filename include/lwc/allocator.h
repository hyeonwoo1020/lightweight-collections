/**
 * @file
 * @brief Library-wide allocator configuration.
 * @note Available when LWC_ENABLE_ALLOCATOR is defined.
 */
#ifndef LWC_ALLOCATOR_H
#define LWC_ALLOCATOR_H

#include <stdbool.h>
#include <stddef.h>

#ifdef LWC_ENABLE_ALLOCATOR

/** @brief A matching pair of allocation and deallocation functions. */
struct lwc_allocator {
	void* (*allocate)(size_t size); /**< Allocates size bytes or returns NULL on failure. */
	void (*deallocate)(void* ptr); /**< Releases memory returned by allocate. */
};

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Sets the current allocator.
 * @param[in] allocator Function pair to copy.
 * @return true on success, false if the pointer or either function is NULL.
 * @pre Set a custom allocator before the first allocation. Before changing
 *      it, call fini on all dynamic collections and release every outstanding
 *      allocation, including all interned strings.
 * @note The caller must enforce this precondition and synchronize changes
 *       with all uses of the allocator. Failure leaves the current pair unchanged.
 */
bool lwc_set_allocator(const struct lwc_allocator* allocator);

/**
 * @brief Gets the current allocator.
 * @return A copy of the function pair, initially malloc and free.
 * @note Use the same pair to allocate and release a block.
 */
struct lwc_allocator lwc_get_allocator(void);

#ifdef __cplusplus
}
#endif

#endif /* LWC_ENABLE_ALLOCATOR */
#endif /* LWC_ALLOCATOR_H */
