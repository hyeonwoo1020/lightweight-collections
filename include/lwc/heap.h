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

/** @brief An intrusive binary heap backed by an array of node pointers. */
struct lwc_heap {
	struct lwc_heap_node** nodes; /**< Array of node pointers in heap order. */
	size_t capacity; /**< Maximum number of nodes. */
	size_t count; /**< Number of occupied slots starting at index zero. */
};

/**
 * @brief Zero-initializes a struct lwc_heap.
 * @note Call lwc_heap_init() to supply the node array before use.
 */
#define LWC_HEAP_INITIALIZER { NULL, 0, 0 }

/**
 * @brief Zero-initializes a typed heap.
 * @note Call the generated init function to supply the node array before use.
 */
#define LWC_HEAP_TMPL_INITIALIZER { LWC_HEAP_INITIALIZER }

/** @brief Forward iterator over the occupied slots of a heap. */
struct lwc_heap_iter {
	const struct lwc_heap* heap; /**< Heap being traversed. */
	size_t next; /**< Index of the next node to visit. */
};

/**
 * @brief Compares the priorities of two nodes.
 * @param[in] a First node.
 * @param[in] b Second node.
 * @return A negative value if a precedes b, zero for a tie or a positive
 *         value if b precedes a.
 * @note Compare item keys only. Node indices can change during an operation.
 */
typedef int (*lwc_heap_compare_fn)(const struct lwc_heap_node* a, const struct lwc_heap_node* b);

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initializes an empty heap.
 * @param[out] self Heap to initialize.
 * @param[in] nodes Storage for capacity node pointers.
 * @param[in] capacity Number of slots in the array.
 * @return true on success, false if nodes is NULL or capacity is zero.
 * @note Initialization leaves the array untouched. On failure the heap is
 *       unchanged. Only slots below count contain live entries.
 */
bool lwc_heap_init(struct lwc_heap* self, struct lwc_heap_node** nodes, size_t capacity);

/**
 * @brief Empties the heap.
 * @param[in,out] self Heap to clear.
 * @note Clearing takes O(1) time and leaves old slots and indices untouched.
 *       Reinsert a node before using its index again.
 */
void lwc_heap_clear(struct lwc_heap* self);

/**
 * @brief Inserts a node into the heap.
 * @param[in,out] self Heap to update.
 * @param[out] node Node to insert.
 * @param[in] compare Node comparator for this heap.
 * @return true on success, false if the heap is full.
 * @pre The node must be unlinked.
 * @note On failure both the heap and the node are unchanged.
 */
bool lwc_heap_insert(struct lwc_heap* self, struct lwc_heap_node* node, lwc_heap_compare_fn compare);

/**
 * @brief Gets the top node without removing it.
 * @param[in] self Heap to inspect.
 * @return The top node or NULL if the heap is empty.
 */
struct lwc_heap_node* lwc_heap_get_top(const struct lwc_heap* self);

/**
 * @brief Removes and returns the top node.
 * @param[in,out] self Heap to update.
 * @param[in] compare Node comparator for this heap.
 * @return The removed node or NULL if the heap is empty.
 * @note The removed node's index is set to SIZE_MAX.
 */
struct lwc_heap_node* lwc_heap_pop(struct lwc_heap* self, lwc_heap_compare_fn compare);

/**
 * @brief Removes a specified node from the heap.
 * @param[in,out] self Heap to update.
 * @param[in,out] node Node to unlink.
 * @param[in] compare Node comparator for this heap.
 * @pre The node must belong to this heap.
 * @note The removed node's index is set to SIZE_MAX.
 */
void lwc_heap_remove(struct lwc_heap* self, struct lwc_heap_node* node, lwc_heap_compare_fn compare);

/**
 * @brief Restores heap order after a node's priority changes.
 * @param[in,out] self Heap to update.
 * @param[in,out] node Node whose priority changed.
 * @param[in] compare Node comparator for this heap.
 * @pre The node must belong to this heap. Only its key may have changed.
 * @note Call this immediately after changing the key, before any other heap operation.
 */
void lwc_heap_update(struct lwc_heap* self, struct lwc_heap_node* node, lwc_heap_compare_fn compare);

/**
 * @brief Gets the capacity of the heap.
 * @param[in] self Heap to inspect.
 * @return The number of slots in the array.
 */
size_t lwc_heap_get_capacity(const struct lwc_heap* self);

/**
 * @brief Counts the nodes in the heap.
 * @param[in] self Heap to inspect.
 * @return The number of linked nodes.
 */
size_t lwc_heap_get_count(const struct lwc_heap* self);

/**
 * @brief Checks whether the heap is empty.
 * @param[in] self Heap to inspect.
 * @return true if the heap contains no nodes, false otherwise.
 */
bool lwc_heap_is_empty(const struct lwc_heap* self);

/**
 * @brief Checks whether the heap is full.
 * @param[in] self Heap to inspect.
 * @return true if every slot is occupied, false otherwise.
 */
bool lwc_heap_is_full(const struct lwc_heap* self);

/**
 * @brief Initializes an iterator at the start of the heap array.
 * @param[in] self Heap to traverse.
 * @param[out] iter Iterator to initialize.
 * @note Traversal visits nodes in array order. Use repeated pops for priority order.
 */
void lwc_heap_get_iter(const struct lwc_heap* self, struct lwc_heap_iter* iter);

/**
 * @brief Returns the next node and advances the iterator.
 * @param[in,out] iter Iterator initialized by lwc_heap_get_iter().
 * @return The next node or NULL when exhausted.
 * @note Insertion, removal (even of the current node), clearing the heap
 *       and calling lwc_heap_update() invalidate all iterators.
 */
struct lwc_heap_node* lwc_heap_iter_next(struct lwc_heap_iter* iter);

#ifdef __cplusplus
}
#endif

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
