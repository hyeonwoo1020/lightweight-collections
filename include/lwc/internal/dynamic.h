/* Intentionally unguarded. Generate storage operations for each dynamic type. */
#if !defined(LWC_TMPL_APPLY) || !defined(LWC_ENABLE_ALLOCATOR)
#error "Use a dynamic collection template with LWC_ENABLE_ALLOCATOR enabled"
#else

#include "lwc/allocator.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* The intrusive heap owns only its array of node pointers. */
#ifdef LWC_TMPL_HEAP
#define LWC_TMPL_SLOT_TYPE struct lwc_heap_node*
#define LWC_TMPL_ARRAY heap.nodes
#define LWC_TMPL_CAPACITY heap.capacity
#define LWC_TMPL_COUNT heap.count
#else
#ifdef LWC_TMPL_RANGESET
#define LWC_TMPL_SLOT_TYPE LWC_NAME(_range)
#else
#define LWC_TMPL_SLOT_TYPE LWC_ITEM_TYPE
#endif
#define LWC_TMPL_ARRAY items
#define LWC_TMPL_CAPACITY capacity
#define LWC_TMPL_COUNT count
#endif

#ifdef LWC_TMPL_RANGESET
/**
 * @brief Allocates storage for an empty range set.
 * @param[out] lwc_self Set to initialize.
 * @param[in] lwc_capacity Initial number of range slots.
 * @param[in] lwc_first Smallest allowed integer.
 * @param[in] lwc_last Largest allowed integer.
 * @return true on success, false on reversed bounds, zero capacity, size
 *         overflow or allocation failure.
 * @pre Call fini before reinitializing a set that owns storage.
 * @note Failure preserves the set. Keep the allocator unchanged until fini
 *       and do not make shallow copies of an owning set.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, size_t lwc_capacity,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	LWC_TMPL_SLOT_TYPE* lwc_items;

	if(lwc_first > lwc_last)
		return false;
#else
/**
 * @brief Allocates storage for an empty collection.
 * @param[out] lwc_self Collection to initialize.
 * @param[in] lwc_capacity Number of usable slots.
 * @return true on success, false on zero capacity, size overflow or allocation failure.
 * @pre Call fini before reinitializing a collection that owns storage.
 * @pre The allocator must provide storage aligned for the slot type.
 * @note Failure leaves the collection unchanged. Keep the allocator unchanged
 *       until fini and do not make shallow copies of an owning collection.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, size_t lwc_capacity) {
	LWC_TMPL_SLOT_TYPE* lwc_items;
#endif

	if(lwc_capacity == 0)
		return false;

	if(lwc_capacity > SIZE_MAX / sizeof(*lwc_items))
		return false;

	lwc_items = (LWC_TMPL_SLOT_TYPE*)lwc_get_allocator().allocate(lwc_capacity * sizeof(*lwc_items));
	if(lwc_items == NULL)
		return false;

	lwc_self->LWC_TMPL_ARRAY = lwc_items;
	lwc_self->LWC_TMPL_CAPACITY = lwc_capacity;
	lwc_self->LWC_TMPL_COUNT = 0;
#ifdef LWC_TMPL_CIRCULAR
	lwc_self->head = 0;
#elif defined(LWC_TMPL_RANGESET)
	lwc_self->first = lwc_first;
	lwc_self->last = lwc_last;
#endif
	return true;
}

/* The requested capacity must hold every live entry. Allocate before moving any data. */
static inline bool LWC_NAME(_replace_storage)(LWC_TYPE* lwc_self, size_t lwc_capacity) {
	LWC_TYPE lwc_next;
	size_t lwc_count = lwc_self->LWC_TMPL_COUNT;
#ifdef LWC_TMPL_CIRCULAR
	size_t lwc_first;
#endif

#ifdef LWC_TMPL_RANGESET
	if(!LWC_NAME(_init)(&lwc_next, lwc_capacity, lwc_self->first, lwc_self->last))
		return false;
#else
	if(!LWC_NAME(_init)(&lwc_next, lwc_capacity))
		return false;
#endif

#ifdef LWC_TMPL_CIRCULAR
	/* Copy from the head to the end, then any wrapped entries, starting at slot zero. */
	lwc_first = lwc_self->capacity - lwc_self->head;
	if(lwc_first > lwc_count)
		lwc_first = lwc_count;

	memcpy(lwc_next.items, lwc_self->items + lwc_self->head, lwc_first * sizeof(*lwc_self->items));
	if(lwc_first < lwc_count)
		memcpy(lwc_next.items + lwc_first, lwc_self->items, (lwc_count - lwc_first) * sizeof(*lwc_self->items));

#else
	memcpy(lwc_next.LWC_TMPL_ARRAY, lwc_self->LWC_TMPL_ARRAY, lwc_count * sizeof(*lwc_self->LWC_TMPL_ARRAY));
#endif
	lwc_next.LWC_TMPL_COUNT = lwc_count;
	lwc_get_allocator().deallocate(lwc_self->LWC_TMPL_ARRAY);
	*lwc_self = lwc_next;
	return true;
}

#ifdef LWC_TMPL_RINGBUFFER
/**
 * @brief Changes the capacity while preserving the entries and their order.
 * @param[in,out] lwc_self Collection to resize.
 * @param[in] lwc_capacity New number of usable slots.
 * @return true on success, false for missing storage, zero capacity, capacity
 *         below the entry count, size overflow or allocation failure.
 * @note Failure and equal capacity leave the collection untouched. Changing
 *       capacity copies the live entries in O(n) time and invalidates slot
 *       addresses and iterators. Both arrays coexist during the copy.
 */
static inline bool LWC_NAME(_resize)(LWC_TYPE* lwc_self, size_t lwc_capacity) {
	if(lwc_self->LWC_TMPL_ARRAY == NULL)
		return false;

	if(lwc_capacity < lwc_self->count)
		return false;

	if(lwc_capacity == lwc_self->LWC_TMPL_CAPACITY)
		return true;

	return LWC_NAME(_replace_storage)(lwc_self, lwc_capacity);
}
#else
/* Check both doubling here and the byte size in init before adding a slot. */
static inline bool LWC_NAME(_ensure_space)(LWC_TYPE* lwc_self) {
	size_t lwc_capacity = lwc_self->LWC_TMPL_CAPACITY;

	if(lwc_self->LWC_TMPL_COUNT < lwc_capacity)
		return true;

	if(lwc_capacity > SIZE_MAX / 2)
		return false;

	return LWC_NAME(_replace_storage)(lwc_self, lwc_capacity * 2);
}
#endif

/**
 * @brief Releases the owned array and resets the collection to its initial state.
 * @param[in,out] lwc_self Collection to finalize.
 * @pre The collection is initialized, zero-initialized or already finalized.
 * @note The caller retains ownership of the collection object and any objects
 *       referenced by the entries. Call init before using the collection again.
 */
static inline void LWC_NAME(_fini)(LWC_TYPE* lwc_self) {
	if(lwc_self->LWC_TMPL_ARRAY != NULL)
		lwc_get_allocator().deallocate(lwc_self->LWC_TMPL_ARRAY);

	lwc_self->LWC_TMPL_ARRAY = NULL;
	lwc_self->LWC_TMPL_CAPACITY = 0;
	lwc_self->LWC_TMPL_COUNT = 0;
#ifdef LWC_TMPL_CIRCULAR
	lwc_self->head = 0;
#elif defined(LWC_TMPL_RANGESET)
	lwc_self->first = 0;
	lwc_self->last = 0;
#endif
}

#undef LWC_TMPL_COUNT
#undef LWC_TMPL_CAPACITY
#undef LWC_TMPL_ARRAY
#undef LWC_TMPL_SLOT_TYPE

#endif
