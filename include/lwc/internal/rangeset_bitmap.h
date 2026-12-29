/* Intentionally unguarded. Generate one bitmap-backed range set per inclusion. */
#ifndef LWC_TMPL_APPLY
#error "Use a bitmap range set template with <lwc/template.h>"
#else

#if LWC_DYNAMIC
#include "lwc/allocator.h"
#endif

#include <string.h>

/** @brief A bounded integer set with one bit per allowed integer. */
typedef struct LWC_TYPE {
	uint32_t* words; /**< Bit zero represents the lower bound. */
	size_t word_count; /**< Number of words used by the configured interval. */
	size_t full_words; /**< Words with every valid bit set. */
	LWC_ITEM_TYPE first; /**< Smallest allowed integer. */
	LWC_ITEM_TYPE last; /**< Largest allowed integer. */
} LWC_TYPE;

/** @brief Iterator with its own storage for the current range. */
typedef struct LWC_NAME(_iter) {
	const LWC_TYPE* self; /**< Set being traversed, or NULL after exhaustion. */
	uintmax_t next; /**< First bit to inspect on the next call. */
	LWC_NAME(_range) range; /**< Current run of set bits. */
} LWC_NAME(_iter);

/**
 * @brief Clears all bits and preserves the configured bounds.
 * @param[in,out] lwc_self Set to clear.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	memset(lwc_self->words, 0, lwc_self->word_count * sizeof(*lwc_self->words));
	lwc_self->full_words = 0;
}

#if LWC_DYNAMIC
/**
 * @brief Allocates an empty bitmap covering the configured interval.
 * @param[out] lwc_self Set to initialize.
 * @param[in] lwc_first Smallest allowed integer.
 * @param[in] lwc_last Largest allowed integer.
 * @return true on success, false on reversed bounds, size overflow or allocation failure.
 * @pre Call fini before reinitializing a set that owns storage.
 * @note Keep the allocator unchanged until fini.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	uint32_t* lwc_words;
#else
/**
 * @brief Initializes an empty bitmap in caller-owned storage.
 * @param[out] lwc_self Set to initialize.
 * @param[out] lwc_words Array of 32-bit words.
 * @param[in] lwc_word_count Number of words supplied.
 * @param[in] lwc_first Smallest allowed integer.
 * @param[in] lwc_last Largest allowed integer.
 * @return true on success, false on invalid bounds, NULL storage or too few words.
 * @pre Keep the word array exclusively available to the set during use.
 * @note Only words covering the interval are cleared.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, uint32_t* lwc_words,
		size_t lwc_word_count, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
#endif
	uintmax_t lwc_required;

	if(lwc_first > lwc_last)
		return false;

	/* The inclusive length can overflow even uintmax_t. Divide the distance first. */
	lwc_required = ((uintmax_t)lwc_last - (uintmax_t)lwc_first) / 32 + 1;
#if SIZE_MAX < UINTMAX_MAX
	if(lwc_required > SIZE_MAX / sizeof(*lwc_words))
		return false;

#endif
#if LWC_DYNAMIC
	lwc_words = (uint32_t*)lwc_get_allocator().allocate((size_t)lwc_required * sizeof(*lwc_words));
#else
	if(lwc_word_count < lwc_required)
		return false;

#endif
	if(lwc_words == NULL)
		return false;

	lwc_self->words = lwc_words;
	lwc_self->word_count = (size_t)lwc_required;
	lwc_self->first = lwc_first;
	lwc_self->last = lwc_last;
	LWC_NAME(_clear)(lwc_self);
	return true;
}

#if LWC_DYNAMIC
/**
 * @brief Releases the owned bitmap and resets the set.
 * @param[in,out] lwc_self Set to finalize.
 * @pre The set is initialized, zero-initialized or already finalized.
 */
static inline void LWC_NAME(_fini)(LWC_TYPE* lwc_self) {
	if(lwc_self->words != NULL)
		lwc_get_allocator().deallocate(lwc_self->words);

	lwc_self->words = NULL;
	lwc_self->word_count = 0;
	lwc_self->full_words = 0;
	lwc_self->first = 0;
	lwc_self->last = 0;
}
#endif

/**
 * @brief Checks whether the set covers its entire configured interval.
 * @param[in] lwc_self Set to inspect.
 * @return true if every allowed integer is present.
 */
static inline bool LWC_NAME(_is_complete)(const LWC_TYPE* lwc_self) {
	return lwc_self->word_count > 0 && lwc_self->full_words == lwc_self->word_count;
}

static inline uintmax_t LWC_NAME(_offset)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value) {
	return (uintmax_t)lwc_value - (uintmax_t)lwc_self->first;
}

/* Both halves fit even when the full offset exceeds the signed endpoint maximum. */
static inline LWC_ITEM_TYPE LWC_NAME(_value)(const LWC_TYPE* lwc_self, uintmax_t lwc_offset) {
	LWC_ITEM_TYPE lwc_half = (LWC_ITEM_TYPE)(lwc_offset / 2);

	return (LWC_ITEM_TYPE)(lwc_self->first + lwc_half + lwc_half + (LWC_ITEM_TYPE)(lwc_offset % 2));
}

/* Low bits through the given inclusive endpoint. */
static inline uint32_t LWC_NAME(_low_mask)(uintmax_t lwc_end) {
	return UINT32_MAX >> (31 - lwc_end % 32);
}

/* Count transitions only, so repeated writes leave the coverage check exact. */
static inline void LWC_NAME(_write_word)(LWC_TYPE* lwc_self, size_t lwc_index, uint32_t lwc_word) {
	uint32_t lwc_full = UINT32_MAX;

	if(lwc_index == lwc_self->word_count - 1)
		lwc_full = LWC_NAME(_low_mask)(LWC_NAME(_offset)(lwc_self, lwc_self->last));

	if(lwc_self->words[lwc_index] == lwc_full)
		lwc_self->full_words--;

	lwc_self->words[lwc_index] = lwc_word;
	if(lwc_word == lwc_full)
		lwc_self->full_words++;
}

/* Bound the first and last words, leaving interior words unmasked. */
static inline uint32_t LWC_NAME(_word_mask)(size_t lwc_index, uintmax_t lwc_begin, uintmax_t lwc_end) {
	uint32_t lwc_mask = UINT32_MAX;

	if(lwc_index == lwc_begin / 32)
		lwc_mask <<= lwc_begin % 32;

	if(lwc_index == lwc_end / 32)
		lwc_mask &= LWC_NAME(_low_mask)(lwc_end);

	return lwc_mask;
}

static inline void LWC_NAME(_update_bits)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_first,
		LWC_ITEM_TYPE lwc_last, bool lwc_set) {
	uintmax_t lwc_begin = LWC_NAME(_offset)(lwc_self, lwc_first);
	uintmax_t lwc_end = LWC_NAME(_offset)(lwc_self, lwc_last);
	size_t lwc_index;
	uint32_t lwc_mask;
	uint32_t lwc_word;

	for(lwc_index = (size_t)(lwc_begin / 32); lwc_index <= lwc_end / 32; lwc_index++) {
		lwc_mask = LWC_NAME(_word_mask)(lwc_index, lwc_begin, lwc_end);
		lwc_word = lwc_self->words[lwc_index];
		LWC_NAME(_write_word)(lwc_self, lwc_index, lwc_set ? lwc_word | lwc_mask : lwc_word & ~lwc_mask);
	}
}

static inline bool LWC_NAME(_add_interval)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	LWC_NAME(_update_bits)(lwc_self, lwc_first, lwc_last, true);
	return true;
}

static inline bool LWC_NAME(_erase_interval)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	LWC_NAME(_update_bits)(lwc_self, lwc_first, lwc_last, false);
	return true;
}

static inline bool LWC_NAME(_test_bits)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_first,
		LWC_ITEM_TYPE lwc_last, bool lwc_all) {
	uintmax_t lwc_begin = LWC_NAME(_offset)(lwc_self, lwc_first);
	uintmax_t lwc_end = LWC_NAME(_offset)(lwc_self, lwc_last);
	size_t lwc_index;
	uint32_t lwc_mask;
	uint32_t lwc_bits;

	for(lwc_index = (size_t)(lwc_begin / 32); lwc_index <= lwc_end / 32; lwc_index++) {
		lwc_mask = LWC_NAME(_word_mask)(lwc_index, lwc_begin, lwc_end);
		lwc_bits = lwc_self->words[lwc_index] & lwc_mask;
		if(lwc_all ? lwc_bits != lwc_mask : lwc_bits != 0)
			return !lwc_all;
	}

	return lwc_all;
}

/* Carry the high bits of unaligned input into the next destination word. */
static inline bool LWC_NAME(_add_bitmap)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_start,
		const uint32_t* lwc_bitmap, size_t lwc_capacity) {
	uintmax_t lwc_offset = LWC_NAME(_offset)(lwc_self, lwc_start);
	size_t lwc_index = (size_t)(lwc_offset / 32);
	unsigned int lwc_shift = (unsigned int)(lwc_offset % 32);
	uint32_t lwc_carry = 0;
	uint32_t lwc_word;

	while(lwc_capacity > 0) {
		lwc_word = *lwc_bitmap++;
		if(lwc_capacity < 32)
			lwc_word &= LWC_NAME(_low_mask)(lwc_capacity - 1);

		LWC_NAME(_write_word)(lwc_self, lwc_index,
				lwc_self->words[lwc_index] | lwc_carry | (lwc_word << lwc_shift));
		if(lwc_shift > 0)
			lwc_carry = lwc_word >> (32 - lwc_shift);

		lwc_index++;
		lwc_capacity -= lwc_capacity < 32 ? lwc_capacity : 32;
	}

	if(lwc_carry != 0)
		LWC_NAME(_write_word)(lwc_self, lwc_index, lwc_self->words[lwc_index] | lwc_carry);

	return true;
}

/* Skip whole words before finding the first set or clear bit at or after start. */
static inline bool LWC_NAME(_seek)(const LWC_TYPE* lwc_self, uintmax_t lwc_start,
		bool lwc_set, uintmax_t* lwc_result) {
	size_t lwc_index = (size_t)(lwc_start / 32);
	uint32_t lwc_mask = UINT32_MAX << (lwc_start % 32);
	uint32_t lwc_word;
	unsigned int lwc_bit;

	while(lwc_index < lwc_self->word_count) {
		lwc_word = lwc_self->words[lwc_index];
		lwc_word = (lwc_set ? lwc_word : ~lwc_word) & lwc_mask;
		if(lwc_word != 0) {
			lwc_bit = 0;
			while((lwc_word & 1U) == 0) {
				lwc_word >>= 1;
				lwc_bit++;
			}

			*lwc_result = (uintmax_t)lwc_index * 32 + lwc_bit;
			return true;
		}

		lwc_index++;
		lwc_mask = UINT32_MAX;
	}

	return false;
}

static inline uintmax_t LWC_NAME(_run_end)(const LWC_TYPE* lwc_self, uintmax_t lwc_bit) {
	uintmax_t lwc_end;

	if(LWC_NAME(_seek)(lwc_self, lwc_bit, false, &lwc_end))
		return lwc_end - 1;

	return LWC_NAME(_offset)(lwc_self, lwc_self->last);
}

/* The queried bit is set. Find the preceding zero and the following zero. */
static inline void LWC_NAME(_locate_run)(const LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_value, LWC_NAME(_range)* lwc_out) {
	uintmax_t lwc_bit = LWC_NAME(_offset)(lwc_self, lwc_value);
	size_t lwc_index = (size_t)(lwc_bit / 32);
	uint32_t lwc_zeros = ~lwc_self->words[lwc_index] & LWC_NAME(_low_mask)(lwc_bit);
	uintmax_t lwc_begin;

	while(lwc_zeros == 0 && lwc_index > 0) {
		lwc_index--;
		lwc_zeros = ~lwc_self->words[lwc_index];
	}

	lwc_begin = (uintmax_t)lwc_index * 32;
	while(lwc_zeros != 0) {
		lwc_zeros >>= 1;
		lwc_begin++;
	}

	lwc_out->first = LWC_NAME(_value)(lwc_self, lwc_begin);
	lwc_out->last = LWC_NAME(_value)(lwc_self, LWC_NAME(_run_end)(lwc_self, lwc_bit));
}

/**
 * @brief Initializes an iterator over runs of set bits.
 * @param[in] lwc_self Set to traverse.
 * @param[out] lwc_iter Iterator to initialize.
 */
static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_iter->self = lwc_self;
	lwc_iter->next = 0;
}

/**
 * @brief Returns the next range and advances the iterator.
 * @param[in,out] lwc_iter Iterator to advance.
 * @return A read-only range pointer or NULL when exhausted.
 * @note The iterator owns the result. Copy it before advancing the iterator
 *       or changing the set.
 */
static inline const LWC_NAME(_range)* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	const LWC_TYPE* lwc_self = lwc_iter->self;
	uintmax_t lwc_begin;
	uintmax_t lwc_end;

	if(lwc_self == NULL)
		return NULL;

	if(!LWC_NAME(_seek)(lwc_self, lwc_iter->next, true, &lwc_begin)) {
		lwc_iter->self = NULL;
		return NULL;
	}

	lwc_end = LWC_NAME(_run_end)(lwc_self, lwc_begin);
	lwc_iter->range.first = LWC_NAME(_value)(lwc_self, lwc_begin);
	lwc_iter->range.last = LWC_NAME(_value)(lwc_self, lwc_end);
	if(lwc_iter->range.last == lwc_self->last) {
		lwc_iter->self = NULL;
	} else {
		lwc_iter->next = lwc_end + 1;
	}

	return &lwc_iter->range;
}

#endif
