#include "lwc/allocator.h"

#ifdef LWC_ENABLE_ALLOCATOR
#include <stdlib.h>

static struct lwc_allocator current_allocator = { malloc, free };

bool lwc_set_allocator(const struct lwc_allocator* allocator) {
	if(allocator == NULL)
		return false;

	if(allocator->allocate == NULL)
		return false;

	if(allocator->deallocate == NULL)
		return false;

	current_allocator = *allocator;
	return true;
}

struct lwc_allocator lwc_get_allocator(void) {
	return current_allocator;
}
#endif
