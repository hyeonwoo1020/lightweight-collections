/**
 * @file
 * @brief Generates a typed intrusive red-black tree for lwc/template.h.
 * @note Shares binary search tree operations with the AVL tree.
 * @see common/binary_tree.h
 */
#include "../internal/rbtree.h"

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#elif !LWC_TMPL_IS_TUPLE(LWC_TMPL_ORDER_OPS)
#if LWC_TMPL_CAN_TRACE_KEY
#define LWC_TMPL_COLLECTION LWC_RBTREE
#include "../internal/key_error.h"
#undef LWC_TMPL_COLLECTION
#else
#error "LWC_RBTREE requires an ordered key. Use a built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM."
#endif
#else

#define LWC_TMPL_TREE_PREFIX lwc_rbtree
#include "common/binary_tree.h"
#undef LWC_TMPL_TREE_PREFIX

#endif
