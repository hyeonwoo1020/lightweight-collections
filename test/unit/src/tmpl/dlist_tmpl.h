/**
 * @file
 * @brief Defines the item type and typed lists used by the wrapper tests.
 */
#ifndef TEST_DLIST_TMPL_H
#define TEST_DLIST_TMPL_H

#include <lwc/dlist.h>

/*
 * Keep a field before node so that the node address differs from the item
 * address. A direct cast from a node pointer to an item pointer would then
 * fail the identity check in the test. The value itself is immaterial.
 */
struct item {
	int value;
	struct lwc_dlist_node node;
	struct lwc_dlist_node reverse_node;
};

#define LWC_TEMPLATE LWC_DLIST(item_list, struct item, node)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_DLIST(reverse_list, struct item, reverse_node)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a list"
#endif

#endif /* TEST_DLIST_TMPL_H */
