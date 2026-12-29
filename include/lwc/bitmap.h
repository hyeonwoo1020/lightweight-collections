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
#define LWC_BITMAP_TMPL_INITIALIZER { { 0 } }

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
 * channel_flags channels = LWC_BITMAP_TMPL_INITIALIZER;
 * @endcode
 * @note Zero initialization or the generated init function clears all bits.
 *       Assigning a bitmap copies the entire word array.
 */
#define LWC_BITMAP(bitmap_type, bit_count) \
	("lwc/tmpl/bitmap.h", bitmap_type, (), (), (bit_count), 0)

#endif /* LWC_BITMAP_H */
