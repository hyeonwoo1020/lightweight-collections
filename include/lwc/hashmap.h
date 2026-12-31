/**
 * @file
 * @brief Hash map with separate chaining and fixed or automatically growing storage.
 *
 * @note For LWC_HASHMAP, the caller supplies the bucket heads and entry array. Keep both
 *       arrays at stable addresses and dedicated to this map while in use.
 *       The entry array determines capacity. Multiple keys can share a bucket.
 * @note Each entry holds a copy of the key and value. Pointer values may be
 *       NULL. The caller manages the objects referenced by keys and values.
 * @pre Use output variables separate from the bucket and entry arrays.
 */
#ifndef LWC_HASHMAP_H
#define LWC_HASHMAP_H

#include "lwc/hashset.h"

/**
 * @brief Zero-initializes a typed hash map.
 * @note Call the generated init function to supply storage before use.
 */
#define LWC_HASHMAP_INITIALIZER { { NULL, 0, 0 }, NULL, 0, NULL }

/**
 * @brief Configures a typed hash map for lwc/template.h.
 * @param map_type Name of the map type and prefix for its functions.
 * @param value_type Assignable type stored in each entry, such as int or struct item*.
 * @param key Built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM definition.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per map type.
 * @code{.c}
 * #include <lwc/hashmap.h>
 *
 * struct item { int value; };
 *
 * #define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item*, LWC_KEY_UINT(key))
 * #include <lwc/template.h>
 * @endcode
 *
 * @par Generated API
 * @code{.c}
 * bool item_map_init(item_map* self, item_map_bucket* buckets, size_t bucket_count,
 *         item_map_entry* entries, size_t capacity);
 * void item_map_clear(item_map* self);
 *
 * bool item_map_insert(item_map* self, unsigned int key, struct item* value);
 * bool item_map_update(item_map* self, unsigned int key, struct item* value);
 * bool item_map_remove(item_map* self, unsigned int key, struct item** out);
 *
 * bool item_map_contains(const item_map* self, unsigned int key);
 * bool item_map_find(const item_map* self, unsigned int key, struct item** out);
 *
 * size_t item_map_get_count(const item_map* self);
 * size_t item_map_get_capacity(const item_map* self);
 * size_t item_map_get_bucket_count(const item_map* self);
 * bool item_map_is_empty(const item_map* self);
 * bool item_map_is_full(const item_map* self);
 *
 * void item_map_get_iter(const item_map* self, item_map_iter* iter);
 * const item_map_entry* item_map_iter_next(item_map_iter* iter);
 * @endcode
 *
 * @note The key definition names a member of the generated item_map_entry.
 *       The names node and value are reserved for its link and stored value.
 *       The value needs no embedded node or key.
 * @note Pass an array of item_map_bucket and an array of item_map_entry to
 *       item_map_init. LWC_FOREACH yields const entries.
 */
#define LWC_HASHMAP(map_type, value_type, key) \
	("lwc/hashmap.h", map_type, value_type, (), key, 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a hash map that grows its bucket and entry arrays automatically.
 * @param map_type Name of the map type and prefix for its functions.
 * @param value_type Assignable type stored in each entry.
 * @param key Built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM definition.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 *
 * @par Dynamic variant
 * For the LWC_HASHMAP example above, this variant replaces init and adds fini.
 * @code{.c}
 * bool item_map_init(item_map* self, size_t capacity);
 * void item_map_fini(item_map* self);
 * @endcode
 *
 * @note init(self, capacity) allocates one bucket per entry slot. Inserting a new
 *       key into a full map doubles both arrays. Growth takes O(n) for constant-time
 *       hashes and invalidates entry pointers and iterators. Removal and clear
 *       keep the arrays. Call fini(self) to release them.
 */
#define LWC_HASHMAP_DYNAMIC(map_type, value_type, key) \
	("lwc/hashmap.h", map_type, value_type, (), key, 1)
#endif

#endif /* LWC_HASHMAP_H */

/* template.h re-includes this section once per type. */
#ifdef LWC_TMPL_GENERATE
#undef LWC_TMPL_GENERATE

#include "internal/debug.h"
#include "internal/hashtable.h"

#if !LWC_TMPL_IS_TUPLE(LWC_TMPL_HASH_OPS)
#if LWC_TMPL_CAN_TRACE_KEY
#define LWC_TMPL_COLLECTION LWC_HASHMAP
#include "internal/key_error.h"
#undef LWC_TMPL_COLLECTION
#elif LWC_DYNAMIC
#error "LWC_HASHMAP_DYNAMIC requires a hashable key. Use a built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM."
#else
#error "LWC_HASHMAP requires a hashable key. Use a built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM."
#endif
#else

#define LWC_TMPL_HASHMAP
#include "internal/key_begin.h"

/** @brief Head of one bucket chain in the map. */
typedef struct lwc_hashset_node* LWC_NAME(_bucket);

/** @brief One mapping in the entry array. */
typedef struct LWC_NAME(_entry) {
	struct lwc_hashset_node node; /**< First member so a node pointer identifies the entry. */
	LWC_NAME(_key_type) LWC_KEY_MEMBER; /**< Key supplied at insertion. */
	LWC_ITEM_TYPE value; /**< Copy of the supplied value. */
} LWC_NAME(_entry);

/** @brief A hash map backed by bucket and entry arrays. */
typedef struct LWC_TYPE {
	struct lwc_hashtable table; /**< Bucket chains of active entries. */
	LWC_NAME(_entry)* entries; /**< Entry storage. */
	size_t capacity; /**< Number of entries in the array. */
	struct lwc_hashset_node* free_head; /**< Removed entries linked through node.next. */
} LWC_TYPE;

/** @brief Forward iterator over key and value pairs. */
typedef struct LWC_NAME(_iter) {
	struct lwc_hashtable_iter iter; /**< Iterator over the bucket chains. */
} LWC_NAME(_iter);

#if LWC_DYNAMIC
#include "internal/hash_dynamic.h"
#else
/**
 * @brief Initializes an empty map.
 * @param[out] lwc_self Map to initialize.
 * @param[out] lwc_buckets Array of bucket heads.
 * @param[in] lwc_bucket_count Number of bucket heads.
 * @param[in] lwc_entries Storage for the generated entries.
 * @param[in] lwc_capacity Number of slots in the entry array.
 * @return true on success, false if either array is NULL or either size is zero.
 * @note Initialization clears the buckets and leaves the entries untouched.
 *       Failure preserves the map and both arrays.
 */
static inline bool LWC_NAME(_init)(LWC_TYPE* lwc_self, LWC_NAME(_bucket)* lwc_buckets,
		size_t lwc_bucket_count, LWC_NAME(_entry)* lwc_entries, size_t lwc_capacity) {
	if(lwc_entries == NULL)
		return false;

	if(lwc_capacity == 0)
		return false;

	if(!lwc_hashtable_init(&lwc_self->table, lwc_buckets, lwc_bucket_count))
		return false;

	lwc_self->entries = lwc_entries;
	lwc_self->capacity = lwc_capacity;
	lwc_self->free_head = NULL;
	return true;
}
#endif

/**
 * @brief Removes all mappings and makes every slot available.
 * @param[in,out] lwc_self Map to clear.
 * @note Takes O(bucket_count) time and invalidates all iterators and entry pointers.
 */
static inline void LWC_NAME(_clear)(LWC_TYPE* lwc_self) {
	lwc_hashtable_clear(&lwc_self->table);
	lwc_self->free_head = NULL;
}

#include "internal/hash.h"

/**
 * @brief Associates a key with a value.
 * @param[in,out] lwc_self Map to update.
 * @param[in] lwc_key Key to store by value.
 * @param[in] lwc_value Value to store.
 * @return true on success, false for a duplicate key or insufficient storage.
 * @note Failure preserves all mappings. Growth invalidates all entry pointers
 *       and iterators. Different keys may share a value.
 */
static inline bool LWC_NAME(_insert)(LWC_TYPE* lwc_self, LWC_NAME(_key_type) lwc_key,
		LWC_ITEM_TYPE lwc_value) {
	LWC_NAME(_entry)* lwc_entry;
	size_t lwc_index;

	if(!LWC_NAME(_prepare_insert)(lwc_self, &lwc_key, &lwc_index))
		return false;

	/* Reuse holes first. With no holes, the first count slots are all occupied. */
	if(lwc_self->free_head != NULL) {
		lwc_entry = (LWC_NAME(_entry)*)(void*)lwc_self->free_head;
		lwc_self->free_head = lwc_entry->node.next;
	} else {
		lwc_entry = &lwc_self->entries[lwc_self->table.count];
	}

	lwc_entry->LWC_KEY_MEMBER = lwc_key;
	lwc_entry->value = lwc_value;
	lwc_hashtable_link(&lwc_self->table, lwc_index, &lwc_entry->node);
	return true;
}

/**
 * @brief Replaces the value of an existing key.
 * @param[in,out] lwc_self Map to update.
 * @param[in] lwc_key Key to find.
 * @param[in] lwc_value New value to store.
 * @return true on success, false if the key is absent.
 * @note Updating a full map is allowed. The stored key, entry location,
 *       count and iteration order remain unchanged.
 */
static inline bool LWC_NAME(_update)(LWC_TYPE* lwc_self, LWC_NAME(_key_type) lwc_key,
		LWC_ITEM_TYPE lwc_value) {
	LWC_NAME(_entry)* lwc_entry = LWC_NAME(_lookup)(lwc_self, &lwc_key);

	if(lwc_entry == NULL)
		return false;

	lwc_entry->value = lwc_value;
	return true;
}

/**
 * @brief Checks whether a key is present.
 * @param[in] lwc_self Map to search.
 * @param[in] lwc_key Key to find.
 * @return true if the key is present, false otherwise.
 * @note The stored value is never copied and may be NULL for pointer types.
 */
static inline bool LWC_NAME(_contains)(const LWC_TYPE* lwc_self, LWC_NAME(_key_type) lwc_key) {
	return LWC_NAME(_lookup)(lwc_self, &lwc_key) != NULL;
}

/**
 * @brief Looks up a value by key.
 * @param[in] lwc_self Map to search.
 * @param[in] lwc_key Key to find.
 * @param[out] lwc_out Destination for the stored value.
 * @return true on success, false if the key is absent or lwc_out is NULL.
 * @note Failure leaves the output unchanged.
 */
static inline bool LWC_NAME(_find)(const LWC_TYPE* lwc_self, LWC_NAME(_key_type) lwc_key,
		LWC_ITEM_TYPE* lwc_out) {
	const LWC_NAME(_entry)* lwc_entry;

	if(lwc_out == NULL)
		return false;

	lwc_entry = LWC_NAME(_lookup)(lwc_self, &lwc_key);
	if(lwc_entry == NULL)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->entries, lwc_self->capacity, lwc_out);
	LWC_DEBUG_CHECK_OUTPUT(lwc_self->table.buckets, lwc_self->table.bucket_count, lwc_out);
	*lwc_out = lwc_entry->value;
	return true;
}

/**
 * @brief Removes the mapping for a key.
 * @param[in,out] lwc_self Map to update.
 * @param[in] lwc_key Key to remove.
 * @param[out] lwc_out Destination for the removed value, or NULL to discard it.
 * @return true on success, false if the key is absent.
 * @note Failure leaves the map and output unchanged. A removed slot can be reused immediately.
 */
static inline bool LWC_NAME(_remove)(LWC_TYPE* lwc_self, LWC_NAME(_key_type) lwc_key,
		LWC_ITEM_TYPE* lwc_out) {
	LWC_NAME(_entry)* lwc_entry = LWC_NAME(_lookup)(lwc_self, &lwc_key);

	if(lwc_entry == NULL)
		return false;

	LWC_DEBUG_CHECK_OUTPUT(lwc_self->entries, lwc_self->capacity, lwc_out);
	LWC_DEBUG_CHECK_OUTPUT(lwc_self->table.buckets, lwc_self->table.bucket_count, lwc_out);
	if(lwc_out != NULL)
		*lwc_out = lwc_entry->value;

	lwc_hashtable_unlink(&lwc_self->table, &lwc_entry->node);
	lwc_entry->node.next = lwc_self->free_head;
	lwc_self->free_head = &lwc_entry->node;
	return true;
}

/**
 * @brief Gets the capacity of the map.
 * @param[in] lwc_self Map to inspect.
 * @return The number of entry slots.
 */
static inline size_t LWC_NAME(_get_capacity)(const LWC_TYPE* lwc_self) {
	return lwc_self->capacity;
}

/**
 * @brief Gets the current number of buckets.
 * @param[in] lwc_self Map to inspect.
 * @return The bucket count.
 */
static inline size_t LWC_NAME(_get_bucket_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->table.bucket_count;
}

/**
 * @brief Counts the mappings.
 * @param[in] lwc_self Map to inspect.
 * @return The number of occupied slots.
 */
static inline size_t LWC_NAME(_get_count)(const LWC_TYPE* lwc_self) {
	return lwc_self->table.count;
}

/**
 * @brief Checks whether the map is empty.
 * @param[in] lwc_self Map to inspect.
 * @return true if the map contains no entries, false otherwise.
 */
static inline bool LWC_NAME(_is_empty)(const LWC_TYPE* lwc_self) {
	return lwc_self->table.count == 0;
}

/**
 * @brief Checks whether the map is full.
 * @param[in] lwc_self Map to inspect.
 * @return true if all slots are occupied, false otherwise.
 */
static inline bool LWC_NAME(_is_full)(const LWC_TYPE* lwc_self) {
	return lwc_self->table.count == lwc_self->capacity;
}

/**
 * @brief Initializes an iterator in ascending bucket order.
 * @param[in] lwc_self Map to traverse.
 * @param[out] lwc_iter Iterator to initialize.
 * @note Within each bucket the newest entry comes first.
 */
static inline void LWC_NAME(_get_iter)(const LWC_TYPE* lwc_self, LWC_NAME(_iter)* lwc_iter) {
	lwc_hashtable_get_iter(&lwc_self->table, &lwc_iter->iter);
}

/**
 * @brief Returns the next entry and advances the iterator.
 * @param[in,out] lwc_iter Iterator initialized by the generated get_iter function.
 * @return A read-only entry pointer or NULL when exhausted.
 * @note You may update values or remove the current entry by key before advancing.
 *       Other changes to the map invalidate the iterator.
 */
static inline const LWC_NAME(_entry)* LWC_NAME(_iter_next)(LWC_NAME(_iter)* lwc_iter) {
	return (const LWC_NAME(_entry)*)(const void*)lwc_hashtable_iter_next(&lwc_iter->iter);
}

#include "internal/key_end.h"
#undef LWC_TMPL_HASHMAP

#endif

#endif /* LWC_TMPL_GENERATE */
