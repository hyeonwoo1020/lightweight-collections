/**
 * @file
 * @brief Generates a typed intrusive doubly linked list for lwc/template.h.
 * @note Uses the shared conversion from an embedded node to its item.
 * @see common/list.h
 */
#include "lwc/linkedlist.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#define LWC_TMPL_NODE_TYPE struct lwc_linkedlist_node
#define LWC_TMPL_DOUBLY_LINKED
#include "common/list.h"
#undef LWC_TMPL_DOUBLY_LINKED
#undef LWC_TMPL_NODE_TYPE

static inline void LWC_NAME(_insert_before)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, &lwc_position->LWC_NODE_MEMBER));
	LWC_NAME(_link)(lwc_self, lwc_position->LWC_NODE_MEMBER.prev,
			&lwc_position->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_linkedlist_node* lwc_node = &lwc_item->LWC_NODE_MEMBER;

	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, lwc_node));
	LWC_NAME(_unlink)(lwc_self, lwc_node->prev, lwc_node);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_last)(LWC_TYPE* lwc_self) {
	struct lwc_linkedlist_node* lwc_node = lwc_self->tail;

	if(lwc_node == NULL)
		return NULL;

	LWC_NAME(_unlink)(lwc_self, lwc_node->prev, lwc_node);
	return LWC_NAME(_from_node)(lwc_node);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev)(const LWC_ITEM_TYPE* lwc_item) {
	LWC_DEBUG_ASSERT(lwc_item != NULL);
	return LWC_NAME(_from_node)(lwc_item->LWC_NODE_MEMBER.prev);
}

#endif
