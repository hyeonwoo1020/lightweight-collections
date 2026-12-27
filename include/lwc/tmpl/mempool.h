/**
 * @file
 * @brief Generates a typed memory pool for lwc/template.h.
 */
#include "lwc/mempool.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef union LWC_NAME(_block) {
	LWC_ITEM_TYPE item;
	void* next;
} LWC_NAME(_block);

typedef struct LWC_TYPE {
	struct lwc_mempool pool;
} LWC_TYPE;

static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_NAME(_block)* lwc_blocks, size_t lwc_capacity) {
	return lwc_mempool_init(&lwc_self->pool, lwc_blocks, sizeof(*lwc_blocks), lwc_capacity);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_alloc)(LWC_TYPE* lwc_self) {
	return (LWC_ITEM_TYPE*)lwc_mempool_alloc(&lwc_self->pool);
}

static inline void LWC_NAME(_free)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	/* The free link may be larger than the item member of the union. */
	LWC_NAME(_block)* lwc_block = (LWC_NAME(_block)*)(void*)lwc_item;

	lwc_mempool_free(&lwc_self->pool, lwc_block);
}

static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_mempool_is_full(&lwc_self->pool);
}

#endif
