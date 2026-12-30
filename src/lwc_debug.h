#ifndef LWC_DEBUG_H
#define LWC_DEBUG_H

#include "../include/lwc/internal/debug.h"

#ifdef LWC_ENABLE_DEBUG_CHECKS
#include "lwc/foreach.h"

/* Only inspect live nodes. A candidate's links may be uninitialized or
 * left over from a clear operation. */
#define LWC_DEFINE_DEBUG_CONTAINS(prefix, node_type) \
	static bool prefix##_contains_node(const struct prefix* self, const struct node_type* node) { \
		struct node_type* current; \
		\
		LWC_FOREACH(prefix, self, current) { \
			if(current == node) { \
				return true; \
			} \
		} \
		\
		return false; \
	}
#else
#define LWC_DEFINE_DEBUG_CONTAINS(prefix, node_type)
#endif

#endif /* LWC_DEBUG_H */
