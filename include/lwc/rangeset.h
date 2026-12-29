/**
 * @file
 * @brief Bounded integer sets with closed ranges in ascending order.
 *
 * @note Insertion merges overlapping or adjacent ranges. Removing an interior
 *       interval splits the containing range in two. Arrays and trees need
 *       one slot per range. Bitmaps need one bit per allowed integer.
 * @note When space runs out, insert_bitmap returns false but keeps all merges
 *       and as many separate runs as fit, starting with the lowest values.
 * @note LWC_FOREACH visits read-only ranges. Copy the range before advancing
 *       the iterator. Changes to the set invalidate iterators and range pointers.
 * @note All variants check complete coverage in O(1) time.
 */
#ifndef LWC_RANGESET_H
#define LWC_RANGESET_H

#include "lwc/foreach.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Zero-initializes a range set.
 * @note Call init to supply storage and set the inclusive bounds before use.
 */
#ifdef __cplusplus
#define LWC_RANGESET_TMPL_INITIALIZER {}
#else
#define LWC_RANGESET_TMPL_INITIALIZER { 0 }
#endif

/**
 * @brief Configures a sorted array of ranges for lwc/template.h.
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
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), 0, 0)

/**
 * @brief Configures a range set backed by a bitmap.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Pass a uint32_t array and its word count to init. Each word covers
 *       32 integers starting at the lower bound. Initialization clears the used words.
 */
#define LWC_RANGESET_BITMAP(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), 1, 0)

/**
 * @brief Configures a range set backed by a red-black tree.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Pass a caller-owned array of set_type_node and its length to init.
 */
#define LWC_RANGESET_RBTREE(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), 2, 0)

/**
 * @brief Configures a range set backed by an AVL tree.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Pass a caller-owned array of set_type_node and its length to init.
 */
#define LWC_RANGESET_AVLTREE(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), 3, 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a range set that owns its array.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, capacity, first, last) and release storage with fini(self).
 *       Inserting a separate range or splitting a range doubles a full array.
 *       Bitmap insertion can grow the array by more than double in one allocation.
 *       If growth fails, insert_bitmap uses the available slots and returns false.
 *       Other operations preserve the set on failure.
 */
#define LWC_RANGESET_DYNAMIC(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), 0, 1)

/**
 * @brief Configures a range set backed by a bitmap.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, first, last) and fini(self). Initialization allocates all
 *       words once. Updates never allocate.
 */
#define LWC_RANGESET_BITMAP_DYNAMIC(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), 1, 1)

/**
 * @brief Configures a range set backed by a red-black tree.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, first, last) and fini(self). New ranges and splits
 *       allocate one node each. Removal, merging and clear release unused nodes.
 */
#define LWC_RANGESET_RBTREE_DYNAMIC(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), 2, 1)

/**
 * @brief Configures a range set backed by an AVL tree.
 * @param set_type Name of the set type and prefix for its functions.
 * @param integer_type Signed or unsigned integer type for both endpoints.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note Use init(self, first, last) and fini(self). New ranges and splits
 *       allocate one node each. Removal, merging and clear release unused nodes.
 */
#define LWC_RANGESET_AVLTREE_DYNAMIC(set_type, integer_type) \
	("lwc/tmpl/rangeset.h", set_type, integer_type, (), 3, 1)
#endif

#endif /* LWC_RANGESET_H */
