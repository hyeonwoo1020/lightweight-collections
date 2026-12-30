# Hash map

[All collections](../../README.md#collections) · [`hashmap.h`](../../include/lwc/hashmap.h) · [한국어](../ko/collections/hashmap.md)

Pass the key and value separately. Each generated entry stores both, so the value needs no key or link. The second template argument is the exact type of `entry->value`. The [example](../../examples/src/hashmap.c) stores integer counts under string keys and a shared sensor pointer under keys `42` and `45`.

```c
#include <lwc/hashmap.h>

#define LWC_TEMPLATE LWC_HASHMAP(count_map, int, LWC_KEY_STR(key))
#include <lwc/template.h>

struct item {
	const char* name;
};

#define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item*, LWC_KEY_UINT(key))
#include <lwc/template.h>
```

- **Storage** — Supply `item_map_bucket buckets[3]` and `item_map_entry entries[2]` for three buckets and room for two keys. Keep both arrays at stable addresses. This fixed map allocates no memory. [`LWC_HASHMAP_DYNAMIC`](../templates.md#dynamic-storage) owns and grows both arrays.
- **Keys** — `LWC_KEY_UINT(key)` generates `entry->key`. The names `node` and `value` are reserved. Use [built-in keys](hashset.md#built-in-keys), `LWC_KEY_HASHED` or `LWC_KEY_CUSTOM`. The map copies each key by value. For string keys, keep the original string alive and unchanged while stored.
- **Values** — `insert` and `update` copy the supplied value. A pointer value may be `NULL`. The caller manages the pointed-to objects. Keep each object alive while any entry refers to it. Replacing a pointer never frees the previous object.
- **Outputs** — Use a separate variable of the stored type, such as `int count` or `struct item* item`. Both `find` and `remove` return `true` even for a stored `0` or `NULL`. A missing key returns `false` and leaves the output unchanged.

| Call | Behavior |
|---|---|
| `item_map_init(&map, buckets, 3, entries, 2)` | Initializes an empty map. Returns `false` for a `NULL` array or zero size, leaving the map and arrays unchanged. |
| `item_map_get_bucket_count(&map)` | Returns the number of buckets. |
| `item_map_insert(&map, 42, &sensor)` | Copies the value and returns `true`. A duplicate key or a full map returns `false` and preserves existing entries. |
| `item_map_update(&map, 42, &motor)` | Replaces only the value and returns `true`, even when full. A missing key returns `false` and leaves the map unchanged. |
| `item_map_contains(&map, 42)` | Returns `true` if the key exists, without copying the value. |
| `item_map_find(&map, 42, &item)` | Copies the stored pointer to `item` and returns `true`. A `NULL` output argument returns `false`. |
| `item_map_remove(&map, 42, &item)` | Copies the removed pointer to `item` and returns `true`. Pass `NULL` to discard it. The slot is immediately reusable. |
| `item_map_clear(&map)` | Empties the map and restores all slots. |
| `LWC_FOREACH(item_map, &map, entry)` | Yields a `const item_map_entry*` in ascending bucket order, newest first within each bucket. You may update values without changing the order or remove the current entry by key before advancing. |

With constant-time key operations and a bounded load factor, insertion, lookup, update and removal take O(1) on average for well-distributed hashes and O(n) in the worst case. Initialization and clearing take O(b) for b buckets. Traversing n entries takes O(b + n).
