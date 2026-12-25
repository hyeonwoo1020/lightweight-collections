/**
 * @file
 * @brief Defines the item type and typed lists used by the wrapper tests.
 */
#ifndef TEST_LINKEDLIST_TMPL_H
#define TEST_LINKEDLIST_TMPL_H

#include <lwc/linkedlist.h>

/*
 * Keep a field before node so that the node address differs from the item
 * address. A direct cast from a node pointer to an item pointer would then
 * fail the identity check in the test. The value itself is immaterial.
 */
struct item {
	int value;
	struct lwc_linkedlist_node node;
	struct lwc_linkedlist_node reverse_node;
};

#define LWC_LINKEDLIST_DEFINE (item_list, struct item, node)
#include <lwc/tmpl/linkedlist.h>

#define LWC_LINKEDLIST_DEFINE (reverse_list, struct item, reverse_node)
#include <lwc/tmpl/linkedlist.h>

#ifdef LWC_LINKEDLIST_DEFINE
#error "The template must undefine LWC_LINKEDLIST_DEFINE after each inclusion"
#endif

#endif /* TEST_LINKEDLIST_TMPL_H */
