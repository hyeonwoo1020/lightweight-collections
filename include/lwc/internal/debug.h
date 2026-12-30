#ifndef LWC_INTERNAL_DEBUG_H
#define LWC_INTERNAL_DEBUG_H

#include <stdbool.h>
#include <stddef.h>

#ifdef LWC_ENABLE_DEBUG_CHECKS
#include <stdio.h>
#include <stdlib.h>

/* Keep diagnostics independent of the application's assert and NDEBUG. */
static inline void lwc_debug_fail(const char* file, int line, const char* function, const char* condition) {
	fprintf(stderr, "%s:%d: %s: lwc check failed: %s\n", file, line, function, condition);
	abort();
}

#define LWC_DEBUG_ASSERT(condition) \
	((condition) ? (void)0 : lwc_debug_fail(__FILE__, __LINE__, __func__, #condition))

/* Equality is defined even for pointers into unrelated objects. A map output
 * can point inside an entry, so check byte addresses without reading storage. */
static inline bool lwc_debug_contains_address(const volatile void* storage, size_t size,
		const volatile void* out) {
	const volatile unsigned char* bytes = (const volatile unsigned char*)storage;
	size_t i;

	if(out == NULL)
		return false;

	for(i = 0; i < size; i++) {
		if(out == &bytes[i])
			return true;
	}

	return false;
}

#define LWC_DEBUG_CHECK_OUTPUT(array, count, out) \
	(lwc_debug_contains_address(array, (count) * sizeof(*(array)), out) \
		? lwc_debug_fail(__FILE__, __LINE__, __func__, #out " points into " #array) : (void)0)
#else
#define LWC_DEBUG_ASSERT(condition) ((void)0)
#define LWC_DEBUG_CHECK_OUTPUT(array, count, out) ((void)0)
#endif

#endif /* LWC_INTERNAL_DEBUG_H */
