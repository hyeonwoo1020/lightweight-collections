#ifndef LWC_DEBUG_H
#define LWC_DEBUG_H

#include "lwc/internal/debug.h"

#ifdef LWC_ENABLE_DEBUG_CHECKS
#include "lwc/foreach.h"

/* Only inspect live nodes. A candidate's links may be uninitialized or
 * left over from a clear operation. */
#define LWC_DEFINE_DEBUG_CONTAINS(prefix) \
	static bool prefix##_contains_node(const struct prefix* self, const struct prefix##_node* node) { \
		struct prefix##_node* current; \
		\
		LWC_FOREACH(prefix, self, current) { \
			if(current == node) \
				return true; \
		} \
		\
		return false; \
	}
#else
#define LWC_DEFINE_DEBUG_CONTAINS(prefix)
#endif

#endif /* LWC_DEBUG_H */
