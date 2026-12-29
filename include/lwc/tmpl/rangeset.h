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

/* The options field selects the backing storage for this instantiation. */
#define LWC_TMPL_RANGESET_BITMAP (LWC_OPTIONS == 1)

#if !LWC_TMPL_RANGESET_BITMAP
static inline bool LWC_NAME(_bitmap_bit)(const uint32_t* lwc_bitmap, size_t lwc_bit) {
	return (lwc_bitmap[lwc_bit / 32] & (UINT32_C(1) << (lwc_bit % 32))) != 0;
}

/* The strict comparison keeps the addition safe at the integer maximum. */
static inline bool LWC_NAME(_has_gap)(LWC_ITEM_TYPE lwc_left, LWC_ITEM_TYPE lwc_right) {
	return lwc_left < lwc_right && lwc_left + 1 < lwc_right;
}
#endif

#if LWC_TMPL_RANGESET_BITMAP
#include "../internal/rangeset_bitmap.h"
#elif LWC_OPTIONS == 2 || LWC_OPTIONS == 3
#include "../internal/rangeset_tree.h"
#else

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
		if(lwc_self->items[lwc_mid].last < lwc_value) {
			lwc_low = lwc_mid + 1;
		} else {
			lwc_high = lwc_mid;
		}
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

static inline const LWC_NAME(_range)* LWC_NAME(_lookup)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value) {
	size_t lwc_index = LWC_NAME(_lower_bound)(lwc_self, lwc_value);

	if(lwc_index == lwc_self->count)
		return NULL;

	return &lwc_self->items[lwc_index];
}

static inline bool LWC_NAME(_add_interval)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	size_t lwc_begin;
	size_t lwc_end;

	/* The preceding range ends strictly below first, so adding one is safe. */
	lwc_begin = LWC_NAME(_lower_bound)(lwc_self, lwc_first);
	if(lwc_begin > 0 && lwc_self->items[lwc_begin - 1].last + 1 == lwc_first)
		lwc_begin--;

	lwc_end = lwc_begin;
	while(lwc_end < lwc_self->count) {
		if(LWC_NAME(_has_gap)(lwc_last, lwc_self->items[lwc_end].first))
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

/* Merge runs that touch existing ranges and count the separate runs as we go.
 * Advancing value one bit at a time avoids signed overflow at either bound. */
static inline size_t LWC_NAME(_merge_bitmap)(LWC_TYPE* lwc_self, const uint32_t* lwc_bitmap,
		size_t lwc_capacity, LWC_ITEM_TYPE* lwc_value) {
	size_t lwc_read = LWC_NAME(_lower_bound)(lwc_self, *lwc_value);
	size_t lwc_write;
	size_t lwc_extra = 0;
	size_t lwc_bit;
	LWC_ITEM_TYPE lwc_first;

	/* The range just before bit zero may be adjacent to it. */
	if(lwc_read > 0)
		lwc_read--;

	lwc_write = lwc_read;
	for(lwc_bit = 0; lwc_bit < lwc_capacity; lwc_bit++) {
		if(lwc_bit > 0)
			(*lwc_value)++;

		if(!LWC_NAME(_bitmap_bit)(lwc_bitmap, lwc_bit))
			continue;

		lwc_first = *lwc_value;
		while(lwc_bit + 1 < lwc_capacity && LWC_NAME(_bitmap_bit)(lwc_bitmap, lwc_bit + 1)) {
			lwc_bit++;
			(*lwc_value)++;
		}

		while(lwc_read < lwc_self->count && LWC_NAME(_has_gap)(lwc_self->items[lwc_read].last, lwc_first)) {
			lwc_self->items[lwc_write] = lwc_self->items[lwc_read];
			lwc_write++;
			lwc_read++;
		}

		if(lwc_read == lwc_self->count || LWC_NAME(_has_gap)(*lwc_value, lwc_self->items[lwc_read].first)) {
			lwc_extra++;
			continue;
		}

		/* Keep the rightmost touched slot open for the next run. */
		if(lwc_self->items[lwc_read].first < lwc_first)
			lwc_first = lwc_self->items[lwc_read].first;

		while(lwc_read + 1 < lwc_self->count &&
				!LWC_NAME(_has_gap)(*lwc_value, lwc_self->items[lwc_read + 1].first)) {
			lwc_read++;
		}

		lwc_self->items[lwc_read].first = lwc_first;
		if(lwc_self->items[lwc_read].last < *lwc_value)
			lwc_self->items[lwc_read].last = *lwc_value;
	}

	LWC_NAME(_erase_slots)(lwc_self, lwc_write, lwc_read);
	return lwc_self->count + lwc_extra;
}

/* Fill from the back so a new range never overwrites an unread slot.
 * Each bitmap run is now either fully covered or entirely separate. */
static inline void LWC_NAME(_fill_bitmap_runs)(LWC_TYPE* lwc_self, const uint32_t* lwc_bitmap,
		size_t lwc_capacity, LWC_ITEM_TYPE lwc_value, size_t lwc_required) {
	size_t lwc_read = lwc_self->count;
	size_t lwc_limit = lwc_required < lwc_self->capacity ? lwc_required : lwc_self->capacity;
	size_t lwc_write = lwc_limit;
	size_t lwc_skip = lwc_required - lwc_limit;
	size_t lwc_bit = lwc_capacity;
	LWC_ITEM_TYPE lwc_last;

	while(lwc_write > lwc_read) {
		lwc_bit--;
		if(lwc_bit < lwc_capacity - 1)
			lwc_value--;

		if(!LWC_NAME(_bitmap_bit)(lwc_bitmap, lwc_bit))
			continue;

		lwc_last = lwc_value;
		while(lwc_bit > 0 && LWC_NAME(_bitmap_bit)(lwc_bitmap, lwc_bit - 1)) {
			lwc_bit--;
			lwc_value--;
		}

		while(lwc_read > 0 && lwc_self->items[lwc_read - 1].first > lwc_last) {
			lwc_self->items[--lwc_write] = lwc_self->items[--lwc_read];
		}

		if(lwc_read > 0 && lwc_self->items[lwc_read - 1].last >= lwc_value)
			continue;

		/* Skip the highest separate runs first when not all of them fit. */
		if(lwc_skip > 0) {
			lwc_skip--;
			continue;
		}

		lwc_write--;
		lwc_self->items[lwc_write].first = lwc_value;
		lwc_self->items[lwc_write].last = lwc_last;
	}

	lwc_self->count = lwc_limit;
}

static inline bool LWC_NAME(_add_bitmap)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_start,
		const uint32_t* lwc_bitmap, size_t lwc_capacity) {
	LWC_ITEM_TYPE lwc_value = lwc_start;
	size_t lwc_required;
#if LWC_DYNAMIC
	size_t lwc_next;
#endif

	lwc_required = LWC_NAME(_merge_bitmap)(lwc_self, lwc_bitmap, lwc_capacity, &lwc_value);
#if LWC_DYNAMIC
	if(lwc_required > lwc_self->capacity) {
		/* Each allocated slot contains at least two bytes, so doubling fits in size_t. */
		lwc_next = lwc_self->capacity * 2;
		if(lwc_next < lwc_required)
			lwc_next = lwc_required;

		/* On failure the fill pass uses the original capacity. */
		(void)LWC_NAME(_replace_storage)(lwc_self, lwc_next);
	}
#endif

	LWC_NAME(_fill_bitmap_runs)(lwc_self, lwc_bitmap, lwc_capacity, lwc_value, lwc_required);
	return lwc_self->count == lwc_required;
}

static inline bool LWC_NAME(_erase_interval)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	size_t lwc_begin;
	size_t lwc_end;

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

/* Reject invalid updates before touching any backing storage. */
static inline bool LWC_NAME(_in_bounds)(const LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
#if LWC_TMPL_RANGESET_BITMAP
	if(lwc_self->words == NULL)
		return false;

#endif
	if(lwc_first > lwc_last)
		return false;

	if(lwc_first < lwc_self->first)
		return false;

	if(lwc_last > lwc_self->last)
		return false;

	return true;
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
	if(!LWC_NAME(_in_bounds)(lwc_self, lwc_first, lwc_last))
		return false;

	return LWC_NAME(_add_interval)(lwc_self, lwc_first, lwc_last);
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
 * @brief Inserts the integers selected by a bitmap.
 * @param[in,out] lwc_self Set to update.
 * @param[in] lwc_start Integer corresponding to bit zero.
 * @param[in] lwc_bitmap Array of 32-bit words, least significant bit first.
 * @param[in] lwc_capacity Number of valid bits.
 * @return true if all selected integers are present after a valid insertion,
 *         false for invalid input or insufficient storage.
 * @pre Supply at least ceil(lwc_capacity / 32) words separate from the set
 *      and its storage. Keep them unchanged during the call.
 * @note Bit i selects start + i. Zero bits and unused high bits are ignored.
 *       A NULL bitmap, zero bits or an out-of-bounds interval leaves the set unchanged.
 * @note Runs that touch existing ranges merge first. If storage runs out, including
 *       when growth fails, the set retains these merges and as many separate runs
 *       as fit in ascending order. A partial insertion invalidates iterators.
 */
static inline bool LWC_NAME(_insert_bitmap)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_start,
		const uint32_t* lwc_bitmap, size_t lwc_capacity) {
#if LWC_OPTIONS == 0
	if(lwc_self->capacity == 0)
		return false;

#endif
	if(lwc_bitmap == NULL)
		return false;

	if(lwc_capacity == 0)
		return false;

	if(!LWC_NAME(_in_bounds)(lwc_self, lwc_start, lwc_start))
		return false;

	/* Unsigned subtraction also gives the exact distance across signed zero. */
	if(lwc_capacity - 1 > (uintmax_t)lwc_self->last - (uintmax_t)lwc_start)
		return false;

	return LWC_NAME(_add_bitmap)(lwc_self, lwc_start, lwc_bitmap, lwc_capacity);
}

/**
 * @brief Removes all integers in a closed interval.
 * @param[in,out] lwc_self Set to update.
 * @param[in] lwc_first First integer to remove.
 * @param[in] lwc_last Last integer to remove.
 * @return true on success, including when no integers in the interval are present.
 * @note A split needs one extra array slot or tree node. Reversed or out-of-bounds
 *       intervals and insufficient storage return false without changes.
 */
static inline bool LWC_NAME(_remove_range)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	if(!LWC_NAME(_in_bounds)(lwc_self, lwc_first, lwc_last))
		return false;

	return LWC_NAME(_erase_interval)(lwc_self, lwc_first, lwc_last);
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
#if !LWC_TMPL_RANGESET_BITMAP
	const LWC_NAME(_range)* lwc_range;
#endif

	if(!LWC_NAME(_in_bounds)(lwc_self, lwc_first, lwc_last))
		return false;

#if LWC_TMPL_RANGESET_BITMAP
	return LWC_NAME(_test_bits)(lwc_self, lwc_first, lwc_last, true);
#else
	lwc_range = LWC_NAME(_lookup)(lwc_self, lwc_first);
	return lwc_range != NULL && lwc_range->first <= lwc_first && lwc_range->last >= lwc_last;
#endif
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
#if LWC_TMPL_RANGESET_BITMAP
	if(lwc_first < lwc_self->first)
		lwc_first = lwc_self->first;

	if(lwc_last > lwc_self->last)
		lwc_last = lwc_self->last;

	if(!LWC_NAME(_in_bounds)(lwc_self, lwc_first, lwc_last))
		return false;

	return LWC_NAME(_test_bits)(lwc_self, lwc_first, lwc_last, false);
#else
	const LWC_NAME(_range)* lwc_range;

	if(lwc_first > lwc_last)
		return false;

	lwc_range = LWC_NAME(_lookup)(lwc_self, lwc_first);
	return lwc_range != NULL && lwc_range->first <= lwc_last;
#endif
}

/**
 * @brief Copies the maximal range containing an integer.
 * @param[in] lwc_self Set to inspect.
 * @param[in] lwc_value Integer to locate.
 * @param[out] lwc_out Destination for the range.
 * @return true on success, false if the integer is absent or lwc_out is NULL.
 * @pre Use an output variable separate from the set and its storage.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_find)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value,
		LWC_NAME(_range)* lwc_out) {
#if !LWC_TMPL_RANGESET_BITMAP
	const LWC_NAME(_range)* lwc_range;
#endif

	if(lwc_out == NULL)
		return false;

#if LWC_TMPL_RANGESET_BITMAP
	if(!LWC_NAME(_contains)(lwc_self, lwc_value))
		return false;

	LWC_NAME(_locate_run)(lwc_self, lwc_value, lwc_out);
#else
	lwc_range = LWC_NAME(_lookup)(lwc_self, lwc_value);
	if(lwc_range == NULL)
		return false;

	if(lwc_range->first > lwc_value)
		return false;

	*lwc_out = *lwc_range;
#endif
	return true;
}

#undef LWC_TMPL_RANGESET_BITMAP
#endif
