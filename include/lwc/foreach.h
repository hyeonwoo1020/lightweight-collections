/**
 * @file
 * @brief Forward traversal using a collection's iterator.
 */
#ifndef LWC_FOREACH_H
#define LWC_FOREACH_H

#include <stddef.h>

/**
 * @brief Visits each element using an independent iterator.
 * @param prefix Collection API prefix, such as `lwc_linkedlist` or `item_list`.
 * @param[in] self Pointer to the collection, evaluated once.
 * @param[out] item Pointer variable that receives the current element.
 * @note The loop uses `prefix_get_iter` and `prefix_iter_next`. The item
 *       pointer is NULL after normal completion. Both `break` and `continue`
 *       work as in a regular for loop.
 * @note Follow the collection's iterator rules when modifying it. A linked
 *       list permits removing the current element if its successor stays
 *       linked and alive. Unlink an item from all lists before freeing it.
 */
#define lwc_foreach(prefix, self, item) \
	for(struct prefix##_iter lwc_foreach_iter, \
			*const lwc_foreach_ptr = (prefix##_get_iter((self), &lwc_foreach_iter), &lwc_foreach_iter); \
		((item) = prefix##_iter_next(lwc_foreach_ptr)) != NULL; )

#endif /* LWC_FOREACH_H */
