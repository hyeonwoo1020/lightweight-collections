#ifndef LWC_INTERNAL_CIRCULAR_H
#define LWC_INTERNAL_CIRCULAR_H

#include <stddef.h>

/* For head < capacity and offset <= capacity, wrap without overflowing head + offset. */
static inline size_t lwc_circular_slot(size_t head, size_t capacity, size_t offset) {
	size_t remaining = capacity - head;

	if(offset >= remaining)
		return offset - remaining;

	return head + offset;
}

static inline size_t lwc_circular_prev(size_t head, size_t capacity) {
	return head == 0 ? capacity - 1 : head - 1;
}

#endif /* LWC_INTERNAL_CIRCULAR_H */
