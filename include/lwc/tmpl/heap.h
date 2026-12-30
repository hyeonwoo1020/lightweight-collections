/**
 * @file
 * @brief Generates a typed intrusive binary heap for lwc/template.h.
 * @note Uses shared helpers for node conversion and dynamic growth of the node pointer array.
 * @see common/from_node.h, common/dynamic.h
 */
#include "lwc/heap.h"
#include "../internal/debug.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#elif !LWC_TMPL_IS_TUPLE(LWC_TMPL_ORDER_OPS)
#if LWC_TMPL_CAN_TRACE_KEY
#define LWC_TMPL_COLLECTION LWC_HEAP
#include "../internal/key_error.h"
#undef LWC_TMPL_COLLECTION
#elif LWC_DYNAMIC
#error "LWC_HEAP_DYNAMIC requires an ordered key. Use a built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM."
#else
#error "LWC_HEAP requires an ordered key. Use a built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM."
#endif
#else

typedef struct LWC_TYPE {
	struct lwc_heap_node** nodes;
	size_t capacity;
	size_t count;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	const LWC_TYPE* heap;
	size_t next;
} LWC_NAME(_iter);

#include "../internal/key_begin.h"

#define LWC_TMPL_NODE_TYPE struct lwc_heap_node
#include "common/from_node.h"
#undef LWC_TMPL_NODE_TYPE

static inline int LWC_NAME(_compare_nodes)(const struct lwc_heap_node* lwc_a,
		const struct lwc_heap_node* lwc_b) {
	const void* lwc_left = LWC_TMPL_ITEM_ADDRESS((const char*)lwc_a);
	const void* lwc_right = LWC_TMPL_ITEM_ADDRESS((const char*)lwc_b);
	const LWC_NAME(_key_type)* lwc_key_a = &((const LWC_ITEM_TYPE*)lwc_left)->LWC_KEY_MEMBER;
	const LWC_NAME(_key_type)* lwc_key_b = &((const LWC_ITEM_TYPE*)lwc_right)->LWC_KEY_MEMBER;

	return LWC_COMPARE_FN(*lwc_key_a, *lwc_key_b);
}

#ifdef LWC_ENABLE_DEBUG_CHECKS
static inline bool LWC_NAME(_contains_node)(const LWC_TYPE* lwc_self, const struct lwc_heap_node* lwc_node) {
	size_t lwc_i;

	for(lwc_i = 0; lwc_i < lwc_self->count; lwc_i++) {
		if(lwc_self->nodes[lwc_i] == lwc_node) {
			return true;
		}
	}

	return false;
}
#endif

static inline void LWC_NAME(_set_node)(LWC_TYPE* lwc_self, size_t lwc_index, struct lwc_heap_node* lwc_node) {
	lwc_self->nodes[lwc_index] = lwc_node;
	lwc_node->index = lwc_index;
}

/* Move ancestors or descendants into the hole until the new node fits. */
static inline void LWC_NAME(_sift)(LWC_TYPE* lwc_self, size_t lwc_start, struct lwc_heap_node* lwc_node) {
	struct lwc_heap_node** lwc_nodes = lwc_self->nodes;
	size_t lwc_index = lwc_start;
	size_t lwc_parent;
	size_t lwc_child;

	while(lwc_index > 0) {
		lwc_parent = (lwc_index - 1) / 2;
		if(LWC_NAME(_compare_nodes)(lwc_node, lwc_nodes[lwc_parent]) >= 0) {
			break;
		}

		LWC_NAME(_set_node)(lwc_self, lwc_index, lwc_nodes[lwc_parent]);
		lwc_index = lwc_parent;
	}

	/* A node that moved up already precedes both of its new children. */
	if(lwc_index == lwc_start) {
		while(lwc_index < lwc_self->count / 2) {
			lwc_child = lwc_index * 2 + 1;
			if(lwc_child + 1 < lwc_self->count &&
					LWC_NAME(_compare_nodes)(lwc_nodes[lwc_child + 1], lwc_nodes[lwc_child]) < 0) {
				lwc_child++;
			}

			if(LWC_NAME(_compare_nodes)(lwc_node, lwc_nodes[lwc_child]) <= 0) {
				break;
			}

			LWC_NAME(_set_node)(lwc_self, lwc_index, lwc_nodes[lwc_child]);
			lwc_index = lwc_child;
		}
	}

	LWC_NAME(_set_node)(lwc_self, lwc_index, lwc_node);
}

#if LWC_DYNAMIC
#define LWC_TMPL_HEAP
#include "common/dynamic.h"
#undef LWC_TMPL_HEAP
#else
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self,
		struct lwc_heap_node** lwc_nodes, size_t lwc_capacity) {
	if(lwc_nodes == NULL)
		return false;

	if(lwc_capacity == 0)
		return false;

	lwc_self->nodes = lwc_nodes;
	lwc_self->capacity = lwc_capacity;
	lwc_self->count = 0;
	return true;
}
#endif

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_self->count = 0;
}

static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_heap_node* lwc_node;

#if LWC_DYNAMIC
	if(!LWC_NAME(_ensure_space)(lwc_self))
		return false;
#else
	if(lwc_self->count == lwc_self->capacity)
		return false;
#endif

	LWC_DEBUG_ASSERT(lwc_item != NULL);
	lwc_node = &lwc_item->LWC_NODE_MEMBER;
	LWC_DEBUG_ASSERT(!LWC_NAME(_contains_node)(lwc_self, lwc_node));
	lwc_self->count++;
	LWC_NAME(_sift)(lwc_self, lwc_self->count - 1, lwc_node);
	return true;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_top)(const LWC_TYPE* lwc_self) {
	if(lwc_self->count == 0)
		return NULL;

	return LWC_NAME(_from_node)(lwc_self->nodes[0]);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_heap_node* lwc_node = &lwc_item->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, lwc_node));
	LWC_DEBUG_ASSERT(lwc_node->index < lwc_self->count);
	LWC_DEBUG_ASSERT(lwc_self->nodes[lwc_node->index] == lwc_node);

	lwc_self->count--;
	if(lwc_node->index != lwc_self->count)
		LWC_NAME(_sift)(lwc_self, lwc_node->index, lwc_self->nodes[lwc_self->count]);

	lwc_self->nodes[lwc_self->count] = NULL;
	lwc_node->index = SIZE_MAX;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_pop)(LWC_TYPE* lwc_self) {
	LWC_ITEM_TYPE* lwc_top = LWC_NAME(_get_top)(lwc_self);

	if(lwc_top != NULL)
		LWC_NAME(_remove)(lwc_self, lwc_top);

	return lwc_top;
}

static inline void LWC_NAME(_update)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_heap_node* lwc_node = &lwc_item->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, lwc_node));
	LWC_DEBUG_ASSERT(lwc_node->index < lwc_self->count);
	LWC_DEBUG_ASSERT(lwc_self->nodes[lwc_node->index] == lwc_node);

	LWC_NAME(_sift)(lwc_self, lwc_node->index, lwc_node);
}

static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->count;
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0;
}

static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == lwc_self->capacity;
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_iter->heap = lwc_self;
	lwc_iter->next = 0;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	if(lwc_iter->next == lwc_iter->heap->count)
		return NULL;

	return LWC_NAME(_from_node)(lwc_iter->heap->nodes[lwc_iter->next++]);
}

#include "../internal/key_end.h"

#endif
