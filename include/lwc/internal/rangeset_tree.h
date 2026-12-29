/* Intentionally unguarded. Both balanced trees use the same interval operations. */
#ifndef LWC_TMPL_APPLY
#error "Use a tree range set template with <lwc/template.h>"
#else

#if LWC_OPTIONS == 2
#include "lwc/rbtree.h"
#define LWC_RANGE_TREE lwc_rbtree
#else
#include "lwc/avltree.h"
#define LWC_RANGE_TREE lwc_avltree
#endif

#if LWC_DYNAMIC
#include "lwc/allocator.h"
#else
#include "lwc/mempool.h"
#endif

#define LWC_RANGE_TREE_API(suffix) LWC_TMPL_CONCAT(LWC_RANGE_TREE, suffix)
typedef struct LWC_RANGE_TREE_API(_node) LWC_NAME(_link);

/** @brief Storage for one range and its tree links. */
typedef struct LWC_NAME(_node) {
	LWC_NAME(_link) link; /**< First member to allow conversion from a tree link. */
	LWC_NAME(_range) range; /**< Maximal closed interval. */
} LWC_NAME(_node);

/** @brief A bounded set ordered by range endpoints. */
typedef struct LWC_TYPE {
	struct LWC_RANGE_TREE tree; /**< One node per range. */
#if !LWC_DYNAMIC
	struct lwc_mempool pool; /**< Unused caller-owned nodes. */
#endif
	LWC_ITEM_TYPE first; /**< Smallest allowed integer. */
	LWC_ITEM_TYPE last; /**< Largest allowed integer. */
} LWC_TYPE;

/** @brief Iterator over ranges in ascending order. */
typedef struct LWC_NAME(_iter) {
	struct LWC_RANGE_TREE_API(_iter) iter; /**< Underlying tree iterator. */
} LWC_NAME(_iter);

#if LWC_DYNAMIC
/**
 * @brief Initializes an empty range tree.
 * @param[out] lwc_self Set to initialize.
 * @param[in] lwc_first Smallest allowed integer.
 * @param[in] lwc_last Largest allowed integer.
 * @return true on success, false on reversed bounds.
 * @pre Call fini before reinitializing a set that owns nodes.
 * @note Initialization allocates nothing. Keep the allocator unchanged until fini.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
#else
/**
 * @brief Initializes an empty range tree with caller-owned nodes.
 * @param[out] lwc_self Set to initialize.
 * @param[out] lwc_nodes Storage for range nodes.
 * @param[in] lwc_capacity Number of nodes supplied.
 * @param[in] lwc_first Smallest allowed integer.
 * @param[in] lwc_last Largest allowed integer.
 * @return true on success, false on invalid storage, capacity or bounds.
 * @pre Keep the node array exclusively available to the set during use.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_NAME(_node)* lwc_nodes,
		size_t lwc_capacity, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
#endif
	if(lwc_first > lwc_last)
		return false;

#if !LWC_DYNAMIC
	if(!lwc_mempool_init(&lwc_self->pool, lwc_nodes, sizeof(*lwc_nodes), lwc_capacity))
		return false;

#endif
	LWC_RANGE_TREE_API(_init)(&lwc_self->tree);
	lwc_self->first = lwc_first;
	lwc_self->last = lwc_last;
	return true;
}

static inline void LWC_NAME(_release_node)(LWC_TYPE* lwc_self, LWC_NAME(_link)* lwc_link) {
#if LWC_DYNAMIC
	(void)lwc_self;
	lwc_get_allocator().deallocate(lwc_link);
#else
	lwc_mempool_free(&lwc_self->pool, lwc_link);
#endif
}

/**
 * @brief Releases all range nodes and preserves the configured bounds.
 * @param[in,out] lwc_self Set to clear.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	LWC_NAME(_link)* lwc_link = lwc_self->tree.root;
	LWC_NAME(_link)* lwc_next;

	/* Detach each child on descent and release in postorder without rebalancing. */
	while(lwc_link != NULL) {
		if(lwc_link->left != NULL) {
			lwc_next = lwc_link->left;
			lwc_link->left = NULL;
		} else if(lwc_link->right != NULL) {
			lwc_next = lwc_link->right;
			lwc_link->right = NULL;
		} else {
			lwc_next = lwc_link->parent;
			LWC_NAME(_release_node)(lwc_self, lwc_link);
		}

		lwc_link = lwc_next;
	}

	LWC_RANGE_TREE_API(_clear)(&lwc_self->tree);
}

#if LWC_DYNAMIC
/**
 * @brief Releases all range nodes and resets the set.
 * @param[in,out] lwc_self Set to finalize.
 * @pre The set is initialized, zero-initialized or already finalized.
 */
static inline void LWC_NAME(_fini)(LWC_TYPE* lwc_self) {
	LWC_NAME(_clear)(lwc_self);
	lwc_self->first = 0;
	lwc_self->last = 0;
}
#endif

static inline LWC_NAME(_node)* LWC_NAME(_from_link)(LWC_NAME(_link)* lwc_link) {
	return (LWC_NAME(_node)*)(void*)lwc_link;
}

/**
 * @brief Checks whether the set covers its entire configured interval.
 * @param[in] lwc_self Set to inspect.
 * @return true if every allowed integer is present.
 */
static inline bool LWC_NAME(_is_complete)(const LWC_TYPE* lwc_self) {
	const LWC_NAME(_node)* lwc_root = LWC_NAME(_from_link)(lwc_self->tree.root);

	return lwc_self->tree.count == 1 && lwc_root->range.first == lwc_self->first
			&& lwc_root->range.last == lwc_self->last;
}

/* Disjoint ranges are sorted by both endpoints. Find the first ending at or after value. */
static inline LWC_NAME(_node)* LWC_NAME(_lower_bound)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value) {
	LWC_NAME(_link)* lwc_link = lwc_self->tree.root;
	LWC_NAME(_node)* lwc_match = NULL;
	LWC_NAME(_node)* lwc_node;

	while(lwc_link != NULL) {
		lwc_node = LWC_NAME(_from_link)(lwc_link);
		if(lwc_node->range.last < lwc_value) {
			lwc_link = lwc_link->right;
		} else {
			lwc_match = lwc_node;
			lwc_link = lwc_link->left;
		}
	}

	return lwc_match;
}

static inline const LWC_NAME(_range)* LWC_NAME(_lookup)(const LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value) {
	const LWC_NAME(_node)* lwc_node = LWC_NAME(_lower_bound)(lwc_self, lwc_value);

	if(lwc_node == NULL)
		return NULL;

	return &lwc_node->range;
}

/* A new range or the right fragment of a split has a unique starting key. */
static inline bool LWC_NAME(_insert_node)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	LWC_NAME(_link)** lwc_link = &lwc_self->tree.root;
	LWC_NAME(_link)* lwc_parent = NULL;
	LWC_NAME(_node)* lwc_node;

#if LWC_DYNAMIC
	lwc_node = (LWC_NAME(_node)*)lwc_get_allocator().allocate(sizeof(*lwc_node));
#else
	lwc_node = (LWC_NAME(_node)*)lwc_mempool_alloc(&lwc_self->pool);
#endif
	if(lwc_node == NULL)
		return false;

	while(*lwc_link != NULL) {
		lwc_parent = *lwc_link;
		if(lwc_first < LWC_NAME(_from_link)(lwc_parent)->range.first) {
			lwc_link = &lwc_parent->left;
		} else {
			lwc_link = &lwc_parent->right;
		}
	}

	lwc_node->range.first = lwc_first;
	lwc_node->range.last = lwc_last;
	LWC_RANGE_TREE_API(_insert)(&lwc_self->tree, lwc_parent, lwc_link, &lwc_node->link);
	return true;
}

static inline LWC_NAME(_node)* LWC_NAME(_next_node)(const LWC_NAME(_node)* lwc_node) {
	return LWC_NAME(_from_link)(LWC_RANGE_TREE_API(_get_next)(&lwc_node->link));
}

static inline LWC_NAME(_node)* LWC_NAME(_erase_node)(LWC_TYPE* lwc_self, LWC_NAME(_node)* lwc_node) {
	LWC_NAME(_node)* lwc_next = LWC_NAME(_next_node)(lwc_node);

	LWC_RANGE_TREE_API(_remove)(&lwc_self->tree, &lwc_node->link);
	LWC_NAME(_release_node)(lwc_self, &lwc_node->link);
	return lwc_next;
}

/* Extending the first touched node preserves its position relative to both neighbors. */
static inline bool LWC_NAME(_merge_interval)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last, bool lwc_merge_only) {
	LWC_ITEM_TYPE lwc_start = lwc_first;
	LWC_NAME(_node)* lwc_node;
	LWC_NAME(_node)* lwc_next;

	if(lwc_start > lwc_self->first)
		lwc_start--;

	lwc_node = LWC_NAME(_lower_bound)(lwc_self, lwc_start);
	if(lwc_node == NULL || LWC_NAME(_has_gap)(lwc_last, lwc_node->range.first)) {
		if(lwc_merge_only)
			return true;

		return LWC_NAME(_insert_node)(lwc_self, lwc_first, lwc_last);
	}

	if(lwc_first < lwc_node->range.first)
		lwc_node->range.first = lwc_first;

	if(lwc_last <= lwc_node->range.last)
		return true;

	lwc_next = LWC_NAME(_next_node)(lwc_node);
	while(lwc_next != NULL && !LWC_NAME(_has_gap)(lwc_last, lwc_next->range.first)) {
		if(lwc_last < lwc_next->range.last)
			lwc_last = lwc_next->range.last;

		lwc_next = LWC_NAME(_erase_node)(lwc_self, lwc_next);
	}

	lwc_node->range.last = lwc_last;
	return true;
}

static inline bool LWC_NAME(_add_interval)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	return LWC_NAME(_merge_interval)(lwc_self, lwc_first, lwc_last, false);
}

static inline bool LWC_NAME(_erase_interval)(LWC_TYPE* lwc_self,
		LWC_ITEM_TYPE lwc_first, LWC_ITEM_TYPE lwc_last) {
	LWC_NAME(_node)* lwc_node = LWC_NAME(_lower_bound)(lwc_self, lwc_first);

	if(lwc_node != NULL && lwc_node->range.first < lwc_first) {
		/* Reserve the right fragment before shortening the original range. */
		if(lwc_node->range.last > lwc_last) {
			if(!LWC_NAME(_insert_node)(lwc_self, (LWC_ITEM_TYPE)(lwc_last + 1), lwc_node->range.last))
				return false;

			lwc_node->range.last = (LWC_ITEM_TYPE)(lwc_first - 1);
			return true;
		}

		lwc_node->range.last = (LWC_ITEM_TYPE)(lwc_first - 1);
		lwc_node = LWC_NAME(_next_node)(lwc_node);
	}

	while(lwc_node != NULL && lwc_node->range.last <= lwc_last) {
		lwc_node = LWC_NAME(_erase_node)(lwc_self, lwc_node);
	}

	if(lwc_node != NULL && lwc_node->range.first <= lwc_last)
		lwc_node->range.first = (LWC_ITEM_TYPE)(lwc_last + 1);

	return true;
}

/* Merge before allocating so even a later bridge can make space for an earlier run. */
static inline bool LWC_NAME(_bitmap_pass)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_value,
		const uint32_t* lwc_bitmap, size_t lwc_capacity, bool lwc_merge_only) {
	size_t lwc_bit;
	LWC_ITEM_TYPE lwc_first;

	for(lwc_bit = 0; lwc_bit < lwc_capacity; lwc_bit++) {
		if(lwc_bit > 0)
			lwc_value++;

		if(!LWC_NAME(_bitmap_bit)(lwc_bitmap, lwc_bit))
			continue;

		lwc_first = lwc_value;
		while(lwc_bit + 1 < lwc_capacity && LWC_NAME(_bitmap_bit)(lwc_bitmap, lwc_bit + 1)) {
			lwc_bit++;
			lwc_value++;
		}

		if(!LWC_NAME(_merge_interval)(lwc_self, lwc_first, lwc_value, lwc_merge_only))
			return false;
	}

	return true;
}

static inline bool LWC_NAME(_add_bitmap)(LWC_TYPE* lwc_self, LWC_ITEM_TYPE lwc_start,
		const uint32_t* lwc_bitmap, size_t lwc_capacity) {
	(void)LWC_NAME(_bitmap_pass)(lwc_self, lwc_start, lwc_bitmap, lwc_capacity, true);
	return LWC_NAME(_bitmap_pass)(lwc_self, lwc_start, lwc_bitmap, lwc_capacity, false);
}

/**
 * @brief Initializes an iterator over the stored ranges.
 * @param[in] lwc_self Set to traverse.
 * @param[out] lwc_iter Iterator to initialize.
 */
static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	LWC_RANGE_TREE_API(_get_iter)(&lwc_self->tree, &lwc_iter->iter);
}

/**
 * @brief Returns the next range and advances the iterator.
 * @param[in,out] lwc_iter Iterator to advance.
 * @return A read-only range pointer or NULL when exhausted.
 * @note Changes to the set invalidate iterators and range pointers.
 */
static inline const LWC_NAME(_range)* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	const LWC_NAME(_node)* lwc_node = LWC_NAME(_from_link)(LWC_RANGE_TREE_API(_iter_next)(&lwc_iter->iter));

	if(lwc_node == NULL)
		return NULL;

	return &lwc_node->range;
}

#undef LWC_RANGE_TREE_API
#undef LWC_RANGE_TREE
#endif
