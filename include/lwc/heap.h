/**
 * @file
 * @brief Intrusive binary heap with fixed or automatically growing storage.
 *
 * @note The caller owns the items and supplies the pointer array for LWC_HEAP.
 *       Keep their addresses stable while in use. Use a separate node for each heap
 *       an item belongs to at the same time.
 * @note The first node in comparison order is at the top. Equal priorities
 *       are allowed and may be returned in any order. Use the same ordering
 *       for every operation on a heap.
 * @note Insertion, removal, popping and priority updates take O(log n) time
 *       for constant-time comparisons, except when a dynamic heap grows in O(n).
 *       Only node pointers move, preserving item addresses.
 */
#ifndef LWC_HEAP_H
#define LWC_HEAP_H

#include "lwc/foreach.h"
#include "lwc/key.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief A node embedded in an item to track its position in a heap. */
struct lwc_heap_node {
	size_t index; /**< Zero-based array index while linked. */
};

/**
 * @brief Zero-initializes a typed heap.
 * @note Call the generated init function to supply the node array before use.
 */
#define LWC_HEAP_TMPL_INITIALIZER { NULL, 0, 0 }

/**
 * @brief Configures a typed binary heap for lwc/template.h.
 * @param heap_type Name of the heap type and prefix for its functions.
 * @param item_type Complete type of the items in the heap.
 * @param node_member Name of the embedded struct lwc_heap_node.
 * @param key Built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM matching the key member.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per heap type.
 * @code{.c}
 * #include <lwc/heap.h>
 *
 * struct item {
 *     unsigned int key;
 *     struct lwc_heap_node node;
 * };
 *
 * #define LWC_TEMPLATE LWC_HEAP(item_heap, struct item, node, LWC_KEY_UINT_ASC(key))
 * #include <lwc/template.h>
 * @endcode
 * @note item_heap_init takes a heap, an array of node pointers and its capacity.
 *       Built-in keys with no suffix or _ASC produce a min-heap.
 *       Use _DESC for a max-heap, e.g. LWC_KEY_UINT_DESC(key).
 * @note item_heap_insert accepts an unlinked item and returns false if full.
 *       item_heap_get_top and item_heap_pop return an item pointer or NULL.
 *       Pass a linked item to item_heap_remove or item_heap_update. Call
 *       item_heap_update immediately after changing that item's priority.
 * @note Removal and popping set the removed node's index to SIZE_MAX.
 *       Clearing resets only the count, leaving old slots and indices untouched.
 * @note LWC_FOREACH visits items in array order. Insertion, removal, clear
 *       and priority updates invalidate iterators.
 */
#define LWC_HEAP(heap_type, item_type, node_member, key) \
	("lwc/tmpl/heap.h", heap_type, item_type, node_member, key, 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a binary heap that owns its node pointer array.
 * @param heap_type Name of the heap type and prefix for its functions.
 * @param item_type Complete type of the items in the heap.
 * @param node_member Name of the embedded struct lwc_heap_node.
 * @param key Built-in key, LWC_KEY_ORDERED or LWC_KEY_CUSTOM matching the key member.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, capacity) for the initial allocation and fini(self) to release it.
 *       Insertion doubles a full array or returns false on overflow or allocation failure.
 *       Growth invalidates iterators and slot addresses. Removal and clear keep the capacity.
 */
#define LWC_HEAP_DYNAMIC(heap_type, item_type, node_member, key) \
	("lwc/tmpl/heap.h", heap_type, item_type, node_member, key, 1)
#endif

#endif /* LWC_HEAP_H */
