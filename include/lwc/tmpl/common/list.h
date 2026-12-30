/* Intentionally unguarded. Generate operations shared by both linked lists. */
#if !defined(LWC_TMPL_APPLY) || !defined(LWC_TMPL_NODE_TYPE)
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#include "../../internal/debug.h"
#include "from_node.h"

typedef struct LWC_TYPE {
	LWC_TMPL_NODE_TYPE* head;
	LWC_TMPL_NODE_TYPE* tail;
	size_t count;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	LWC_TMPL_NODE_TYPE* next;
} LWC_NAME(_iter);

static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	lwc_self->head = NULL;
	lwc_self->tail = NULL;
	lwc_self->count = 0;
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	LWC_NAME(_init)(lwc_self);
}

#ifdef LWC_ENABLE_DEBUG_CHECKS
static inline bool LWC_NAME(_contains_node)(const LWC_TYPE* lwc_self, const LWC_TMPL_NODE_TYPE* lwc_node) {
	LWC_TMPL_NODE_TYPE* lwc_current;

	for(lwc_current = lwc_self->head; lwc_current != NULL; lwc_current = lwc_current->next) {
		if(lwc_current == lwc_node) {
			return true;
		}
	}

	return false;
}
#endif

/* A NULL predecessor selects the head link. */
static inline void LWC_NAME(_link)(LWC_TYPE* lwc_self, LWC_TMPL_NODE_TYPE* lwc_prev,
		LWC_TMPL_NODE_TYPE* lwc_next, LWC_TMPL_NODE_TYPE* lwc_node) {
	LWC_DEBUG_ASSERT(lwc_node != NULL);
	LWC_DEBUG_ASSERT(!LWC_NAME(_contains_node)(lwc_self, lwc_node));

	lwc_node->next = lwc_next;
	if(lwc_prev == NULL) {
		lwc_self->head = lwc_node;
	} else {
		lwc_prev->next = lwc_node;
	}

#ifdef LWC_TMPL_DOUBLY_LINKED
	lwc_node->prev = lwc_prev;
	if(lwc_next != NULL)
		lwc_next->prev = lwc_node;

#endif
	if(lwc_next == NULL)
		lwc_self->tail = lwc_node;

	lwc_self->count++;
}

static inline void LWC_NAME(_add_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	LWC_NAME(_link)(lwc_self, NULL, lwc_self->head, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_add_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	LWC_NAME(_link)(lwc_self, lwc_self->tail, NULL, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_insert_after)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, &lwc_position->LWC_NODE_MEMBER));
	LWC_NAME(_link)(lwc_self, &lwc_position->LWC_NODE_MEMBER,
			lwc_position->LWC_NODE_MEMBER.next, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_unlink)(LWC_TYPE* lwc_self, LWC_TMPL_NODE_TYPE* lwc_prev,
		LWC_TMPL_NODE_TYPE* lwc_node) {
	LWC_TMPL_NODE_TYPE* lwc_next = lwc_node->next;

	if(lwc_prev == NULL) {
		lwc_self->head = lwc_next;
	} else {
		lwc_prev->next = lwc_next;
	}

#ifdef LWC_TMPL_DOUBLY_LINKED
	if(lwc_next != NULL)
		lwc_next->prev = lwc_prev;

	lwc_node->prev = NULL;
#endif
	if(lwc_next == NULL)
		lwc_self->tail = lwc_prev;

	lwc_node->next = NULL;
	lwc_self->count--;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_first)(LWC_TYPE* lwc_self) {
	LWC_TMPL_NODE_TYPE* lwc_node = lwc_self->head;

	if(lwc_node == NULL)
		return NULL;

	LWC_NAME(_unlink)(lwc_self, NULL, lwc_node);
	return LWC_NAME(_from_node)(lwc_node);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_iter->next = lwc_self->head;
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	LWC_TMPL_NODE_TYPE* lwc_node = lwc_iter->next;

	if(lwc_node != NULL)
		lwc_iter->next = lwc_node->next;

	return LWC_NAME(_from_node)(lwc_node);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_self->head);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_self->tail);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_next)(const LWC_ITEM_TYPE* lwc_item) {
	LWC_DEBUG_ASSERT(lwc_item != NULL);
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.next);
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->count;
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 0;
}

#endif
