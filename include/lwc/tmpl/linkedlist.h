/**
 * @file
 * @brief Generates a typed interface for an intrusive doubly linked list.
 *
 * Define `LWC_LINKEDLIST_DEFINE` as `(list_type, item_type, node_member)` before each inclusion.
 * @code{.c}
 * #include <lwc/linkedlist.h>
 *
 * struct item {
 *     int value;
 *     struct lwc_linkedlist_node node;
 * };
 *
 * #define LWC_LINKEDLIST_DEFINE (item_list, struct item, node)
 * #include <lwc/tmpl/linkedlist.h>
 * @endcode
 *
 * @pre The item type must be complete and the selected member must be a
 *      struct lwc_linkedlist_node.
 * @pre A non-NULL node passed to `item_list_from_node` must be the selected
 *      member of a live, properly aligned item.
 * @note Include this header at file scope once per distinct list type.
 *       Each inclusion undefines `LWC_LINKEDLIST_DEFINE` and the template helpers.
 * @note The generated functions use the list type as their prefix and accept
 *       and return item pointers in place of node pointers. Lookups on a const
 *       list return pointers to mutable items.
 * @note `item_list_clear` empties the list in O(1) time and invalidates its
 *       iterators. It does not modify the items or their embedded nodes.
 * @note In the example, `item_list_from_node` recovers an item from its node
 *       and preserves NULL. Both `item_list_get_next` and `item_list_get_prev`
 *       take only the current item, which must be non-NULL.
 * @note Declare an `item_list_iter iter` and call `item_list_get_iter(&list, &iter)`.
 *       Call `item_list_iter_next(&iter)` until it returns NULL. The iterator saves the
 *       successor before returning, so you may remove the current item.
 */
#include "lwc/linkedlist.h"

/* Intentionally unguarded so each inclusion can define a different list. */
#ifndef LWC_LINKEDLIST_DEFINE
#error "Define LWC_LINKEDLIST_DEFINE as (list_type, item_type, node_member) before including lwc/tmpl/linkedlist.h"
#else

#define LWC_TMPL_APPLY(selector, tuple) selector tuple
#define LWC_TMPL_FIRST(a, b, c) a
#define LWC_TMPL_SECOND(a, b, c) b
#define LWC_TMPL_THIRD(a, b, c) c

#define LWC_TMPL_CONCAT_IMPL(prefix, suffix) prefix##suffix
#define LWC_TMPL_CONCAT(prefix, suffix) LWC_TMPL_CONCAT_IMPL(prefix, suffix)

#define LWC_LIST_TYPE LWC_TMPL_APPLY(LWC_TMPL_FIRST, LWC_LINKEDLIST_DEFINE)
#define LWC_ITEM_TYPE LWC_TMPL_APPLY(LWC_TMPL_SECOND, LWC_LINKEDLIST_DEFINE)
#define LWC_NODE_MEMBER LWC_TMPL_APPLY(LWC_TMPL_THIRD, LWC_LINKEDLIST_DEFINE)
#define LWC_LIST_NAME(suffix) LWC_TMPL_CONCAT(LWC_LIST_TYPE, suffix)

typedef struct LWC_LIST_TYPE {
	struct lwc_linkedlist list;
} LWC_LIST_TYPE;

typedef struct LWC_LIST_NAME(_iter) {
	struct lwc_linkedlist_iter iter;
} LWC_LIST_NAME(_iter);

static inline LWC_ITEM_TYPE* LWC_LIST_NAME(_from_node)(struct lwc_linkedlist_node* lwc_node) {
	void* lwc_item;

	if(lwc_node == NULL)
		return NULL;

	lwc_item = (char*)lwc_node - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER);
	return (LWC_ITEM_TYPE*)lwc_item;
}

static inline void LWC_LIST_NAME(_init)(LWC_LIST_TYPE* lwc_self) {
	lwc_linkedlist_init(&lwc_self->list);
}

static inline void LWC_LIST_NAME(_clear)(LWC_LIST_TYPE* lwc_self) {
	lwc_linkedlist_clear(&lwc_self->list);
}

static inline void LWC_LIST_NAME(_add_last)(LWC_LIST_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_linkedlist_add_last(&lwc_self->list, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_LIST_NAME(_add_first)(LWC_LIST_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_linkedlist_add_first(&lwc_self->list, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_LIST_NAME(_insert_before)(LWC_LIST_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	lwc_linkedlist_insert_before(&lwc_self->list, &lwc_position->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_LIST_NAME(_insert_after)(LWC_LIST_TYPE* lwc_self,
		LWC_ITEM_TYPE* lwc_position, LWC_ITEM_TYPE* lwc_item) {
	lwc_linkedlist_insert_after(&lwc_self->list, &lwc_position->LWC_NODE_MEMBER, &lwc_item->LWC_NODE_MEMBER);
}

static inline void LWC_LIST_NAME(_remove)(LWC_LIST_TYPE* lwc_self, LWC_ITEM_TYPE* lwc_item) {
	lwc_linkedlist_remove(&lwc_self->list, &lwc_item->LWC_NODE_MEMBER);
}

static inline LWC_ITEM_TYPE* LWC_LIST_NAME(_remove_first)(LWC_LIST_TYPE* lwc_self) {
	return LWC_LIST_NAME(_from_node)(lwc_linkedlist_remove_first(&lwc_self->list));
}

static inline LWC_ITEM_TYPE* LWC_LIST_NAME(_remove_last)(LWC_LIST_TYPE* lwc_self) {
	return LWC_LIST_NAME(_from_node)(lwc_linkedlist_remove_last(&lwc_self->list));
}

static inline LWC_ITEM_TYPE* LWC_LIST_NAME(_get_first)(const LWC_LIST_TYPE* lwc_self) {
	return LWC_LIST_NAME(_from_node)(lwc_linkedlist_get_first(&lwc_self->list));
}

static inline LWC_ITEM_TYPE* LWC_LIST_NAME(_get_last)(const LWC_LIST_TYPE* lwc_self) {
	return LWC_LIST_NAME(_from_node)(lwc_linkedlist_get_last(&lwc_self->list));
}

static inline LWC_ITEM_TYPE* LWC_LIST_NAME(_get_next)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_LIST_NAME(_from_node)(lwc_linkedlist_get_next(&lwc_item->LWC_NODE_MEMBER));
}

static inline LWC_ITEM_TYPE* LWC_LIST_NAME(_get_prev)(const LWC_ITEM_TYPE* lwc_item) {
	return LWC_LIST_NAME(_from_node)(lwc_linkedlist_get_prev(&lwc_item->LWC_NODE_MEMBER));
}

static inline size_t LWC_LIST_NAME(_get_count)(const LWC_LIST_TYPE* lwc_self) {
	return lwc_linkedlist_get_count(&lwc_self->list);
}

static inline bool LWC_LIST_NAME(_is_empty)(const LWC_LIST_TYPE* lwc_self) {
	return lwc_linkedlist_is_empty(&lwc_self->list);
}

static inline void LWC_LIST_NAME(_get_iter)(const LWC_LIST_TYPE* lwc_self, LWC_LIST_NAME(_iter)* lwc_iter) {
	lwc_linkedlist_get_iter(&lwc_self->list, &lwc_iter->iter);
}

static inline LWC_ITEM_TYPE* LWC_LIST_NAME(_iter_next)(LWC_LIST_NAME(_iter)* lwc_iter) {
	return LWC_LIST_NAME(_from_node)(lwc_linkedlist_iter_next(&lwc_iter->iter));
}

#undef LWC_LIST_NAME
#undef LWC_NODE_MEMBER
#undef LWC_ITEM_TYPE
#undef LWC_LIST_TYPE

#undef LWC_TMPL_CONCAT
#undef LWC_TMPL_CONCAT_IMPL
#undef LWC_TMPL_THIRD
#undef LWC_TMPL_SECOND
#undef LWC_TMPL_FIRST
#undef LWC_TMPL_APPLY

#undef LWC_LINKEDLIST_DEFINE

#endif
