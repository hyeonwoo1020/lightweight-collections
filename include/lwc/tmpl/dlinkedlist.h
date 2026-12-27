/**
 * @file
 * @brief Generates a typed intrusive doubly linked list for lwc/template.h.
 */
#include "lwc/dlinkedlist.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

typedef struct LWC_TYPE {
	struct lwc_dlinkedlist list;
} LWC_TYPE;

typedef struct LWC_NAME(_iter) {
	struct lwc_dlinkedlist_iter iter;
} LWC_NAME(_iter);

static inline LWC_ITEM_TYPE* LWC_NAME(_from_node)(struct lwc_dlinkedlist_node* lwc_node) {
	void* lwc_item;

	if(lwc_node == NULL)
		return NULL;

	lwc_item = (char*)lwc_node - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER);
	return (LWC_ITEM_TYPE*)lwc_item;
}

static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	lwc_dlinkedlist_init(&lwc_self->list);
}

static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_dlinkedlist_clear(&lwc_self->list);
}

static inline void LWC_NAME(_add_last)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_dlinkedlist_add_last(&lwc_self->list, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_add_first)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_dlinkedlist_add_first(&lwc_self->list, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_insert_before)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	lwc_dlinkedlist_insert_before(&lwc_self->list, &lwc_position->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_insert_after)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	lwc_dlinkedlist_insert_after(&lwc_self->list, &lwc_position->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_dlinkedlist_remove(&lwc_self->list, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_first)(LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_dlinkedlist_remove_first(&lwc_self->list));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_remove_last)(LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_dlinkedlist_remove_last(&lwc_self->list));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_first)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_dlinkedlist_get_first(&lwc_self->list));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_last)(const LWC_TYPE* lwc_self) {
	return LWC_NAME(_from_node)(lwc_dlinkedlist_get_last(&lwc_self->list));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_next)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_dlinkedlist_get_next(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_NAME(_get_prev)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_NAME(_from_node)(lwc_dlinkedlist_get_prev(&lwc_item->LWC_NODE_MEMBER));
}

static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_dlinkedlist_get_count(&lwc_self->list);
}

static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_dlinkedlist_is_empty(&lwc_self->list);
}

static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_dlinkedlist_get_iter(&lwc_self->list, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return LWC_NAME(_from_node)(lwc_dlinkedlist_iter_next(&lwc_iter->iter));
}

#endif
