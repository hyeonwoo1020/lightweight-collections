/**
 * @file
 * @brief Forward traversal using a collection's iterator.
 */
#ifndef LWC_FOREACH_H
#define LWC_FOREACH_H

#include <stddef.h>

/* Expand __LINE__ before pasting it into both local names. */
#define LWC_FOREACH_EXPAND(prefix, self, item, line) \
	LWC_FOREACH_IMPL(prefix, self, item, line)

#define LWC_FOREACH_IMPL(prefix, self, item, line) \
	for(struct prefix##_iter lwc_foreach_iter_##line, \
			*const lwc_foreach_ptr_##line = (prefix##_get_iter(self, &lwc_foreach_iter_##line), \
				&lwc_foreach_iter_##line); \
		(item = prefix##_iter_next(lwc_foreach_ptr_##line)) != NULL; )

/**
 * @brief Visits each element using an independent iterator.
 * @param prefix Collection API prefix, such as `lwc_linkedlist` or `item_list`.
 * @param[in] self Pointer to the collection, evaluated once.
 * @param[out] item Pointer variable that receives the current element.
 * @note The loop uses `prefix_get_iter` and `prefix_iter_next`. The item
 *       pointer is NULL after normal completion. Both `break` and `continue`
 *       work as in a regular for loop.
 * @note Place nested invocations on separate lines and use distinct item variables.
 * @note Writing through a returned slot preserves the iterator. Structural
 *       changes invalidate it unless the collection explicitly permits them.
 *       After invalidation, use `break` to exit before the next `prefix_iter_next` call.
 * @note A linked list permits removing the current element if its successor
 *       stays linked and alive. Unlink an item from all lists before freeing it.
 */
#define LWC_FOREACH(prefix, self, item) \
	LWC_FOREACH_EXPAND(prefix, (self), (item), __LINE__)

#endif /* LWC_FOREACH_H */
