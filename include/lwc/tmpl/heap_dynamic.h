/* Select owned storage while leaving LWC_OPTIONS available for the heap key. */
#define LWC_TMPL_DYNAMIC_HEAP
#include "heap.h"
#undef LWC_TMPL_DYNAMIC_HEAP
