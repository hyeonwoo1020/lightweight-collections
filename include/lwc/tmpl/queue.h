/**
 * @file
 * @brief Generates a typed FIFO queue for lwc/template.h.
 * @note Shares the circular array implementation with the deque.
 * @see common/circular.h
 */
#include "lwc/queue.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#define LWC_TMPL_PUSH_BACK LWC_NAME(_push)
#define LWC_TMPL_POP_FRONT LWC_NAME(_pop)
#include "common/circular.h"
#undef LWC_TMPL_POP_FRONT
#undef LWC_TMPL_PUSH_BACK

#endif
