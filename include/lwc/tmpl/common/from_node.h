/* Intentionally unguarded. Generate a typed conversion for each intrusive collection. */
#ifndef LWC_TMPL_NODE_TYPE
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

#include <stddef.h>

static inline LWC_ITEM_TYPE* LWC_NAME(_from_node)(LWC_TMPL_NODE_TYPE* lwc_node) {
	void* lwc_item;

	if(lwc_node == NULL)
		return NULL;

	lwc_item = LWC_TMPL_ITEM_ADDRESS((char*)lwc_node);
	return (LWC_ITEM_TYPE*)lwc_item;
}

#endif
