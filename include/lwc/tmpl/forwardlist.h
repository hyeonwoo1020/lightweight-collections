/**
 * @file
 * @brief Generates a typed intrusive singly linked list for lwc/template.h.
 * @note Uses the shared conversion from an embedded node to its item.
 * @see common/list.h
 */
#include "lwc/forwardlist.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#define LWC_TMPL_NODE_TYPE struct lwc_forwardlist_node
#include "common/list.h"
#undef LWC_TMPL_NODE_TYPE

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_after)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_position) {
	struct lwc_forwardlist_node* lwc_prev = &lwc_position->LWC_NODE_MEMBER;
	struct lwc_forwardlist_node* lwc_node;

	LWC_DEBUG_ASSERT(LWC_NAME(_contains_node)(lwc_self, lwc_prev));
	lwc_node = lwc_prev->next;
	if(lwc_node == NULL)
		return NULL;

	LWC_NAME(_unlink)(lwc_self, lwc_prev, lwc_node);
	return LWC_NAME(_from_node)(lwc_node);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	struct lwc_forwardlist_node* lwc_prev = NULL;
	struct lwc_forwardlist_node* lwc_node;

	LWC_DEBUG_ASSERT(lwc_item != NULL);
	for(lwc_node = lwc_self->head; lwc_node != NULL; lwc_node = lwc_node->next) {
		if(lwc_node == &lwc_item->LWC_NODE_MEMBER) {
			LWC_NAME(_unlink)(lwc_self, lwc_prev, lwc_node);
			return;
		}

		lwc_prev = lwc_node;
	}
}

#endif
