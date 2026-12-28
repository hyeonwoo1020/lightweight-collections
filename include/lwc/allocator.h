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
 * @note Failure leaves the current allocator unchanged. Synchronize changes
 *       with other calls to lwc_set_allocator() and lwc_get_allocator().
 */
bool lwc_set_allocator(const struct lwc_allocator* allocator);

/**
 * @brief Gets the current allocator.
 * @return A copy of the function pair, initially malloc and free.
 * @note Use the same pair to allocate and release a block. Later calls to
 *       lwc_set_allocator() leave previously returned copies unchanged.
 */
struct lwc_allocator lwc_get_allocator(void);

#ifdef __cplusplus
}
#endif

#endif /* LWC_ENABLE_ALLOCATOR */
#endif /* LWC_ALLOCATOR_H */
