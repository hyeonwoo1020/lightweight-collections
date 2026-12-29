/**
 * @file
 * @brief Bounded integer sets stored as sorted, inclusive ranges.
 *
 * @note Each slot holds one maximal range. Overlapping or adjacent ranges
 *       merge on insertion. Removing the middle of a range needs one more slot.
 * @note With n stored ranges, searches take O(log n) time. Updates and
 *       traversal take O(n) time in the worst case. Checking for complete
 *       coverage, clearing the set and querying capacity take O(1) time.
 */
#ifndef LWC_RANGESET_H
#define LWC_RANGESET_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Zero-initializes a range set.
 * @note Call init to supply storage and set the inclusive bounds before use.
 */
#define LWC_RANGESET_TMPL_INITIALIZER { NULL, 0, 0, 0, 0 }

/**
 * @brief Configures a fixed-capacity range set for lwc/template.h.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @code{.c}
 * #include <lwc/rangeset.h>
 *
 * #define LWC_TEMPLATE LWC_RANGESET(id_set, unsigned int)
 * #include <lwc/template.h>
 * @endcode
 * @note Pass an array of id_set_range to id_set_init. The caller owns the
 *       array and must leave its contents and address unchanged while in use.
 *       LWC_FOREACH visits read-only ranges in ascending order.
 */
#define LWC_RANGESET(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), (), 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a range set that owns its array.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, capacity, first, last) and release storage with fini(self).
 *       Inserting a separate range or splitting a range doubles a full array.
 *       Size overflow or allocation failure leaves the set unchanged.
 */
#define LWC_RANGESET_DYNAMIC(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), (), 1)
#endif

#endif /* LWC_RANGESET_H */
