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
#define LWC_HASHMAP_TMPL_INITIALIZER { LWC_HASHSET_INITIALIZER, NULL, 0, NULL }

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
 * @note The key definition names a member of the generated item_map_entry.
 *       The names node and value are reserved for its link and stored value.
 *       The value needs no embedded node or key.
 * @note Pass an array of item_map_bucket and an array of item_map_entry to
 *       item_map_init. LWC_FOREACH yields const entries.
 */
#define LWC_HASHMAP(map_type, value_type, key) \
	("lwc/tmpl/hashmap.h", map_type, value_type, (), key, 0)

#ifdef LWC_ENABLE_ALLOCATOR
/**
 * @brief Configures a hash map that grows its bucket and entry arrays automatically.
 * @param map_type Name of the map type and prefix for its functions.
 * @param value_type Assignable type stored in each entry.
 * @param key Built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM definition.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per type.
 * @note init(self, capacity) allocates one bucket per entry slot. Inserting a new
 *       key into a full map doubles both arrays. Growth takes O(n) for constant-time
 *       hashes and invalidates entry pointers and iterators. Removal and clear
 *       keep the arrays. Call fini(self) to release them.
 */
#define LWC_HASHMAP_DYNAMIC(map_type, value_type, key) \
	("lwc/tmpl/hashmap.h", map_type, value_type, (), key, 1)
#endif

#endif /* LWC_HASHMAP_H */
