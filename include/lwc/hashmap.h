/**
 * @file
 * @brief Fixed-capacity hash map with separate chaining.
 *
 * @note The caller supplies the bucket heads and the entry array. Keep both
 *       arrays at stable addresses and dedicated to this map while in use.
 *       The entry array determines capacity. Multiple keys can share a bucket.
 * @note Each entry stores a key by value and a non-NULL value pointer. Several
 *       keys may refer to the same object. Keep it alive until its last entry
 *       is removed. A pointer key is copied without copying its target.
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
 * @param value_type Type of the objects referenced by the map, or void.
 * @param key Built-in key, LWC_KEY_HASHED or LWC_KEY_CUSTOM definition.
 * @pre Define LWC_TEMPLATE at file scope and include lwc/template.h once per map type.
 * @code{.c}
 * #include <lwc/hashmap.h>
 *
 * struct item { int data; };
 *
 * #define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item, LWC_KEY_UINT(key))
 * #include <lwc/template.h>
 * @endcode
 * @note The key definition names a member of the generated item_map_entry.
 *       The names node and value are reserved for its link and value pointer.
 *       The value object needs no embedded node or key.
 * @note Pass an array of item_map_bucket and an array of item_map_entry to
 *       item_map_init. LWC_FOREACH yields const entries.
 */
#define LWC_HASHMAP(map_type, value_type, key) \
	("lwc/tmpl/hashmap.h", map_type, value_type, (), key)

#endif /* LWC_HASHMAP_H */
