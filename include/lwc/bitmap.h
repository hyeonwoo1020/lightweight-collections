/**
 * @file
 * @brief Fixed-size bitmap with embedded storage.
 *
 * @note Each bitmap owns its array of uint32_t words. Bit zero is the
 *       least significant bit of the first word. Queries ignore unused
 *       high bits of the last word, even after direct writes to the array.
 * @note Single-bit operations and capacity queries take O(1) time.
 *       Other operations take O(w) time in the worst case for w words.
 */
#ifndef LWC_BITMAP_H
#define LWC_BITMAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief Initializes a bitmap with all bits clear and ready for use. */
#define LWC_BITMAP_INITIALIZER { { 0 } }

/**
 * @brief Configures a fixed-size bitmap for lwc/template.h.
 * @param bitmap_type Name of the bitmap type and prefix for its functions.
 * @param bit_count Number of usable bits.
 * @pre Use a positive integer constant expression that fits in size_t for bit_count.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @code{.c}
 * #include <lwc/bitmap.h>
 *
 * #define LWC_TEMPLATE LWC_BITMAP(channel_flags, 10)
 * #include <lwc/template.h>
 *
 * channel_flags channels = LWC_BITMAP_INITIALIZER;
 * @endcode
 *
 * @par Generated API
 * @code{.c}
 * void channel_flags_init(channel_flags* self);
 * void channel_flags_clear(channel_flags* self);
 * void channel_flags_fill(channel_flags* self);
 *
 * bool channel_flags_set(channel_flags* self, size_t index);
 * bool channel_flags_unset(channel_flags* self, size_t index);
 * bool channel_flags_flip(channel_flags* self, size_t index);
 * bool channel_flags_test(const channel_flags* self, size_t index);
 *
 * size_t channel_flags_get_count(const channel_flags* self);
 * size_t channel_flags_get_capacity(const channel_flags* self);
 * bool channel_flags_is_empty(const channel_flags* self);
 * bool channel_flags_is_full(const channel_flags* self);
 * @endcode
 *
 * @note Zero initialization or the generated init function clears all bits.
 *       Assigning a bitmap copies the entire word array.
 */
#define LWC_BITMAP(bitmap_type, bit_count) \
	("lwc/bitmap.h", bitmap_type, (), (), (bit_count), 0)

#endif /* LWC_BITMAP_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#if defined(_MSC_VER) && !defined(__clang__) && !defined(_M_ARM64EC) && \
		(defined(_M_IX86) || defined(_M_X64))
#include <intrin.h>
#define LWC_TMPL_BITMAP_MSVC_X86
#endif
#include <limits.h>
#include <string.h>

#define LWC_TMPL_BITMAP_BITS LWC_OPTIONS
#define LWC_TMPL_BITMAP_LAST ((LWC_TMPL_BITMAP_BITS - 1) / 32)
/* The last valid bit determines a shift of 0 through 31, even for whole words. */
#define LWC_TMPL_BITMAP_LAST_MASK (UINT32_MAX >> (31 - (LWC_TMPL_BITMAP_BITS - 1) % 32))

/* Check the capacity in C99 even when it comes from an enum or sizeof. */
typedef char LWC_NAME(_valid_bit_count)[LWC_TMPL_BITMAP_BITS > 0 && LWC_TMPL_BITMAP_BITS <= SIZE_MAX ? 1 : -1];

/** @brief A bitmap with embedded 32-bit words. */
typedef struct LWC_TYPE {
	uint32_t words[LWC_TMPL_BITMAP_LAST + 1]; /**< Packed bits, lowest bit first. */
} LWC_TYPE;

/**
 * @brief Initializes a bitmap with all bits clear.
 * @param[out] lwc_self Bitmap to initialize.
 */
static inline void LWC_NAME(_init)(LWC_TYPE* lwc_self) {
	memset(lwc_self->words, 0, sizeof(lwc_self->words));
}

/**
 * @brief Clears all bits.
 * @param[in,out] lwc_self Bitmap to clear.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	LWC_NAME(_init)(lwc_self);
}

/**
 * @brief Sets all usable bits to one.
 * @param[out] lwc_self Bitmap to fill.
 * @note Clears unused bits in the last word.
 */
static inline void LWC_NAME(_fill)(LWC_TYPE* lwc_self) {
	memset(lwc_self->words, -1, sizeof(lwc_self->words));
	lwc_self->words[LWC_TMPL_BITMAP_LAST] = LWC_TMPL_BITMAP_LAST_MASK;
}

static inline uint32_t LWC_NAME(_bit_mask)(size_t lwc_index) {
	return UINT32_C(1) << (lwc_index % 32);
}

/**
 * @brief Sets one bit to one.
 * @param[in,out] lwc_self Bitmap to update.
 * @param[in] lwc_index Zero-based bit index.
 * @return true for a valid index, even if the bit was already set.
 *         An out-of-range index returns false without changing the bitmap.
 */
static inline bool LWC_NAME(_set)(LWC_TYPE* lwc_self, size_t lwc_index) {
	if(lwc_index >= LWC_TMPL_BITMAP_BITS)
		return false;

	lwc_self->words[lwc_index / 32] |= LWC_NAME(_bit_mask)(lwc_index);
	return true;
}

/**
 * @brief Clears one bit.
 * @param[in,out] lwc_self Bitmap to update.
 * @param[in] lwc_index Zero-based bit index.
 * @return true for a valid index, even if the bit was already clear.
 *         An out-of-range index returns false without changing the bitmap.
 */
static inline bool LWC_NAME(_unset)(LWC_TYPE* lwc_self, size_t lwc_index) {
	if(lwc_index >= LWC_TMPL_BITMAP_BITS)
		return false;

	lwc_self->words[lwc_index / 32] &= ~LWC_NAME(_bit_mask)(lwc_index);
	return true;
}

/**
 * @brief Inverts one bit.
 * @param[in,out] lwc_self Bitmap to update.
 * @param[in] lwc_index Zero-based bit index.
 * @return true on success, false without changes for an out-of-range index.
 */
static inline bool LWC_NAME(_flip)(LWC_TYPE* lwc_self, size_t lwc_index) {
	if(lwc_index >= LWC_TMPL_BITMAP_BITS)
		return false;

	lwc_self->words[lwc_index / 32] ^= LWC_NAME(_bit_mask)(lwc_index);
	return true;
}

/**
 * @brief Checks whether a bit is set.
 * @param[in] lwc_self Bitmap to inspect.
 * @param[in] lwc_index Zero-based bit index.
 * @return true if the bit is set, false if it is clear or the index is out of range.
 */
static inline bool LWC_NAME(_test)(const LWC_TYPE* lwc_self, size_t lwc_index) {
	if(lwc_index >= LWC_TMPL_BITMAP_BITS)
		return false;

	return (lwc_self->words[lwc_index / 32] & LWC_NAME(_bit_mask)(lwc_index)) != 0;
}

/**
 * @brief Gets the bitmap capacity.
 * @param[in] lwc_self Bitmap to inspect.
 * @return The number of usable bits.
 */
static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	(void)lwc_self;
	return LWC_TMPL_BITMAP_BITS;
}

/* On baseline x86 the builtin can call a runtime helper for each word. */
static inline size_t LWC_NAME(_popcount)(uint32_t lwc_word) {
#if (defined(__GNUC__) || defined(__clang__)) && \
		(defined(__POPCNT__) || (!defined(__i386__) && !defined(__x86_64__)))
#if UINT_MAX >= UINT32_MAX
	return (size_t)__builtin_popcount(lwc_word);
#else
	return (size_t)__builtin_popcountl(lwc_word);
#endif
#else
	/* SWAR sums adjacent pairs, nibbles and bytes before combining the byte counts. */
	lwc_word -= (lwc_word >> 1) & UINT32_C(0x55555555);
	lwc_word = (lwc_word & UINT32_C(0x33333333)) + ((lwc_word >> 2) & UINT32_C(0x33333333));
	lwc_word = (lwc_word + (lwc_word >> 4)) & UINT32_C(0x0f0f0f0f);
	lwc_word += lwc_word >> 8;
	lwc_word += lwc_word >> 16;
	return lwc_word & UINT32_C(0x3f);
#endif
}

/**
 * @brief Counts the set bits.
 * @param[in] lwc_self Bitmap to inspect.
 * @return The number of bits set to one.
 * @note On MSVC x86 and x64, each thread caches the CPU's POPCNT support
 *       on its first call to this function.
 */
static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	size_t lwc_count = 0;
	size_t lwc_i;
#ifdef LWC_TMPL_BITMAP_MSVC_X86
	static __declspec(thread) int lwc_has_popcnt = -1;
	int lwc_cpu[4];

	/* MSVC emits POPCNT unconditionally. Check CPUID once per thread outside the loop. */
	if(lwc_has_popcnt < 0) {
		__cpuid(lwc_cpu, 1);
		lwc_has_popcnt = (lwc_cpu[2] & (1 << 23)) != 0;
	}

	if(lwc_has_popcnt != 0) {
		for(lwc_i = 0; lwc_i != LWC_TMPL_BITMAP_LAST; lwc_i++) {
			lwc_count += __popcnt(lwc_self->words[lwc_i]);
		}

		return lwc_count + __popcnt(lwc_self->words[lwc_i] & LWC_TMPL_BITMAP_LAST_MASK);
	}
#endif

	for(lwc_i = 0; lwc_i != LWC_TMPL_BITMAP_LAST; lwc_i++) {
		lwc_count += LWC_NAME(_popcount)(lwc_self->words[lwc_i]);
	}

	return lwc_count + LWC_NAME(_popcount)(lwc_self->words[lwc_i] & LWC_TMPL_BITMAP_LAST_MASK);
}

/**
 * @brief Checks whether the bitmap is empty.
 * @param[in] lwc_self Bitmap to inspect.
 * @return true if all bits are clear, false otherwise.
 */
static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	size_t lwc_i;

	for(lwc_i = 0; lwc_i != LWC_TMPL_BITMAP_LAST; lwc_i++) {
		if(lwc_self->words[lwc_i] != 0) {
			return false;
		}
	}

	return (lwc_self->words[lwc_i] & LWC_TMPL_BITMAP_LAST_MASK) == 0;
}

/**
 * @brief Checks whether the bitmap is full.
 * @param[in] lwc_self Bitmap to inspect.
 * @return true if all usable bits are set, false otherwise.
 */
static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	size_t lwc_i;

	for(lwc_i = 0; lwc_i != LWC_TMPL_BITMAP_LAST; lwc_i++) {
		if(lwc_self->words[lwc_i] != UINT32_MAX) {
			return false;
		}
	}

	return (lwc_self->words[lwc_i] & LWC_TMPL_BITMAP_LAST_MASK) == LWC_TMPL_BITMAP_LAST_MASK;
}

#undef LWC_TMPL_BITMAP_LAST_MASK
#undef LWC_TMPL_BITMAP_LAST
#undef LWC_TMPL_BITMAP_BITS
#undef LWC_TMPL_BITMAP_MSVC_X86

#endif /* LWC_TMPL_GENERATE */
