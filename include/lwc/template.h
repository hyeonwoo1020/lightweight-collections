/**
 * @file
 * @brief Generates the typed collection selected by LWC_TEMPLATE.
 *
 * @pre Include the collection's public header and define any required item type first.
 * @note At file scope, define LWC_TEMPLATE as LWC_LINKEDLIST(...), LWC_FORWARDLIST(...), LWC_TREE(...),
 *       LWC_HASHSET(...), LWC_HASHMAP(...), LWC_RBTREE(...), LWC_AVLTREE(...), LWC_HEAP(...),
 *       LWC_QUEUE(...), LWC_STACK(...), LWC_DEQUE(...),
 *       LWC_ARRAYLIST(...), LWC_BITMAP(...) or LWC_MEMPOOL(...)
 *       and include this header once per collection type.
 * @note With LWC_ENABLE_ALLOCATOR, the hash set, hash map, heap, queue, stack,
 *       deque, array list and memory pool also support the _DYNAMIC suffix.
 *       Each inclusion undefines LWC_TEMPLATE and the temporary helpers.
 */

/* Intentionally unguarded so each inclusion can generate a different type. */
#ifndef LWC_TEMPLATE
#error "Define LWC_TEMPLATE as LWC_LINKEDLIST(...), LWC_FORWARDLIST(...), LWC_TREE(...), LWC_HASHSET(...), LWC_HASHMAP(...), LWC_RBTREE(...), LWC_AVLTREE(...), LWC_HEAP(...), LWC_QUEUE(...), LWC_STACK(...), LWC_DEQUE(...), LWC_ARRAYLIST(...), LWC_BITMAP(...) or LWC_MEMPOOL(...) before including <lwc/template.h>"
#else

/* Expand the collection definition before selecting one of its fields. */
#define LWC_TMPL_APPLY(selector, args) selector args
#define LWC_TMPL_HEADER(header, type, item, node, options, dynamic) header
#define LWC_TMPL_TYPE(header, type, item, node, options, dynamic) type
#define LWC_TMPL_ITEM(header, type, item, node, options, dynamic) item
#define LWC_TMPL_NODE(header, type, item, node, options, dynamic) node
#define LWC_TMPL_OPTIONS(header, type, item, node, options, dynamic) options
#define LWC_TMPL_DYNAMIC(header, type, item, node, options, dynamic) dynamic

#define LWC_TYPE LWC_TMPL_APPLY(LWC_TMPL_TYPE, LWC_TEMPLATE)
#define LWC_ITEM_TYPE LWC_TMPL_APPLY(LWC_TMPL_ITEM, LWC_TEMPLATE)
#define LWC_NODE_MEMBER LWC_TMPL_APPLY(LWC_TMPL_NODE, LWC_TEMPLATE)
#define LWC_OPTIONS LWC_TMPL_APPLY(LWC_TMPL_OPTIONS, LWC_TEMPLATE)
#define LWC_DYNAMIC LWC_TMPL_APPLY(LWC_TMPL_DYNAMIC, LWC_TEMPLATE)

/* Accept a non-NULL char* or const char* to preserve the node's const qualification. */
#define LWC_TMPL_ITEM_ADDRESS(node_bytes) ((node_bytes) - offsetof(LWC_ITEM_TYPE, LWC_NODE_MEMBER))

#define LWC_TMPL_CONCAT_IMPL(prefix, suffix) prefix##suffix
#define LWC_TMPL_CONCAT(prefix, suffix) LWC_TMPL_CONCAT_IMPL(prefix, suffix)
#define LWC_NAME(suffix) LWC_TMPL_CONCAT(LWC_TYPE, suffix)

/* A parenthesized argument list calls the probe and puts 1 in the second field. */
#define LWC_TMPL_PROBE(...) , 1
#define LWC_TMPL_SECOND(first, second, ...) second
#define LWC_TMPL_CHECK(...) LWC_TMPL_SECOND(__VA_ARGS__, 0, 0)
#define LWC_TMPL_IS_TUPLE(args) LWC_TMPL_CHECK(LWC_TMPL_APPLY(LWC_TMPL_PROBE, args))

/* Keyed templates check the required operations before expanding the key. */
#define LWC_TMPL_KEY_HASH(type, member, hash, order) hash
#define LWC_TMPL_KEY_ORDER(type, member, hash, order) order
#define LWC_TMPL_HASH_OPS LWC_TMPL_APPLY(LWC_TMPL_KEY_HASH, LWC_OPTIONS)
#define LWC_TMPL_ORDER_OPS LWC_TMPL_APPLY(LWC_TMPL_KEY_ORDER, LWC_OPTIONS)

/* Only a recognized key of the wrong kind can be traced back to its invocation. */
#if defined(__GNUC__) || defined(__clang__)
#define LWC_TMPL_CAN_TRACE_KEY (LWC_TMPL_IS_TUPLE(LWC_TMPL_HASH_OPS) || LWC_TMPL_IS_TUPLE(LWC_TMPL_ORDER_OPS))
#else
#define LWC_TMPL_CAN_TRACE_KEY 0
#endif

#if LWC_TMPL_IS_TUPLE(LWC_TEMPLATE)
/* The selected header clears this flag before including any dependencies.
 * Nested collection headers then provide only their guarded declarations. */
#define LWC_TMPL_GENERATE
#include LWC_TMPL_APPLY(LWC_TMPL_HEADER, LWC_TEMPLATE)
#else
#include "internal/template_error.h"
#endif

#undef LWC_TMPL_CAN_TRACE_KEY
#undef LWC_TMPL_ORDER_OPS
#undef LWC_TMPL_HASH_OPS
#undef LWC_TMPL_KEY_ORDER
#undef LWC_TMPL_KEY_HASH
#undef LWC_TMPL_IS_TUPLE
#undef LWC_TMPL_CHECK
#undef LWC_TMPL_SECOND
#undef LWC_TMPL_PROBE

#undef LWC_NAME
#undef LWC_TMPL_CONCAT
#undef LWC_TMPL_CONCAT_IMPL
#undef LWC_TMPL_ITEM_ADDRESS
#undef LWC_DYNAMIC
#undef LWC_OPTIONS
#undef LWC_NODE_MEMBER
#undef LWC_ITEM_TYPE
#undef LWC_TYPE
#undef LWC_TMPL_DYNAMIC
#undef LWC_TMPL_OPTIONS
#undef LWC_TMPL_NODE
#undef LWC_TMPL_ITEM
#undef LWC_TMPL_TYPE
#undef LWC_TMPL_HEADER
#undef LWC_TMPL_APPLY
#undef LWC_TEMPLATE

#endif
