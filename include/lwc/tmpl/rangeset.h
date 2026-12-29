/**
 * @file
 * @brief Generates a typed range set for lwc/template.h.
 */
#include "lwc/rangeset.h"

#include <string.h>

#ifndef LWC_TMPL_APPLY
#error "Define LWC_TEMPLATE and include <lwc/template.h> instead"
#else

/* Require integer endpoints in C99, including when the type is a typedef. */
typedef char LWC_NAME(_integer_check)[sizeof(~(LWC_ITEM_TYPE)0)];

/** @brief A nonempty closed interval. */
typedef struct LWC_NAME(_range) {
	LWC_ITEM_TYPE first; /**< Smallest included integer. */
	LWC_ITEM_TYPE last; /**< Largest included integer. */
} LWC_NAME(_range);

/** @brief A bounded set of integers stored in ascending, nonadjacent ranges. */
typedef struct LWC_TYPE {
	LWC_NAME(_range)* items; /**< Array of ranges. */
	size_t capacity; /**< Total number of range slots. */
	size_t count; /**< Number of occupied range slots. */
	LWC_ITEM_TYPE first; /**< Smallest allowed integer. */
	LWC_ITEM_TYPE last; /**< Largest allowed integer. */
} LWC_TYPE;

/** @brief Iterator over ranges in ascending order. */
typedef struct LWC_NAME(_iter) {
	const LWC_TYPE* self; /**< Set being traversed. */
	size_t next; /**< Index of the next range. */
} LWC_NAME(_iter);

#if LWC_DYNAMIC
#define LWC_TMPL_RANGESET
#include "../internal/dynamic.h"
#undef LWC_TMPL_RANGESET
#else
/**
 * @brief Initializes an empty range set.
 * @param[out] lwc_self Set to initialize.
 * @param[in] lwc_items Caller-owned storage for the ranges.
 * @param[in] lwc_capacity Number of usable range slots.
 * @param[in] lwc_first Smallest allowed integer.
 * @param[in] lwc_last Largest allowed integer.
 * @return true on success, false on NULL storage, zero capacity or reversed bounds.
 * @note Failure preserves the set. Initialization leaves the array untouched.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_NAME(_range)* lwc_items,
		size_t lwc_capacity, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	if(lwc_items == NULL)
		return false;

	if(lwc_capacity == 0)
		return false;

	if(lwc_first > lwc_last)
		return false;

	lwc_self->items = lwc_items;
	lwc_self->capacity = lwc_capacity;
	lwc_self->count = 0;
	lwc_self->first = lwc_first;
	lwc_self->last = lwc_last;
	return true;
}
#endif

/**
 * @brief Removes all ranges.
 * @param[in,out] lwc_self Set to clear.
 * @note Preserves the storage and the configured bounds.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_self->count = 0;
}

/**
 * @brief Gets the current storage capacity.
 * @param[in] lwc_self Set to inspect.
 * @return The total number of range slots.
 */
static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}

/**
 * @brief Checks whether the set covers its entire configured interval.
 * @param[in] lwc_self Set to inspect.
 * @return true if every integer from first through last is present.
 */
static inline bool LWC_NAME(_is_complete)(const LWC_TYPE* lwc_self) {
	return lwc_self->count == 1 && lwc_self->items[0].first == lwc_self->first
			&& lwc_self->items[0].last == lwc_self->last;
}

/* The first range ending at or after value, or count if none exists. */
static inline size_t LWC_NAME(_lower_bound)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value) {
	size_t lwc_low = 0;
	size_t lwc_high = lwc_self->count;
	size_t lwc_mid;

	while(lwc_low < lwc_high) {
		lwc_mid = lwc_low + (lwc_high - lwc_low) / 2;
		if(lwc_self->items[lwc_mid].last < lwc_value)
			lwc_low = lwc_mid + 1;
		else
			lwc_high = lwc_mid;
	}

	return lwc_low;
}

/* Reserve space before changing any range, including on a split. */
static inline bool LWC_NAME(_insert_slot)(LWC_TYPE* lwc_self, size_t lwc_index,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
#if LWC_DYNAMIC
	if(!LWC_NAME(_ensure_space)(lwc_self))
		return false;
#else
	if(lwc_self->count == lwc_self->capacity)
		return false;
#endif

	if(lwc_index < lwc_self->count) {
		memmove(&lwc_self->items[lwc_index + 1], &lwc_self->items[lwc_index],
				(lwc_self->count - lwc_index) * sizeof(*lwc_self->items));
	}

	lwc_self->items[lwc_index].first = lwc_first;
	lwc_self->items[lwc_index].last = lwc_last;
	lwc_self->count++;
	return true;
}

/* Discard slots [begin, end) and shift the remaining suffix once. */
static inline void LWC_NAME(_erase_slots)(LWC_TYPE* lwc_self, size_t lwc_begin, size_t lwc_end) {
	if(lwc_begin == lwc_end)
		return;

	if(lwc_end < lwc_self->count) {
		memmove(&lwc_self->items[lwc_begin], &lwc_self->items[lwc_end],
				(lwc_self->count - lwc_end) * sizeof(*lwc_self->items));
	}

	lwc_self->count -= lwc_end - lwc_begin;
}

/**
 * @brief Inserts all integers in a closed interval.
 * @param[in,out] lwc_self Set to update.
 * @param[in] lwc_first First integer to insert.
 * @param[in] lwc_last Last integer to insert.
 * @return true on success, including when the entire interval is already present.
 * @note Merges adjacent and overlapping ranges. Reversed or out-of-bounds
 *       intervals and insufficient storage return false without changes.
 */
static inline bool LWC_NAME(_insert_range)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	size_t lwc_begin;
	size_t lwc_end;

	if(lwc_first > lwc_last)
		return false;

	if(lwc_first < lwc_self->first)
		return false;

	if(lwc_last > lwc_self->last)
		return false;

	/* The preceding range ends strictly below first, so adding one is safe. */
	lwc_begin = LWC_NAME(_lower_bound)(lwc_self, lwc_first);
	if(lwc_begin > 0 && lwc_self->items[lwc_begin - 1].last + 1 == lwc_first)
		lwc_begin--;

	lwc_end = lwc_begin;
	while(lwc_end < lwc_self->count) {
		/* Only add one when a larger representable endpoint exists. */
		if(lwc_last < lwc_self->items[lwc_end].first && lwc_last + 1 < lwc_self->items[lwc_end].first)
			break;

		lwc_end++;
	}

	if(lwc_begin == lwc_end)
		return LWC_NAME(_insert_slot)(lwc_self, lwc_begin, lwc_first, lwc_last);

	if(lwc_first < lwc_self->items[lwc_begin].first)
		lwc_self->items[lwc_begin].first = lwc_first;

	if(lwc_last < lwc_self->items[lwc_end - 1].last)
		lwc_last = lwc_self->items[lwc_end - 1].last;

	lwc_self->items[lwc_begin].last = lwc_last;
	LWC_NAME(_erase_slots)(lwc_self, lwc_begin + 1, lwc_end);
	return true;
}

/**
 * @brief Inserts one integer.
 * @param[in,out] lwc_self Set to update.
 * @param[in] lwc_value Integer to insert.
 * @return true if already present or inserted, false on invalid input or insufficient storage.
 */
static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value) {
	return LWC_NAME(_insert_range)(lwc_self, lwc_value, lwc_value);
}

/**
 * @brief Removes all integers in a closed interval.
 * @param[in,out] lwc_self Set to update.
 * @param[in] lwc_first First integer to remove.
 * @param[in] lwc_last Last integer to remove.
 * @return true on success, including when no integers in the interval are present.
 * @note A split needs one extra slot. Reversed or out-of-bounds intervals
 *       and insufficient storage return false without changes.
 */
static inline bool LWC_NAME(_remove_range)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	size_t lwc_begin;
	size_t lwc_end;

	if(lwc_first > lwc_last)
		return false;

	if(lwc_first < lwc_self->first)
		return false;

	if(lwc_last > lwc_self->last)
		return false;

	lwc_begin = LWC_NAME(_lower_bound)(lwc_self, lwc_first);
	if(lwc_begin < lwc_self->count && lwc_self->items[lwc_begin].first < lwc_first) {
		/* Preserve the right fragment before shortening the left one. */
		if(lwc_self->items[lwc_begin].last > lwc_last) {
			if(!LWC_NAME(_insert_slot)(lwc_self, lwc_begin + 1,
					(LWC_ITEM_TYPE)(lwc_last + 1), lwc_self->items[lwc_begin].last))
				return false;
		}

		lwc_self->items[lwc_begin].last = (LWC_ITEM_TYPE)(lwc_first - 1);
		lwc_begin++;
	}

	lwc_end = lwc_begin;
	while(lwc_end < lwc_self->count && lwc_self->items[lwc_end].last <= lwc_last) {
		lwc_end++;
	}

	if(lwc_end < lwc_self->count && lwc_self->items[lwc_end].first <= lwc_last)
		lwc_self->items[lwc_end].first = (LWC_ITEM_TYPE)(lwc_last + 1);

	LWC_NAME(_erase_slots)(lwc_self, lwc_begin, lwc_end);
	return true;
}

/**
 * @brief Removes one integer.
 * @param[in,out] lwc_self Set to update.
 * @param[in] lwc_value Integer to remove.
 * @return true if absent or removed, false on invalid input or insufficient storage for a split.
 */
static inline bool LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value) {
	return LWC_NAME(_remove_range)(lwc_self, lwc_value, lwc_value);
}

/**
 * @brief Checks whether the set contains an entire closed interval.
 * @param[in] lwc_self Set to inspect.
 * @param[in] lwc_first First integer to check.
 * @param[in] lwc_last Last integer to check.
 * @return true if the interval is ordered and every integer in it is present.
 */
static inline bool LWC_NAME(_contains_range)(const LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	size_t lwc_index;

	if(lwc_first > lwc_last)
		return false;

	lwc_index = LWC_NAME(_lower_bound)(lwc_self, lwc_first);
	return lwc_index < lwc_self->count && lwc_self->items[lwc_index].first <= lwc_first
			&& lwc_self->items[lwc_index].last >= lwc_last;
}

/**
 * @brief Checks whether the set contains one integer.
 * @param[in] lwc_self Set to inspect.
 * @param[in] lwc_value Integer to check.
 * @return true if the integer is present.
 */
static inline bool LWC_NAME(_contains)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value) {
	return LWC_NAME(_contains_range)(lwc_self, lwc_value, lwc_value);
}

/**
 * @brief Checks for overlap with a closed interval.
 * @param[in] lwc_self Set to inspect.
 * @param[in] lwc_first First integer to check.
 * @param[in] lwc_last Last integer to check.
 * @return true if the interval is ordered and at least one integer in it is present.
 * @note The query may extend beyond the configured bounds.
 */
static inline bool LWC_NAME(_intersects)(const LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	size_t lwc_index;

	if(lwc_first > lwc_last)
		return false;

	lwc_index = LWC_NAME(_lower_bound)(lwc_self, lwc_first);
	return lwc_index < lwc_self->count && lwc_self->items[lwc_index].first <= lwc_last;
}

/**
 * @brief Copies the maximal range containing an integer.
 * @param[in] lwc_self Set to inspect.
 * @param[in] lwc_value Integer to locate.
 * @param[out] lwc_out Destination for the range.
 * @return true on success, false if the integer is absent or lwc_out is NULL.
 * @pre Use an output variable separate from the storage array.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_find)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value,
		LWC_NAME(_range)* lwc_out) {
	size_t lwc_index;

	if(lwc_out == NULL)
		return false;

	lwc_index = LWC_NAME(_lower_bound)(lwc_self, lwc_value);
	if(lwc_index == lwc_self->count)
		return false;

	if(lwc_self->items[lwc_index].first > lwc_value)
		return false;

	*lwc_out = lwc_self->items[lwc_index];
	return true;
}

/**
 * @brief Initializes an iterator over the stored ranges.
 * @param[in] lwc_self Set to traverse.
 * @param[out] lwc_iter Iterator to initialize.
 */
static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_iter->self = lwc_self;
	lwc_iter->next = 0;
}

/**
 * @brief Returns the next range and advances the iterator.
 * @param[in,out] lwc_iter Iterator initialized by the generated get_iter function.
 * @return A read-only range pointer or NULL when exhausted.
 * @note Changes to the set invalidate iterators and range pointers.
 */
static inline const LWC_NAME(_range)* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	if(lwc_iter->next == lwc_iter->self->count)
		return NULL;

	return &lwc_iter->self->items[lwc_iter->next++];
}

#endif
