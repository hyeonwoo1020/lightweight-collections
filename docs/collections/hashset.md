# Hash set

[All collections](../../README.md#collections) · [Node lifetime](../memory.md#node-lifetime) · [`hashset.h`](../../include/lwc/hashset.h) · [한국어](../ko/collections/hashset.md)

- **Embedded node** — `struct lwc_hashset_node`
- **Buckets** — For `LWC_HASHSET`, supply an array of at least one `struct lwc_hashset_node*` and keep its address and size fixed. [`LWC_HASHSET_DYNAMIC`](../templates.md#dynamic-storage) owns the buckets and rehashes automatically.
- **Collisions** — Separate chaining allows multiple items per bucket.
- **Keys** — Equal keys must have the same hash. Remove an item before changing its key, then reinsert it.
- **Traversal** — `LWC_FOREACH` visits buckets in ascending index order, newest item first within each bucket.
- **Removal during traversal** — You may remove the current item. Other structural changes [invalidate the iterator](../templates.md#iterator-invalidation).

## Typed API

```c
#include <lwc/hashset.h>

struct item {
	unsigned int key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>
```

- **Key** — `LWC_KEY_UINT(key)` selects the `unsigned int` member named `key`.
- **Hashing and comparison** — Generated functions call the key operations directly. The set stores no function pointers.

| Call | Behavior |
|---|---|
| `item_set_init(&set, buckets, bucket_count)` | Returns `true` on success or `false` if `buckets` is `NULL` or `bucket_count` is zero. |
| `item_set_get_bucket_count(&set)` | Returns the number of buckets. |
| `item_set_insert(&set, &one)` | Returns `true` on insertion. For a duplicate key, returns `false` and keeps the original item. |
| `item_set_find(&set, key)` | Returns the matching `struct item*` or `NULL`. |
| `item_set_remove(&set, &one)` | Unlinks the specified item. |

**[Collision example](../../examples/basic/src/hashset.c) with three buckets**

1. Insert keys `1` and `4`. Both map to bucket `1`, forming the chain `4 → 1`.
2. Find key `1` with `item_set_find(&set, 1)` and remove the returned item.
3. Traverse with `LWC_FOREACH`. Only key `4` remains.

## Built-in keys

- **Header** — [`<lwc/key.h>`](../../include/lwc/key.h), included by `<lwc/hashset.h>`, `<lwc/hashmap.h>`, `<lwc/rbtree.h>`, `<lwc/avltree.h>` and `<lwc/heap.h>`
- **Argument** — Name of the key member in the item or generated map entry

| Member type | Key macro |
|---|---|
| `int`, `unsigned int` | `LWC_KEY_INT`, `LWC_KEY_UINT` |
| `short`, `unsigned short` | `LWC_KEY_SHORT`, `LWC_KEY_USHORT` |
| `char`, `unsigned char` | `LWC_KEY_CHAR`, `LWC_KEY_UCHAR` |
| `int8_t`, `uint8_t` | `LWC_KEY_INT8`, `LWC_KEY_UINT8` |
| `int16_t`, `uint16_t` | `LWC_KEY_INT16`, `LWC_KEY_UINT16` |
| `int32_t`, `uint32_t` | `LWC_KEY_INT32`, `LWC_KEY_UINT32` |
| `int64_t`, `uint64_t` | `LWC_KEY_INT64`, `LWC_KEY_UINT64` |
| `const char*` | `LWC_KEY_STR` |

- **Order** — In trees and heaps, every built-in key defaults to ascending order (`_ASC`). For example, `LWC_KEY_UINT(key)` and `LWC_KEY_UINT_ASC(key)` are equivalent. Use `_DESC` for descending order, as in `LWC_KEY_UINT_DESC(key)` or `LWC_KEY_STR_DESC(name)`. The suffix has no effect on hash sets or hash maps.
- **Integers** — Cast to `size_t` for hashing and compare using the original type.
- **Fixed-width integers** — Available when `<stdint.h>` defines the corresponding type.
- **Strings** — Case-sensitive comparison by content. Keep the null-terminated string valid and unchanged while the item is linked.

## Custom keys

| Key definition | Collections | Equality test |
|---|---|---|
| `LWC_KEY_CUSTOM(type, member, compare_fn, hash_fn)` | Hash set, hash map, red-black tree, AVL tree and binary heap | `compare_fn(a, b) == 0` |
| `LWC_KEY_HASHED(type, member, hash_fn, equal_fn)` | Hash set and hash map | `equal_fn(a, b)` returns `true` |
| `LWC_KEY_ORDERED(type, member, compare_fn)` | Red-black tree, AVL tree and binary heap | `compare_fn(a, b) == 0` |

Declare the functions before including `<lwc/template.h>`. All take keys by value.
`compare_fn` returns a negative, zero or positive `int` when the first key precedes, equals or follows the second.
`equal_fn` returns `bool`. `hash_fn` takes one key and returns a `size_t`. Equal keys must have the same hash.

The [shared key test](../../test/unit/src/tmpl/custom_key.c) uses one key definition and a separate node for each collection.

```c
#define BINARY_KEY LWC_KEY_CUSTOM(struct binary_key, key, compare_key, hash_key)

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, hash_node, BINARY_KEY)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, tree_node, BINARY_KEY)
#include <lwc/template.h>
```

## Base API

1. Initialize the set with `lwc_hashset_init(&set, buckets, bucket_count)`.
2. Compute `index = hash % set.bucket_count`.
3. Follow `next` from `buckets[index]` to compare keys and check for duplicates.
4. Call `lwc_hashset_insert(&set, index, node)` to prepend the node. The function returns `false` if the index is out of range.

## Time complexity

| Operation | Average | Worst case |
|---|---|---|
| Initialize or clear | O(b) | O(b) |
| Insert or find by key using the typed API | O(1) | O(n) |
| Remove a known item | O(1) | O(1) |
| Traverse all buckets and items | O(b + n) | O(b + n) |

- **Notation** — `n` items and `b` buckets
- **Key operations** — O(1) hashing and comparison
- **Average lookup and insertion** — Well-distributed hashes and a bounded load factor
