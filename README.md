# lightweight-collections

> [!IMPORTANT]
> **This project has not yet been released.** The public API may change during development, and backward compatibility is not guaranteed.
>
> **이 프로젝트는 아직 정식 릴리스 전입니다.** 개발 과정에서 공개 API가 변경될 수 있으며, 하위 호환성을 보장하지 않습니다.

[English](#english) | [한국어](#한국어)

## English

[Quick start](#quick-start) · [Templates](#collection-templates) · [Dynamic storage](#dynamic-storage) · [Memory requirements](#memory-requirements) · [Node lifetime](#node-lifetime) · [Doubly linked list](#doubly-linked-list) · [Singly linked list](#singly-linked-list) · [N-ary tree](#n-ary-tree) · [Hash set](#hash-set) · [Hash map](#hash-map) · [Red-black tree](#red-black-tree) · [AVL tree](#avl-tree) · [Binary heap](#binary-heap) · [Queue and stack](#queue-and-stack) · [Ring buffer](#ring-buffer) · [Deque and array list](#deque-and-array-list) · [Range set](#range-set) · [Bitmap](#bitmap) · [Memory pool](#memory-pool) · [String interning](#string-interning) · [Build and test](#build-and-test)

- **Library** — `lwc`, lightweight data structures for C
- **Target platforms** — Embedded systems, Linux, Windows
- **Requirements** — C99 or later and standard C headers, including `<stdint.h>`
- **Storage** — Callers supply storage by default. [Dynamic templates](#dynamic-storage) can manage arrays or individual range nodes for you.
- **Insertion and removal** — The default build needs no dynamic allocation. Array-backed collections copy each supplied value into a slot. String interning allocates one copy per distinct string.
- **License** — [MIT](LICENSE)

| Collection | Public header | Examples |
|---|---|---|
| [Intrusive doubly linked list](#doubly-linked-list) | [`<lwc/linkedlist.h>`](include/lwc/linkedlist.h) | [Basic operations](examples/src/linkedlist.c) |
| [Intrusive singly linked list](#singly-linked-list) | [`<lwc/forwardlist.h>`](include/lwc/forwardlist.h) | [Job queue](examples/src/forwardlist.c) |
| [Intrusive N-ary tree](#n-ary-tree) | [`<lwc/tree.h>`](include/lwc/tree.h) | [Device hierarchy](examples/src/tree.c) |
| [Intrusive hash set](#hash-set) | [`<lwc/hashset.h>`](include/lwc/hashset.h) | [Collisions and 12-byte keys](examples/src/hashset.c) |
| [Hash map](#hash-map) | [`<lwc/hashmap.h>`](include/lwc/hashmap.h) | [Integer counts and shared object pointers](examples/src/hashmap.c) |
| [Intrusive red-black tree](#red-black-tree) | [`<lwc/rbtree.h>`](include/lwc/rbtree.h) | [Range search and removal](examples/src/rbtree.c) |
| [Intrusive AVL tree](#avl-tree) | [`<lwc/avltree.h>`](include/lwc/avltree.h) | [Score thresholds](examples/src/avltree.c) |
| [Intrusive binary heap](#binary-heap) | [`<lwc/heap.h>`](include/lwc/heap.h) | [Timer deadlines](examples/src/heap.c) |
| [FIFO queue](#queue-and-stack) | [`<lwc/queue.h>`](include/lwc/queue.h) | [Event processing](examples/src/queue.c) |
| [LIFO stack](#queue-and-stack) | [`<lwc/stack.h>`](include/lwc/stack.h) | [Undo history](examples/src/stack.c) |
| [Ring buffer](#ring-buffer) | [`<lwc/ringbuffer.h>`](include/lwc/ringbuffer.h) | [Recent events](examples/src/ringbuffer.c) |
| [Double-ended queue](#deque-and-array-list) | [`<lwc/deque.h>`](include/lwc/deque.h) | [Job scheduling](examples/src/deque.c) |
| [Array list](#deque-and-array-list) | [`<lwc/arraylist.h>`](include/lwc/arraylist.h) | [Device removal](examples/src/arraylist.c) |
| [Range set](#range-set) | [`<lwc/rangeset.h>`](include/lwc/rangeset.h) | [Packet reception](examples/src/rangeset.c) |
| [Fixed-size bitmap](#bitmap) | [`<lwc/bitmap.h>`](include/lwc/bitmap.h) | [Channel flags](examples/src/bitmap.c) |
| [Fixed-size memory pool](#memory-pool) | [`<lwc/mempool.h>`](include/lwc/mempool.h) | [Block reuse](examples/src/mempool.c) |
| [String interning](#string-interning) | [`<lwc/strintern.h>`](include/lwc/strintern.h) | [Shared topic names](examples/src/strintern.c) |

### Quick start

- **File** — `main.c` in the repository root
- **Operations** — Append two items, then print and remove each one during traversal

```c
#include <lwc/linkedlist.h>

#include <stdio.h>

struct item {
	int value;
	struct lwc_linkedlist_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>

int main(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);

	LWC_FOREACH(item_list, &list, item) {
		printf("%d\n", item->value);
		item_list_remove(&list, item);
	}

	return 0;
}
```

**Compile and run**

```sh
cc -std=c99 -Iinclude main.c src/linkedlist.c -o demo
./demo
```

**Expected output**

```text
1
2
```

### Collection templates

1. Include the collection's public header.
2. Define the item type, or choose the bit count for a bitmap. Only intrusive collections require an embedded node.
3. At file scope, define `LWC_TEMPLATE` using one of the macros below.
4. Include [`<lwc/template.h>`](include/lwc/template.h) to generate the collection type and functions. All templates except bitmaps and memory pools provide iterators. Memory pools provide a block type.

| Macro | Arguments in order |
|---|---|
| `LWC_LINKEDLIST` | List type, item type, node member |
| `LWC_FORWARDLIST` | List type, item type, node member |
| `LWC_TREE` | Tree type, item type, node member |
| `LWC_HASHSET` | Set type, item type, node member, key definition |
| `LWC_HASHMAP` | Map type, value type, key definition |
| `LWC_RBTREE` | Tree type, item type, node member, key definition |
| `LWC_AVLTREE` | Tree type, item type, node member, key definition |
| `LWC_HEAP` | Heap type, item type, node member, key definition |
| `LWC_QUEUE` | Queue type, item type |
| `LWC_STACK` | Stack type, item type |
| `LWC_RINGBUFFER` | Buffer type, item type |
| `LWC_DEQUE` | Deque type, item type |
| `LWC_ARRAYLIST` | List type, item type |
| `LWC_RANGESET`, `LWC_RANGESET_BITMAP`, `LWC_RANGESET_RBTREE`, `LWC_RANGESET_AVLTREE` | Set type, integer type |
| `LWC_BITMAP` | Bitmap type, number of bits |
| `LWC_MEMPOOL` | Pool type, item type |

- **Multiple types** — Repeat steps 3 and 4 for each type. The header undefines `LWC_TEMPLATE` after each inclusion.
- **Syntax** — Omit the trailing semicolon on both `#define` and `#include` lines.
- **Typed API** — The collection type supplies the function prefix. In the quick start, `item_list_*` functions work with `struct item*`.
- **Array-backed collections** — The fixed-capacity queues, stacks, ring buffers, deques and array lists are header-only. The second template argument is the exact type stored in each slot. See [array element types](#array-element-types).
- **Base API** — `lwc_linkedlist_*`, `lwc_forwardlist_*`, `lwc_tree_*`, `lwc_hashset_*`, `lwc_rbtree_*`, `lwc_avltree_*` and `lwc_heap_*` operate directly on node pointers. `lwc_mempool_*` manages fixed-size blocks in a byte buffer.
- **At declaration** — `*_INITIALIZER` sets every pointer to `NULL` and every integer to `0`. Use `LWC_LINKEDLIST_INITIALIZER` for `struct lwc_linkedlist` and `LWC_LINKEDLIST_TMPL_INITIALIZER` for the generated `item_list` type.
- **Before use** — `*_init` prepares the collection for use. Linked lists, trees and bitmaps already represent valid empty collections after zero initialization. Collections that require external storage need a successful `*_init` call first. For example, `LWC_QUEUE_TMPL_INITIALIZER` leaves the queue with zero capacity until `event_queue_init(&queue, items, 3)` supplies three slots.

#### Array element types

The queue, stack, ring buffer, deque and array list examples each run `examples_int()` followed by `examples_struct_pointer()`.

For the fixed-capacity templates with an assignable type `T`, supply `T items[N]` and pass a `T` to each insertion. This works for integers, structures and pointers, including `void*`. The caller owns the array and any objects referenced by pointers.

| Queue template | Storage | Push | Lookup | Pop |
|---|---|---|---|---|
| [`LWC_QUEUE(int_queue, int)`](examples/src/queue.c) | `int items[2]` | `int_queue_push(&queue, 0)` | `int_queue_get_first(&queue, &value)` | `int_queue_pop(&queue, &value)` |
| [`LWC_QUEUE(event_queue, struct event*)`](examples/src/queue.c) | `struct event* items[2]` | `event_queue_push(&queue, &event)` | `event_queue_get_first(&queue, &item)` | `event_queue_pop(&queue, &item)` |

Use a separate output variable of type `T` for lookups and removals. The examples above use `int value` and `struct event* item`.

- **Lookup** — `get_first`, `get_last`, `get_top` and `get_at` copy the stored value to the output and return `true` without removing the entry. A stored `0` or `NULL` is a valid result. If the entry is missing or the output argument is `NULL`, the call returns `false` and leaves any supplied output unchanged.
- **Removal** — `pop` and `remove` operations return `true` on success and copy the removed value to the output. Pass `NULL` to discard the value. Failure returns `false` and leaves the collection and output unchanged.
- **Traversal** — `LWC_FOREACH` provides a slot address (`T*`), such as `int*` or `struct event**`. Writing through it updates the stored value. After a change, the slot may be unused or hold a different value.
- **Migration** — To keep storing pointers, change the item type from `T` to `T*`, including `void` to `void*`. Pass the output address as the last argument to element getters and check the returned `bool`. Change `item = event_queue_pop(&queue)` to `event_queue_pop(&queue, &item)` and check its result. For [ring buffers](#ring-buffer), rename three-argument `push` calls to `push_force` and invert any check for eviction. An overwrite now returns `false`.

#### Dynamic storage

Build with `-DLWC_ENABLE_ALLOCATOR=ON` and link `lwc::lwc`. The `_DYNAMIC` variants use the same headers, macro arguments and zero initializers as the original templates. Give each type a distinct name to use both forms in one file.

Most dynamic templates take a positive size in `init(self, initial_capacity)`. The sorted range array takes `init(self, initial_capacity, first, last)`. Bitmap and tree range sets take `init(self, first, last)`.

| Template | Allocation and growth |
|---|---|
| `LWC_QUEUE_DYNAMIC`, `LWC_STACK_DYNAMIC` | `push` doubles the array. |
| `LWC_DEQUE_DYNAMIC`, `LWC_ARRAYLIST_DYNAMIC` | Inserting at either end or at a valid list index doubles the array. |
| `LWC_RANGESET_DYNAMIC` | A new range or a split doubles the array if needed. Bitmap insertion grows it once to the larger of twice the capacity and the final range count. |
| `LWC_RANGESET_BITMAP_DYNAMIC` | Allocates all words once in `init`. |
| `LWC_RANGESET_RBTREE_DYNAMIC`, `LWC_RANGESET_AVLTREE_DYNAMIC` | Each separate range or split allocates one node. Merging, removal and `clear` release unused nodes immediately. |
| `LWC_HEAP_DYNAMIC` | `insert` doubles the node pointer array and preserves item addresses. |
| `LWC_HASHSET_DYNAMIC` | A new key doubles the bucket count before the load factor would exceed one. |
| `LWC_HASHMAP_DYNAMIC` | A new key doubles both the bucket count and entry capacity. |
| `LWC_RINGBUFFER_DYNAMIC` | `push` returns `false` and `push_force` overwrites the oldest entry. Only this type provides `resize(self, capacity)`. |

- **Migration** — Remove explicit `resize` calls for queues, stacks, deques, array lists and heaps. Check the insertion result. Where available, `is_full` reports whether all current slots are occupied. A growing collection can still accept another entry.
- **Failure** — Size overflow or allocation failure returns `false`. The collection stays unchanged except for [range set bitmap insertion](#range-set), which keeps partial results. Duplicate keys and invalid insertion indices fail before allocation.
- **Growth** — Copying or rehashing n entries takes O(n) time for constant-time key operations. Old and new arrays coexist during growth. Growth invalidates iterators, slot addresses and map entry pointers. Removal and `clear` never shrink the array.
- **Ring buffer** — Explicit resizing preserves count and order. Equal capacity succeeds without allocation. Missing storage, zero capacity, a size below the count, overflow or allocation failure returns `false` without changes.
- **Ownership** — The caller retains the collection object, intrusive items and objects referenced by pointers. Keep the [allocator](#allocator-configuration) unchanged and avoid shallow copies while storage is live. Call `fini(self)` before reinitializing or discarding a collection. It releases all owned storage and restores the zero initializer. Repeated calls are safe.

Dynamic hash sets and maps use `initial_capacity` as the initial bucket count. Both expose `get_bucket_count`. A dynamic map's entry capacity equals its bucket count. Multiple keys can share a bucket.

### Memory requirements

The table shows how much memory one collection needs with GCC's default x86 layouts. The first term is the size of the collection object. The other terms cover embedded nodes, arrays and buffers. Allocator overhead is excluded. Use `sizeof` on your target to account for differences in pointer size, alignment and padding.

- **N** — Number of live nodes, including the root of a tree. Dynamic range trees have one node per stored range.
- **C** — Capacity in slots, bits or blocks. The full array is required even when the collection is empty.
- **E** — Bytes per array element, `sizeof(items[0])`.
- **B** — Number of buckets in the hash set, hash map or string intern table.
- **S** — Bytes per pool block. Use the generated block size, such as `sizeof(job_pool_block)`, or the `block_size` passed to `lwc_mempool_init`.
- **T** — Total bytes in the `N` distinct interned strings, including one terminator per string. Allocator overhead is excluded.

| Collection | 32-bit x86 (bytes) | x86-64 (bytes) |
|---|---|---|
| Doubly linked list | `12 + 8 × N` | `24 + 16 × N` |
| Singly linked list | `12 + 4 × N` | `24 + 8 × N` |
| N-ary tree | `4 + 20 × N` | `8 + 40 × N` |
| Hash set | `12 + 8 × N + 4 × B` | `24 + 16 × N + 8 × B` |
| Hash map with `unsigned int` keys and pointer values | `24 + 16 × C + 4 × B` | `48 + 32 × C + 8 × B` |
| Red-black tree | `8 + 16 × N` | `16 + 32 × N` |
| AVL tree | `8 + 16 × N` | `16 + 32 × N` |
| Binary heap | `12 + 4 × N + 4 × C` | `24 + 8 × N + 8 × C` |
| Queue | `16 + E × C` | `32 + E × C` |
| Stack | `12 + E × C` | `24 + E × C` |
| Ring buffer | `16 + E × C` | `32 + E × C` |
| Deque | `16 + E × C` | `32 + E × C` |
| Array list | `12 + E × C` | `24 + E × C` |
| Range array (`uint32_t` endpoints) | `20 + 8 × C` | `32 + 8 × C` |
| Bitmap range set (`uint32_t` endpoints, C allowed integers) | `20 + 4 × ⌈C / 32⌉` | `32 + 4 × ⌈C / 32⌉` |
| Fixed red-black or AVL range tree (`uint32_t` endpoints) | `20 + 24 × C` | `32 + 40 × C` |
| Dynamic red-black or AVL range tree (`uint32_t` endpoints) | `16 + 24 × N` | `24 + 40 × N` |
| Bitmap | `4 × ⌈C / 32⌉` | `4 × ⌈C / 32⌉` |
| Memory pool | `4 + C × S` | `8 + C × S` |
| String intern table | `12 + 8 × B + 28 × N + T` | `24 + 16 × B + 48 × N + T` |

To include the items themselves, count each object once. Allow extra space for any active iterators.

- **Intrusive collections** — Replace the term containing `N` with `N × sizeof(your_item_type)` to include the node, payload and padding. Keep the bucket array term for hash sets and the node pointer array term for heaps.
- **Hash maps** — The entry array takes `C × sizeof(item_map_entry)` bytes, including both keys and values. For pointer keys or values, add the size of each distinct object they reference.
- **Queues, stacks, ring buffers, deques and array lists** — The array already includes the values. For pointers, add the size of each distinct object they reference.
- **Memory pools** — The blocks already include space for the items.

**Examples on x86-64**

- The [quick start](#quick-start) uses 24 bytes for `item_list` and 24 bytes for each `struct item`. The list and its two items total 72 bytes. Each item already includes its 16-byte node.
- A 100-slot queue of `int` values needs `32 + 4 × 100 = 432` bytes. For `int*`, the queue and array need `32 + 8 × 100 = 832` bytes, plus the referenced integers.

### Node lifetime

- **Ownership** — Keep linked items at stable addresses. Unlink each item from every collection before freeing it.
- **Membership** — Insert only unlinked nodes. To link one item into multiple collections at once, use one node per collection.
- **Removal** — `remove` unlinks an item that belongs to the collection without freeing it.
- **Clearing** — `clear` empties the collection and invalidates its iterators. Do not follow stale links or remove a node again until you reinsert it.

### Doubly linked list

- **Embedded node** — `struct lwc_linkedlist_node`
- **Positional insertion** — The reference item for `insert_before` or `insert_after` must belong to the list.
- **Traversal** — [`LWC_FOREACH`](include/lwc/foreach.h) saves the next node before visiting the current item.
- **Removal during traversal** — You may remove the current item. Keep the saved node alive and linked until traversal resumes.
- **Clearing** — `clear` resets `head`, `tail` and `count`.

| Operation | Time for n items |
|---|---|
| Initialize, clear, get the count or check for an empty list | O(1) |
| Get, insert or remove an item at either end | O(1) |
| Insert before or after a known item, or remove it | O(1) |
| Move to the previous or next item | O(1) |
| Traverse the list or search by value | O(n) |

### Singly linked list

```c
#include <lwc/forwardlist.h>

struct job {
    const char* name;
    struct lwc_forwardlist_node node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(job_queue, struct job, node)
#include <lwc/template.h>
```

- **Storage** — Each embedded node stores one `next` pointer. The list keeps `head`, `tail` and `count`.
- **Position** — The reference item for `insert_after` or `remove_after` must belong to the list.
- **Traversal** — `LWC_FOREACH` visits items from head to tail. You may remove the current item. Keep the saved successor linked and alive until traversal resumes.

| Operation | Behavior | Worst-case time |
|---|---|---|
| `init`, `clear` | Reset both endpoints and the count. Existing node links stay untouched. | O(1) |
| `add_first`, `add_last` | Insert at the head or tail. | O(1) |
| `insert_after` | Insert immediately after the reference item. | O(1) |
| `remove_first` | Return the removed head or `NULL` for an empty list. | O(1) |
| `remove_after` | Return the removed successor or `NULL` at the tail. | O(1) |
| `remove` | Find and unlink the specified item if present. | O(n) |
| `get_first`, `get_last`, `get_next` | Return the requested item or `NULL` if absent. | O(1) |
| `get_count`, `is_empty` | Get the item count or check for an empty list. | O(1) |

**[Job queue example](examples/src/forwardlist.c)** — Start with `sample → log → send`. Call `job_queue_remove_after(&queue, &sample)` to cancel `log`, then insert `encode` after `sample`. Repeated calls to `job_queue_remove_first` return `sample`, `encode` and `send` in order.

### N-ary tree

```c
#include <lwc/tree.h>

struct device {
    const char* name;
    struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(device_tree, struct device, node)
#include <lwc/template.h>
```

The tree stores one root pointer. Each node stores its parent, first and last children, and previous and next siblings. A parent may have any number of children in caller-defined order.

1. Initialize the tree with `device_tree_init(&tree)`. Initialize each new node with `{0}` or `device_tree_init_node(&item)`.
2. Set the root with `device_tree_set_root(&tree, &board)`. Append a child with `device_tree_add_last_child(&tree, &board, &bus)`.
3. To move the bus and all its devices, call `device_tree_detach(&tree, &bus)`, then attach `bus` to a parent in the destination tree or set it as the root of an empty tree. Reinitializing `bus` would discard its child links.

| Operation | Behavior | Time |
|---|---|---|
| `set_root` | Accept a detached node or subtree in an empty tree. | O(1) |
| `add_first_child`, `add_last_child` | Prepend or append a child to the specified parent. | O(1) |
| `insert_before`, `insert_after` | Insert a sibling next to the specified child. | O(1) |
| `detach` | Unlink the whole subtree. Detaching the root empties the tree. | O(1) |
| `get_root`, `get_parent`, `get_first_child`, `get_last_child`, `get_prev_sibling`, `get_next_sibling` | Return the requested item or `NULL` if absent. | O(1) |
| `is_empty`, `is_leaf` | Check for an empty tree or a node without children. | O(1) |
| `get_depth` | Count parent links to the root. The root has depth zero. | O(h) |
| `get_count` | Visit all n items, including the root. | O(n) |
| `clear` | Drop the root pointer and leave all links untouched. Reinitialize nodes before individual reuse. | O(1) |

- **Membership** — The parent, reference sibling or node to detach must belong to the specified tree. The caller must detach another tree's root before inserting it here. The library does not walk ancestors to verify membership.
- **Insertion** — Returns `false` without changes for an occupied root slot, a sibling of the root, or an incoming node that has a parent or is already this tree's root.
- **Traversal** — `LWC_FOREACH` visits parents before children. For postorder, call `device_tree_get_postorder_iter(&tree, &iter)` and advance with `device_tree_iter_next(&iter)`. Only postorder permits detaching the current item. Other structural changes invalidate iterators.
- **Subtrees** — `device_tree_get_subtree_iter(&bus, LWC_TREE_PREORDER, &iter)` visits only the bus and its descendants. Use `LWC_TREE_POSTORDER` to visit the bus last. Both orders visit children from first to last in O(n) time and O(1) extra space for n visited items, without recursion.

**[Device hierarchy example](examples/src/tree.c)** — Start devices in the order `board → i2c → sensor → spi → flash`. Stop and detach them in the order `sensor → i2c → flash → spi → board`.

### Hash set

- **Embedded node** — `struct lwc_hashset_node`
- **Buckets** — For `LWC_HASHSET`, supply an array of at least one `struct lwc_hashset_node*` and keep its address and size fixed. [`LWC_HASHSET_DYNAMIC`](#dynamic-storage) owns the buckets and rehashes automatically.
- **Collisions** — Separate chaining allows multiple items per bucket.
- **Keys** — Equal keys must have the same hash. Remove an item before changing its key, then reinsert it.
- **Traversal** — `LWC_FOREACH` visits buckets in ascending index order, newest item first within each bucket.
- **Removal during traversal** — You may remove the current item. Other changes to the set invalidate the iterator.

#### Typed API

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
| `item_set_insert(&set, &item)` | Returns `true` on insertion. For a duplicate key, returns `false` and keeps the original item. |
| `item_set_find(&set, key)` | Returns the matching `struct item*` or `NULL`. |
| `item_set_remove(&set, &item)` | Unlinks the specified item. |

**[Collision example](examples/src/hashset.c) with three buckets**

1. Insert keys `1` and `4`. Both map to bucket `1`, forming the chain `4 → 1`.
2. Find key `1` with `item_set_find(&set, 1)` and remove the returned item.
3. Traverse with `LWC_FOREACH`. Only key `4` remains.

#### Built-in keys

- **Header** — [`<lwc/key.h>`](include/lwc/key.h), included by `<lwc/hashset.h>`, `<lwc/hashmap.h>`, `<lwc/rbtree.h>`, `<lwc/avltree.h>` and `<lwc/heap.h>`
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

#### Custom keys

| Key definition | Collections | Equality test |
|---|---|---|
| `LWC_KEY_CUSTOM(type, member, compare_fn, hash_fn)` | Hash set, hash map, red-black tree, AVL tree and binary heap | `compare_fn(a, b) == 0` |
| `LWC_KEY_HASHED(type, member, hash_fn, equal_fn)` | Hash set and hash map | `equal_fn(a, b)` returns `true` |
| `LWC_KEY_ORDERED(type, member, compare_fn)` | Red-black tree, AVL tree and binary heap | `compare_fn(a, b) == 0` |

Declare the functions before including `<lwc/template.h>`. All take keys by value.
`compare_fn` returns a negative, zero or positive `int` when the first key precedes, equals or follows the second.
`equal_fn` returns `bool`. `hash_fn` takes one key and returns a `size_t`. Equal keys must have the same hash.

The [shared key test](test/unit/src/tmpl/custom_key.c) uses one key definition and a separate node for each collection.

```c
#define BINARY_KEY LWC_KEY_CUSTOM(struct binary_key, key, compare_key, hash_key)

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, hash_node, BINARY_KEY)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, tree_node, BINARY_KEY)
#include <lwc/template.h>
```

**Migration** — If you passed `hash_fn` and `equal_fn` to `LWC_KEY_CUSTOM`, change only the macro name to `LWC_KEY_HASHED`, as in the [12-byte key example](examples/src/hashset.c). For direct calls to the removed helpers `lwc_equal_str(a, b)` and `LWC_KEY_EQUAL_INTEGER(a, b)`, use `strcmp(a, b) == 0` and `a == b` respectively.

#### Base API

1. Initialize the set with `lwc_hashset_init(&set, buckets, bucket_count)`.
2. Compute `index = hash % set.bucket_count`.
3. Follow `next` from `buckets[index]` to compare keys and check for duplicates.
4. Call `lwc_hashset_insert(&set, index, node)` to prepend the node. The function returns `false` if the index is out of range.

#### Time complexity

| Operation | Average | Worst case |
|---|---|---|
| Initialize or clear | O(b) | O(b) |
| Insert or find by key using the typed API | O(1) | O(n) |
| Remove a known item | O(1) | O(1) |
| Traverse all buckets and items | O(b + n) | O(b + n) |

- **Notation** — `n` items and `b` buckets
- **Key operations** — O(1) hashing and comparison
- **Average lookup and insertion** — Well-distributed hashes and a bounded load factor

### Hash map

Pass the key and value separately. Each generated entry stores both, so the value needs no key or link. The second template argument is the exact type of `entry->value`. The [example](examples/src/hashmap.c) stores integer counts under string keys and a shared sensor pointer under keys `42` and `45`.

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

- **Storage** — Supply `item_map_bucket buckets[3]` and `item_map_entry entries[2]` for three buckets and room for two keys. Keep both arrays at stable addresses. This fixed map allocates no memory. [`LWC_HASHMAP_DYNAMIC`](#dynamic-storage) owns and grows both arrays.
- **Keys** — `LWC_KEY_UINT(key)` generates `entry->key`. The names `node` and `value` are reserved. Use [built-in keys](#built-in-keys), `LWC_KEY_HASHED` or `LWC_KEY_CUSTOM`. The map copies each key by value. For string keys, keep the original string alive and unchanged while stored.
- **Values** — `insert` and `update` copy the supplied value. A pointer value may be `NULL`. The caller manages the pointed-to objects. Keep each object alive while any entry refers to it. Replacing a pointer never frees the previous object.
- **Outputs** — Use a separate variable of the stored type, such as `int count` or `struct item* item`. Both `find` and `remove` return `true` even for a stored `0` or `NULL`. A missing key returns `false` and leaves the output unchanged.
- **Migration** — To keep storing pointers, change the second argument from `T` to `T*`, including `void` to `void*`. Pass the output address to `find` and `remove` and check their return values. Use `contains` when you only need to know whether a key exists.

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

### Red-black tree

```c
#include <lwc/rbtree.h>

struct item {
    unsigned int key;
    struct lwc_rbtree_node node;
};

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **Storage** — Initialize an empty tree with `item_tree_init(&tree)`. The tree stores a root pointer and a count. Each embedded node stores its parent, children and color.
- **Keys** — All [built-in keys](#built-in-keys) work with trees. Remove an item before changing its key, then reinsert it.
- **Custom order** — Use `LWC_KEY_ORDERED(type, member, compare_fn)` for a tree alone or [`LWC_KEY_CUSTOM`](#custom-keys) to share a key definition with a hash set.
- **Search order** — The key comparator defines “less” and “greater”. In descending numeric order, `find_less` returns the nearest larger number.
- **Traversal** — `LWC_FOREACH` visits items in key order. You may remove the current item. Other changes invalidate the iterator.

| Call | Behavior |
|---|---|
| `item_tree_insert(&tree, &item)` | Returns `true` on insertion. Equal keys return `false` and leave the original item in place. |
| `item_tree_remove(&tree, &item)` | Unlinks the specified item and rebalances the tree. |
| `item_tree_find(&tree, key)` | Returns the matching item or `NULL`. |
| `item_tree_find_less(&tree, key)` | Returns the last item with a key < `key`, or `NULL`. |
| `item_tree_find_less_equal(&tree, key)` | Returns the last item with a key ≤ `key`, or `NULL`. |
| `item_tree_find_greater_equal(&tree, key)` | Returns the first item with a key ≥ `key`, or `NULL`. |
| `item_tree_find_greater(&tree, key)` | Returns the first item with a key > `key`, or `NULL`. |
| `item_tree_get_first(&tree)`, `item_tree_get_last(&tree)` | Return the first or last item, or `NULL` if empty. |
| `item_tree_get_prev(&item)`, `item_tree_get_next(&item)` | Return the previous or next item, or `NULL` at the boundary. |

**[Range example](examples/src/rbtree.c)** — Insert `30, 10, 40, 20`. To visit keys in `[15, 30]`, start at `find_greater_equal(15)` and follow `get_next` until reaching `find_greater(30)`. This visits `20` and `30` and stops before `40`. In descending order, start at `find_greater_equal(30)` and stop before `find_greater(15)` to visit `30` then `20`.

**Base API** — Start with `parent = NULL` and `link = &tree.root`. While `*link` is non-NULL, set `parent = *link`, compare keys, reject duplicates and choose `&parent->left` or `&parent->right` as the next link. At the empty link, call `lwc_rbtree_insert(&tree, parent, link, node)`.

**Worst-case time** — With constant-time comparisons, insertion, removal, lookup, bounds and individual navigation steps take O(log n). Visiting k consecutive items starting at a bound takes O(log n + k). A full traversal takes O(n). Initialization, clearing, counting and checking for emptiness take O(1).

### AVL tree

```c
#include <lwc/avltree.h>

struct item {
    unsigned int key;
    struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **API** — The generated `item_tree_*` functions, key definitions and traversal rules match the [red-black tree](#red-black-tree). You may remove the current item during `LWC_FOREACH`. The base API uses the `lwc_avltree_*` prefix.
- **Balance** — Each node stores its parent, children and a signed balance factor (right subtree height minus left subtree height). After insertion or removal, the factor is −1, 0 or 1 at every node.
- **Cost** — With constant-time comparisons, insertion, removal and lookup take O(log n) worst-case time. Updates follow parent links and use O(1) extra space. A full traversal takes O(n) time.

**[Score thresholds](examples/src/avltree.c)** — Insert Bronze at 0, Silver at 100 and Gold at 200. For a score of 150, `find_less_equal` returns Silver and `find_greater` returns Gold, 50 points away. In descending order, `find_greater_equal(150)` finds Silver and traversal visits Gold, Silver and Bronze.

### Binary heap

```c
#include <lwc/heap.h>

struct timer {
    unsigned int deadline;
    struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(timer_heap, struct timer, node, LWC_KEY_UINT_ASC(deadline))
#include <lwc/template.h>
```

- **Storage** — Supply an array such as `struct lwc_heap_node* nodes[3]`. Its length limits the number of items. Keep the array alive at a fixed address. Each embedded node tracks its array index.
- **Order** — `LWC_KEY_UINT_ASC(deadline)` creates a min-heap that pops the earliest deadline first. `LWC_KEY_UINT_DESC(deadline)` creates a max-heap that pops the latest first. Equal priorities are allowed, with no guarantee of insertion order.
- **Traversal** — `LWC_FOREACH` visits occupied slots in array order. Any change to the heap invalidates the iterator. To process items in priority order, call `pop` repeatedly.

| Call | Behavior |
|---|---|
| `timer_heap_init(&heap, nodes, 3)` | Returns `false` for a null array or zero capacity. Otherwise initializes an empty heap and returns `true`. |
| `timer_heap_insert(&heap, &timer)` | Returns `true` on success. A full heap returns `false` and leaves the heap and timer unchanged. |
| `timer_heap_get_top(&heap)`, `timer_heap_pop(&heap)` | Both return the earliest timer or `NULL` if empty. Only `pop` removes it. |
| `timer_heap_remove(&heap, &timer)` | Cancels a specific timer in the heap. |
| `timer_heap_update(&heap, &timer)` | Restores heap order. Call immediately after changing one linked timer's deadline. |
| `timer_heap_clear(&heap)` | Resets the count, leaving old slots and indices untouched. Reinsert a timer before using its index again. |

**[Timer example](examples/src/heap.c)** — Schedule `sample`, `send` and `retry` at 10, 30 and 20 ms. Move `retry` to 5 ms and cancel `send`. The remaining timers pop in order, `retry` then `sample`. A max-heap pops the same timers in reverse order, `sample` then `retry`.

**Base API** — Pass a node comparator as the last argument to `lwc_heap_insert`, `lwc_heap_remove`, `lwc_heap_update` and `lwc_heap_pop`. It must return a negative value when the first node has higher priority, zero for a tie and a positive value otherwise. Use the same ordering throughout.

**Complexity** — With O(1) comparisons, insertion, removal, popping and priority updates take O(log n) worst-case time. Initialization, clearing, top, count, capacity and empty/full checks take O(1). Traversal takes O(n).

### Queue and stack

```c
#include <lwc/queue.h>
#include <lwc/stack.h>

struct event {
    int id;
};

#define LWC_TEMPLATE LWC_QUEUE(event_queue, struct event*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_STACK(event_stack, struct event*)
#include <lwc/template.h>
```

The queue uses a circular array. The stack stores entries in consecutive slots starting at index zero, with the top at `items[count - 1]` when nonempty. For the pointer types shown here, supply a separate array such as `struct event* items[3]` for each collection. All three slots are usable. Any positive capacity works.

| Operation | FIFO queue | LIFO stack |
|---|---|---|
| `push` | Append at the back | Push onto the top |
| `pop` | Remove the oldest entry | Remove the newest entry |
| Inspect without removing | `get_first`, `get_last` | `get_top` |
| `LWC_FOREACH` | Oldest to newest | Top to bottom |

- **Initialization** — `event_queue_init(&queue, items, 3)` initializes an empty queue. Both initializers return `false` for a NULL array or zero capacity and leave the collection unchanged.
- **Ownership** — Keep the array available. For the pointer examples, keep each object alive while referenced. Duplicate and null pointers are allowed.
- **Boundary cases** — `push` returns `false` when full. On an empty collection, `pop` and all element getters return `false` and leave the output unchanged.
- **State** — Both collections provide `get_count`, `get_capacity`, `is_empty` and `is_full`. `clear` discards all entries without writing to the slots.
- **Traversal** — Changes invalidate iterators. Traversal takes O(n) time. Each individual operation takes O(1).

**[Event queue](examples/src/queue.c)** — With two slots, pop `connect` from the full queue and retry pushing `close`. The queue now returns `send`, then `close`.

**[Undo stack](examples/src/stack.c)** — Push `insert`, `move` and `resize`. Undo the edits in reverse order with repeated calls to `pop`.

### Ring buffer

A ring buffer stores entries in a fixed-capacity circular array. Choose `push` to preserve existing entries or `push_force` to keep the most recent entries. In the [two-slot examples](examples/src/ringbuffer.c), `push` rejects `20` and keeps `[0, 10]`. Calling `push_force` with `close` on `[connect, send]` evicts `connect` and leaves `[send, close]`.

```c
#include <lwc/ringbuffer.h>

struct event {
    const char* name;
};

#define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event*)
#include <lwc/template.h>
```

Use `struct event* items[2]` with `event_buffer_init(&buffer, items, 2)`. Any positive capacity is valid. A NULL array or zero capacity returns `false` and leaves the buffer unchanged.

| Operation | Space available | Buffer full |
|---|---|---|
| `push(&buffer, item)` | Append and return `true`. | Reject the item and return `false`. The buffer stays unchanged. |
| `push_force(&buffer, item, &evicted)` | Append and return `true`. Leave `evicted` unchanged. | Copy the oldest value to `evicted`, replace it with the new item and return `false`. |

Both functions return **whether the buffer had room before insertion**. When they return `false`, `push` has rejected the item and `push_force` has already inserted it. Read `evicted` only when `push_force` returns `false`. Pass `NULL` for the last argument to discard the overwritten value.

| Operation | Behavior |
|---|---|
| `pop(&buffer, &item)` | Remove the oldest value and return `true`. If empty, leave `item` unchanged and return `false`. Pass `NULL` to discard the value. |
| `get_first`, `get_last`, `get_at` | Copy the oldest, newest or indexed value to the output and return `true`. Index zero is the oldest. Return `false` for a missing entry or a `NULL` output. |
| `get_count`, `get_capacity`, `is_empty`, `is_full` | Check the number of entries, capacity or occupancy. |
| `clear` | Discard all entries without writing to the slots. |
| `LWC_FOREACH` | Visit entries from oldest to newest. Any change invalidates iterators. |

Keep the array at a stable address. Duplicate pointers are allowed, so an overwritten pointer can still appear in the buffer. Keep each item alive until its last entry is gone. Individual operations take O(1) time and traversal takes O(n).

### Deque and array list

```c
#include <lwc/arraylist.h>
#include <lwc/deque.h>

struct job {
    int id;
};

#define LWC_TEMPLATE LWC_DEQUE(job_deque, struct job*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(job_list, struct job*)
#include <lwc/template.h>
```

The deque stores entries in a circular array. The array list keeps the first `count` slots contiguous. Both use zero-based indices and a fixed capacity.

- **Storage** — Supply a separate array for each collection. For example, declare `struct job* items[3]` to store three job pointers. Keep the array at a stable address and each item alive until its last entry is removed. Duplicate pointers are allowed.
- **Initialization** — `job_deque_init(&jobs, deque_items, 3)` and `job_list_init(&list, list_items, 3)` each start with all three slots available. A NULL array or zero capacity returns `false` and leaves the collection unchanged.
- **Insertion and replacement** — Return `true` on success. An invalid index or insertion into a full list or deque returns `false` and preserves all entries.
- **Lookup and removal** — With `struct job* job`, both `job_list_get_at(&list, 1, &job)` and `job_list_remove_at(&list, 1, &job)` copy the pointer at index 1 to `job` and return `true`. Only `remove_at` removes the entry. Both return `false` if the index is out of range.
- **State** — Both provide `get_count`, `get_capacity`, `is_empty` and `is_full`. `clear` empties the collection without writing to the array.
- **Traversal** — `LWC_FOREACH` visits entries from first to last in O(n) time. Changes invalidate iterators.

| Operation | Deque | Array list | Worst-case time |
|---|---|---|---|
| Insert at the front | `push_first` | `add_first` | O(1) for deque, O(n) for array list |
| Insert at the back | `push_last` | `add_last` | O(1) |
| Remove the first entry | `pop_first` | `remove_first` | O(1) for deque, O(n) for array list |
| Remove the last entry | `pop_last` | `remove_last` | O(1) |
| Inspect an entry | `get_first`, `get_last`, `get_at` | `get_first`, `get_last`, `get_at` | O(1) |
| Insert at an index from 0 through `count` | — | `insert_at(&list, index, item)` | O(n), O(1) at the end |
| Replace an existing entry, even when full | — | `set_at(&list, index, item)` | O(1) |
| Remove and preserve order | — | `remove_at(&list, index, &item)` | O(n) |
| Remove and fill the gap with the last entry | — | `swap_remove_at(&list, index, &item)` | O(1) |

**[Job deque](examples/src/deque.c)** — Append `sample` and `log`, then prepend `alarm`. Cancel `log` with `pop_last`. Two calls to `pop_first` retrieve `alarm` and `sample`, in that order.

**[Device array list](examples/src/arraylist.c)** — Start from `[led, fan, sensor, motor]` and remove index 1. The first removal saves `fan` for reinsertion. The second discards it. The remaining entries are `[led, sensor, motor]` with `remove_at` and `[led, motor, sensor]` with `swap_remove_at`.

### Range set

All four range sets track signed or unsigned integers within a closed interval `[first, last]`. They expose the same operations after initialization. The [packet reception example](examples/src/rangeset.c) uses two array slots for packets 0 through 9. Receiving packet 4 joins `[0, 3]` and `[5, 9]` into `[0, 9]`.

| Template | Fixed storage for `packet_set` | Best suited for |
|---|---|---|
| `LWC_RANGESET` | `packet_set_range ranges[N]` | Few ranges and sequential traversal |
| `LWC_RANGESET_BITMAP` | `uint32_t words[W]` | Bounded domains with frequent single-value updates or bitmap input |
| `LWC_RANGESET_RBTREE` | `packet_set_node nodes[N]` | Many separate ranges and frequent updates |
| `LWC_RANGESET_AVLTREE` | `packet_set_node nodes[N]` | Many separate ranges with AVL balancing |

For fixed storage, use `init(self, storage, length, first, last)`. Pass the array length in **elements**. N is the maximum number of simultaneous ranges. W must cover the domain with one bit per integer, rounded up to whole 32-bit words. The fixed array and bitmap are header-only. Both tree variants use the library's tree and memory pool functions. All variants share `LWC_RANGESET_TMPL_INITIALIZER` and have a [dynamic form](#dynamic-storage).

```c
#include <lwc/rangeset.h>

#define LWC_TEMPLATE LWC_RANGESET(packet_set, unsigned int)
#include <lwc/template.h>

int main(void) {
    packet_set received = LWC_RANGESET_TMPL_INITIALIZER;
    packet_set_range ranges[2];

    if(!packet_set_init(&received, ranges, 2, 0, 9))
        return 1;

    if(!packet_set_insert_range(&received, 0, 3))
        return 1;

    if(!packet_set_insert_range(&received, 5, 9))
        return 1;

    if(!packet_set_insert(&received, 4))
        return 1;

    return packet_set_is_complete(&received) ? 0 : 1;
}
```

- **Storage** — `init` starts with an empty set. Reversed bounds, missing storage and insufficient storage fail. `clear` keeps the bounds. Dynamic trees release all nodes on `clear`. Range sets no longer provide `get_capacity`.
- **Updates** — `insert` and `remove` take one integer. `insert_range` and `remove_range` include both endpoints. Adjacent or overlapping ranges merge. Removing the middle of a range splits it into two. Repeated updates succeed even when nothing changes.
- **Bitmap insertion** — `insert_bitmap(self, start, bitmap, capacity)` adds `start + i` for each set bit i. Pass a `const uint32_t*` and a positive **bit count**. Bit zero is the low bit of the first word, as in [`LWC_BITMAP`](#bitmap). Zero bits leave the set unchanged. Unused high bits in the last word are ignored. The [example](examples/src/rangeset.c) uses `0x3ef` with ten bits starting at 0 to insert both ranges above in one call.
- **Bitmap bounds** — A null bitmap, zero bit count or any part of the bit interval outside the configured bounds returns `false` without changes, even if the out-of-bounds bits are zero. Keep the input separate from the set and its storage.
- **Partial bitmap insertion** — `insert_bitmap` merges runs that touch existing ranges first, then uses available slots for separate runs in ascending order. If space runs out or growth fails, it keeps these results and returns `false`. For example, adding 2, 5 and 7 to `[1, 1] [3, 3]` in two slots leaves `[1, 3] [5, 5]`. Retrying with the same bitmap after more space becomes available adds 7. Bitmap-backed sets already have space for every valid input.
- **Single-value and range updates** — Reversed bounds, out-of-bounds values or insufficient storage return `false` without changes. A separate range or split needs one more array slot or tree node.
- **Queries** — `is_complete` checks coverage of the entire configured interval. `contains` checks one integer, `contains_range` checks every integer in a closed interval and `intersects` checks for any overlap, even for a query extending past the bounds. Reversed queries return `false`.
- **Lookup and traversal** — `find(self, value, out)` copies the containing range to a separate output variable. A missing value or null output returns `false` and leaves the output unchanged. `LWC_FOREACH` visits `const packet_set_range*` entries in ascending order. A bitmap iterator reuses its own range object. Copy the value before advancing the iterator. Changes to the set invalidate iterators and range pointers.
- **Cost** — `is_complete` takes O(1) for all four types. For n ranges, array and tree lookups take O(log n) and traversal takes O(n). Array updates take O(n) in the worst case and bitmap insertion takes O(n + b) for b input bits. A tree update affecting k nodes takes O((k + 1) log(n + 1)) in the worst case. Bitmap membership and single-value updates take O(1). Other bitmap operations scan the words they touch.

### Bitmap

The header-only `LWC_BITMAP` template takes a positive integer constant expression for the number of bits. Each object contains only a `uint32_t` array named `words`. Assigning the object makes an independent copy.

```c
#include <lwc/bitmap.h>

#define LWC_TEMPLATE LWC_BITMAP(channel_flags, 10)
#include <lwc/template.h>

int main(void) {
    channel_flags active = LWC_BITMAP_TMPL_INITIALIZER;

    if(!channel_flags_set(&active, 9))
        return 1;

    return channel_flags_test(&active, 9) ? 0 : 1;
}
```

- **Initialization** — Use `LWC_BITMAP_TMPL_INITIALIZER` or call `channel_flags_init(&active)` to start with all bits clear. The [channel flags example](examples/src/bitmap.c) saves a copy before turning off channel 9.
- **Single bits** — `set`, `unset` and `flip` set, clear and invert a bit. They return `true` for indices 0 through 9 in this example, even if the requested value already matches. Other indices return `false` without changes. `test` returns `true` only for a valid, set bit.
- **Storage** — Bit 0 is the least significant bit of `words[0]`. You can update the words directly. Queries ignore unused high bits in the last word. Both `clear` and `fill` zero those bits while setting all usable bits to zero or one, respectively.
- **Queries** — `get_capacity` returns the declared bit count and `get_count` counts set bits across the words. `is_empty` stops at the first set bit and `is_full` stops at the first clear bit.
- **Bit counting** — GCC and Clang use a population count builtin. On x86 and x64 they use it only when the compilation target enables `POPCNT`. MSVC on x86 and x64 checks for `POPCNT` on the first call per thread and caches the result. The portable fallback uses SWAR.
- **Cost** — Single-bit operations and `get_capacity` take O(1) time. Other operations take O(w) time in the worst case for w words.

### Memory pool

A pool hands out equal-sized blocks from a caller-owned buffer. The pool stores just one pointer to the first free block. For n blocks, `init` takes O(n) time. `alloc`, `free` and `is_full` each take O(1) time.

```c
#include <lwc/mempool.h>

struct job {
    int id;
};

#define LWC_TEMPLATE LWC_MEMPOOL(job_pool, struct job)
#include <lwc/template.h>

int main(void) {
    job_pool pool;
    job_pool_block blocks[2];
    struct job* job;

    if(!job_pool_init(&pool, blocks, 2))
        return 1;

    job = job_pool_alloc(&pool);
    if(job == NULL)
        return 1;

    job->id = 7;
    job_pool_free(&pool, job);
    return 0;
}
```

- **Typed storage** — The generated `job_pool_block` union provides space and alignment for both a job and a free link, even for items smaller than a pointer. `job_pool` embeds a `struct lwc_mempool` and uses `sizeof(job_pool_block)` as the block size.
- **Byte buffers** — Call `lwc_mempool_init(&pool, buf, block_size, capacity)` with a `struct lwc_mempool` and at least `block_size * capacity` writable bytes. The block size must be at least `sizeof(void*)`. The buffer needs no pointer alignment.
- **Linking** — Both APIs use the same implementation. Link against `lwc` or compile [`src/mempool.c`](src/mempool.c) with your program.
- **Initialization** — `init` links the blocks in array order, overwriting the first `sizeof(void*)` bytes of each block. Both APIs reject a `NULL` buffer, zero capacity and total sizes exceeding `SIZE_MAX` without changing the pool or buffer.
- **Allocation** — `alloc` returns uninitialized blocks in array order or `NULL` when full. It reuses the most recently returned block first.
- **Lifetime** — Keep the buffer at a stable address. Unlink an item from every collection before returning it to its original pool with `free`. Returning a block overwrites its first bytes. Passing `NULL` has no effect.
- **Reset** — Unlink all items and call `init` again with the same arguments. This invalidates all previous allocations and restarts allocation at the first block. Never pass an invalidated pointer to `free`.
- **Status** — `is_full` returns true when the free list is empty. Keep any allocation counts you need in the caller.

**[Block reuse example](examples/src/mempool.c)** — Allocate both blocks for `sample` and `log`. A third allocation returns `NULL`. Return the `sample` block and check that `send` gets the same address. Returning `log` and `send` makes both blocks available again.

### String interning

Build with `-DLWC_ENABLE_ALLOCATOR=ON`, include [`<lwc/strintern.h>`](include/lwc/strintern.h) and link `lwc::lwc`. Each `struct lwc_strintern` stores one immutable copy of each distinct C string. Two callers can compare live pointers from the same table for equality.

In the [shared topic example](examples/src/strintern.c), a writer and a reader each call `lwc_strintern_acquire` with `"temperature"`. They get the same pointer and each holds one reference. Releasing the writer's reference leaves the reader's string valid. Releasing the reader's reference frees the copy.

- **Initialization** — Call `lwc_strintern_init(&table, buckets, bucket_count)` with a caller-owned array of `struct lwc_avltree`. Initialization allocates no memory and returns `false` for a `NULL` array or zero buckets. Keep the array dedicated to the table at a stable address while in use. `LWC_STRINTERN_INITIALIZER` only zero-initializes the table.
- **Lookup** — The table selects a bucket using `hash % bucket_count` with the 32-bit djb2 hash. Its AVL tree visits O(log M) nodes for M distinct strings in that bucket. Each key stores the byte length in its upper 32 bits and the hash in its lower 32 bits. Length ordering applies within each bucket. When both fields match, the table compares the bytes to distinguish colliding strings.
- **Sharing** — `lwc_strintern_acquire` acquires one reference per successful call. It accepts empty strings and distinguishes case. A `NULL` input, a length above `UINT32_MAX` bytes before the terminator, allocation failure or overflow returns `NULL` without changing the table. `lwc_strintern_get_count` counts distinct strings.
- **Lifetime** — For each successful `lwc_strintern_acquire` call, pass the returned pointer to `lwc_strintern_release` once on the same table. This takes O(1) time while other references remain. The last release uses the stored hash to remove the entry from its bucket in O(log M) time. `lwc_strintern_clear` visits all buckets, invalidates all references and keeps the bucket array for reuse.

### Build and test

- **Build tool** — CMake 3.20 or later
- **Working directory** — Repository root
- **Standalone defaults** — Static library and unit tests. Single-configuration generators use `RelWithDebInfo` if no build type is set.

**Build with examples and run unit tests**

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DLWC_ENABLE_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L unit --output-on-failure
```

| CMake option | Default | Effect when enabled |
|---|---|---|
| `BUILD_SHARED_LIBS` | `OFF` | Build a shared library. |
| `BUILD_TESTING` | `ON` | Build and register unit tests in standalone builds. |
| `LWC_INSTALL` | `ON` standalone, `OFF` as a subdirectory | Install the library, headers, license and CMake package. |
| `LWC_ENABLE_EXAMPLES` | `OFF` | Build the example programs. |
| `LWC_ENABLE_ALLOCATOR` | `OFF` | Enable the [allocator API](include/lwc/allocator.h), [dynamic templates](#dynamic-storage) and [string interning](#string-interning). |
| `LWC_ENABLE_WERROR` | `OFF` | Treat compiler warnings as errors. |
| `LWC_ENABLE_SANITIZERS` | `OFF` | Enable AddressSanitizer and UndefinedBehaviorSanitizer on supported GCC and Clang toolchains. |
| `LWC_BUILD_RANDOMIZED_TESTS` | `OFF` | Add [randomized tests for the default collections](test/randomized/README.md) when `BUILD_TESTING=ON`. |
| `LWC_BUILD_BENCHMARKS` | `OFF` | Add [benchmarks for the default collections](test/benchmark/README.md) when `BUILD_TESTING=ON`. |
| `LWC_ENABLE_COVERAGE` | `OFF` | Enable GCC instrumentation for [unit test coverage](test/coverage/README.md). |

#### Allocator configuration

With `-DLWC_ENABLE_ALLOCATOR=ON`, include `<lwc/allocator.h>` and link `lwc::lwc`. Dynamic collections and string intern tables share the library-wide allocator, initially `malloc` and `free`. Custom allocators must provide suitable alignment for each stored type.

Set a custom allocator before the first allocation. **Keep it unchanged while any allocation is outstanding.** Before switching, call `fini` on every dynamic collection, empty all string intern tables and release any other blocks. The caller must enforce this rule and synchronize changes with all uses of the allocator.

`lwc_set_allocator(&allocator)` copies both functions from a `struct lwc_allocator`. A NULL pointer or missing function returns `false` and preserves the current pair. `lwc_get_allocator()` returns a copy of the current pair.

#### Using lwc in another CMake project

**From source** — Place the repository in the `lightweight-collections` subdirectory of your project. After defining the `my_app` target, add these lines to your `CMakeLists.txt`.

```cmake
add_subdirectory(lightweight-collections)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

This preserves the parent build type and skips lwc tests even when the parent enables `BUILD_TESTING`. The existing `lwc` target also works with `add_subdirectory()`.

**From an installed package** — Run these commands from the library root, replacing `/path/to/prefix` with your installation directory.

```sh
cmake -S . -B build/install -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/install --config Release
cmake --install build/install --config Release --prefix /path/to/prefix
```

Configure your application with `-DCMAKE_PREFIX_PATH=/path/to/prefix` and use the installed target in its `CMakeLists.txt`.

```cmake
find_package(lwc CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

To use the same `find_package()` call before installation, build lwc with `LWC_INSTALL=ON` and configure your application with `-Dlwc_DIR=/path/to/lightweight-collections/build/install` pointing to the library's build directory.

## 한국어

[빠른 시작](#빠른-시작) · [템플릿](#자료구조-템플릿) · [동적 메모리 관리](#동적-메모리-관리) · [메모리 요구 사항](#메모리-요구-사항) · [노드 수명](#노드-수명) · [이중 연결 리스트](#이중-연결-리스트) · [단일 연결 리스트](#단일-연결-리스트) · [일반 트리](#일반-트리) · [해시 집합](#해시-집합) · [해시 맵](#해시-맵) · [레드 블랙 트리](#레드-블랙-트리) · [AVL 트리](#avl-트리) · [이진 힙](#이진-힙) · [큐와 스택](#큐와-스택) · [링 버퍼](#링-버퍼) · [덱과 배열 리스트](#덱과-배열-리스트) · [구간 집합](#구간-집합) · [비트맵](#비트맵) · [메모리 풀](#메모리-풀) · [문자열 인터닝](#문자열-인터닝) · [빌드 및 테스트](#빌드-및-테스트)

- **라이브러리** — `lwc` (C용 경량 자료구조)
- **대상 환경** — 임베디드 시스템, Linux, Windows
- **요구 사항** — C99 이상을 지원하는 컴파일러와 `<stdint.h>`를 포함한 C 표준 헤더
- **저장 방식** — 기본적으로 호출자가 저장 공간을 준비합니다. [동적 템플릿](#동적-메모리-관리)을 선택하면 자료구조가 배열이나 개별 구간 노드를 관리합니다.
- **삽입 및 삭제** — 기본 빌드에서는 동적 메모리를 할당하지 않습니다. 배열형 자료구조는 전달받은 값을 슬롯에 복사합니다. 문자열 인터닝을 활성화하면 서로 다른 문자열마다 복사본을 하나씩 할당합니다.
- **라이선스** — [MIT](LICENSE)

| 자료구조 | 공개 헤더 | 예제 |
|---|---|---|
| [침투형 이중 연결 리스트](#이중-연결-리스트) | [`<lwc/linkedlist.h>`](include/lwc/linkedlist.h) | [기본 연산](examples/src/linkedlist.c) |
| [침투형 단일 연결 리스트](#단일-연결-리스트) | [`<lwc/forwardlist.h>`](include/lwc/forwardlist.h) | [작업 큐](examples/src/forwardlist.c) |
| [침투형 일반 트리](#일반-트리) | [`<lwc/tree.h>`](include/lwc/tree.h) | [장치 계층](examples/src/tree.c) |
| [침투형 해시 집합](#해시-집합) | [`<lwc/hashset.h>`](include/lwc/hashset.h) | [해시 충돌과 12바이트 키](examples/src/hashset.c) |
| [해시 맵](#해시-맵) | [`<lwc/hashmap.h>`](include/lwc/hashmap.h) | [정수와 구조체 포인터 저장](examples/src/hashmap.c) |
| [침투형 레드 블랙 트리](#레드-블랙-트리) | [`<lwc/rbtree.h>`](include/lwc/rbtree.h) | [범위 검색과 삭제](examples/src/rbtree.c) |
| [침투형 AVL 트리](#avl-트리) | [`<lwc/avltree.h>`](include/lwc/avltree.h) | [점수별 등급 조회](examples/src/avltree.c) |
| [침투형 이진 힙](#이진-힙) | [`<lwc/heap.h>`](include/lwc/heap.h) | [타이머 예약 관리](examples/src/heap.c) |
| [FIFO 큐](#큐와-스택) | [`<lwc/queue.h>`](include/lwc/queue.h) | [이벤트 처리](examples/src/queue.c) |
| [LIFO 스택](#큐와-스택) | [`<lwc/stack.h>`](include/lwc/stack.h) | [실행 취소](examples/src/stack.c) |
| [링 버퍼](#링-버퍼) | [`<lwc/ringbuffer.h>`](include/lwc/ringbuffer.h) | [최근 이벤트 기록](examples/src/ringbuffer.c) |
| [양방향 큐(덱)](#덱과-배열-리스트) | [`<lwc/deque.h>`](include/lwc/deque.h) | [작업 처리 순서](examples/src/deque.c) |
| [배열 리스트](#덱과-배열-리스트) | [`<lwc/arraylist.h>`](include/lwc/arraylist.h) | [장치 삭제](examples/src/arraylist.c) |
| [구간 집합](#구간-집합) | [`<lwc/rangeset.h>`](include/lwc/rangeset.h) | [패킷 수신 확인](examples/src/rangeset.c) |
| [고정 크기 비트맵](#비트맵) | [`<lwc/bitmap.h>`](include/lwc/bitmap.h) | [채널 상태 저장](examples/src/bitmap.c) |
| [고정 크기 메모리 풀](#메모리-풀) | [`<lwc/mempool.h>`](include/lwc/mempool.h) | [블록 재사용](examples/src/mempool.c) |
| [문자열 인터닝](#문자열-인터닝) | [`<lwc/strintern.h>`](include/lwc/strintern.h) | [토픽 이름 공유](examples/src/strintern.c) |

### 빠른 시작

- **파일** — 저장소 루트의 `main.c`
- **동작** — 리스트 끝에 항목 두 개를 추가한 뒤 순회하면서 각 항목의 값을 출력하고 삭제

```c
#include <lwc/linkedlist.h>

#include <stdio.h>

struct item {
	int value;
	struct lwc_linkedlist_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>

int main(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);

	LWC_FOREACH(item_list, &list, item) {
		printf("%d\n", item->value);
		item_list_remove(&list, item);
	}

	return 0;
}
```

**컴파일 및 실행**

```sh
cc -std=c99 -Iinclude main.c src/linkedlist.c -o demo
./demo
```

**예상 출력**

```text
1
2
```

### 자료구조 템플릿

1. 사용할 자료구조의 공개 헤더를 포함합니다.
2. 항목 타입을 정의합니다. 비트맵은 비트 수를 정합니다. 침투형 자료구조에만 연결용 노드를 내장합니다.
3. 파일 범위에서 아래 매크로 중 하나로 `LWC_TEMPLATE`을 정의합니다.
4. [`<lwc/template.h>`](include/lwc/template.h)를 포함하면 자료구조 타입과 함수가 생성됩니다. 비트맵과 메모리 풀을 제외한 템플릿은 반복자를, 메모리 풀은 블록 타입을 함께 생성합니다.

| 매크로 | 인자 순서 |
|---|---|
| `LWC_LINKEDLIST` | 리스트 타입, 항목 타입, 노드 멤버 |
| `LWC_FORWARDLIST` | 리스트 타입, 항목 타입, 노드 멤버 |
| `LWC_TREE` | 트리 타입, 항목 타입, 노드 멤버 |
| `LWC_HASHSET` | 집합 타입, 항목 타입, 노드 멤버, 키 정의 |
| `LWC_HASHMAP` | 맵 타입, 값 타입, 키 정의 |
| `LWC_RBTREE` | 트리 타입, 항목 타입, 노드 멤버, 키 정의 |
| `LWC_AVLTREE` | 트리 타입, 항목 타입, 노드 멤버, 키 정의 |
| `LWC_HEAP` | 힙 타입, 항목 타입, 노드 멤버, 키 정의 |
| `LWC_QUEUE` | 큐 타입, 항목 타입 |
| `LWC_STACK` | 스택 타입, 항목 타입 |
| `LWC_RINGBUFFER` | 버퍼 타입, 항목 타입 |
| `LWC_DEQUE` | 덱 타입, 항목 타입 |
| `LWC_ARRAYLIST` | 리스트 타입, 항목 타입 |
| `LWC_RANGESET`, `LWC_RANGESET_BITMAP`, `LWC_RANGESET_RBTREE`, `LWC_RANGESET_AVLTREE` | 집합 타입, 정수 타입 |
| `LWC_BITMAP` | 비트맵 타입, 비트 수 |
| `LWC_MEMPOOL` | 풀 타입, 항목 타입 |

- **여러 타입 선언** — 타입마다 3단계와 4단계를 반복합니다. 헤더를 포함할 때마다 `LWC_TEMPLATE`이 자동으로 해제됩니다.
- **문법** — `#define`과 `#include` 끝에 세미콜론 생략
- **타입별 API** — 자료구조 타입 이름을 함수 접두사로 사용합니다. 예제의 `item_list_*` 함수는 `struct item*`를 다룹니다.
- **배열형 자료구조** — 고정 용량 큐, 스택, 링 버퍼, 덱, 배열 리스트는 헤더만으로 사용할 수 있습니다. 템플릿의 두 번째 인자가 각 슬롯에 저장할 타입입니다. [배열 원소 타입](#배열-원소-타입)을 참고하세요.
- **기본 API** — `lwc_linkedlist_*`, `lwc_forwardlist_*`, `lwc_tree_*`, `lwc_hashset_*`, `lwc_rbtree_*`, `lwc_avltree_*`, `lwc_heap_*`는 노드 포인터를 직접 처리합니다. `lwc_mempool_*`은 바이트 버퍼에서 고정 크기 블록을 관리합니다.
- **선언 시 초기값** — `*_INITIALIZER`는 모든 포인터를 `NULL`로, 모든 정수를 `0`으로 설정합니다. 기본 타입인 `struct lwc_linkedlist`에는 `LWC_LINKEDLIST_INITIALIZER`를, 템플릿으로 생성한 `item_list`에는 `LWC_LINKEDLIST_TMPL_INITIALIZER`를 사용합니다.
- **사용 준비** — `*_init`은 자료구조를 사용할 수 있는 상태로 만듭니다. 연결 리스트, 트리, 비트맵은 선언 시 초기값만으로도 유효한 빈 상태입니다. 별도의 배열이나 버퍼가 필요한 자료구조는 `*_init`이 성공한 뒤 사용합니다. 예를 들어 `LWC_QUEUE_TMPL_INITIALIZER`로 선언한 큐의 용량은 0이고, `event_queue_init(&queue, items, 3)`이 성공하면 세 칸을 사용할 수 있습니다.

#### 배열 원소 타입

다섯 배열형 자료구조의 예제 파일은 각각 정수형을 사용하는 `examples_int()`와 구조체 포인터를 사용하는 `examples_struct_pointer()`를 차례로 실행합니다.

고정 용량 템플릿에 대입할 수 있는 타입 `T`를 지정하면 `T items[N]` 배열을 준비하고 삽입할 때 `T` 값을 전달합니다. 정수, 구조체, `void*`를 포함한 포인터를 사용할 수 있습니다. 배열과 포인터가 가리키는 객체는 호출자가 관리합니다.

| 큐 템플릿 | 저장 공간 | 삽입 | 조회 | 삭제 |
|---|---|---|---|---|
| [`LWC_QUEUE(int_queue, int)`](examples/src/queue.c) | `int items[2]` | `int_queue_push(&queue, 0)` | `int_queue_get_first(&queue, &value)` | `int_queue_pop(&queue, &value)` |
| [`LWC_QUEUE(event_queue, struct event*)`](examples/src/queue.c) | `struct event* items[2]` | `event_queue_push(&queue, &event)` | `event_queue_get_first(&queue, &item)` | `event_queue_pop(&queue, &item)` |

조회와 삭제에 사용할 출력 변수는 저장 배열과 별도로 `T` 타입으로 선언합니다. 위 예에서는 각각 `int value`와 `struct event* item`을 사용합니다.

- **조회** — `get_first`, `get_last`, `get_top`, `get_at`은 원소를 삭제하지 않고 저장된 값을 출력 변수에 복사한 뒤 `true`를 반환합니다. 저장된 값이 `0`이나 `NULL`이어도 조회는 성공합니다. 원소가 없거나 출력 인자가 `NULL`이면 `false`를 반환하며, 전달한 출력 변수의 값은 바뀌지 않습니다.
- **삭제** — `pop`과 `remove` 계열 함수는 성공하면 삭제한 값을 출력 변수에 복사하고 `true`를 반환합니다. 값을 버리려면 `NULL`을 전달합니다. 실패하면 자료구조와 출력값을 그대로 두고 `false`를 반환합니다.
- **순회** — `LWC_FOREACH`는 `int*`나 `struct event**`와 같은 슬롯 주소(`T*`)를 제공합니다. 이 주소를 통해 저장된 값을 수정할 수 있습니다. 자료구조를 변경하면 해당 슬롯이 비거나 다른 값이 들어갈 수 있습니다.
- **기존 코드 변경** — 포인터를 계속 저장하려면 원소 타입을 `T`에서 `T*`로 바꿉니다. `void`는 `void*`로 바꿉니다. 원소 조회 함수에는 출력 변수의 주소를 마지막 인자로 전달하고 반환값으로 성공 여부를 확인합니다. `item = event_queue_pop(&queue)`는 `event_queue_pop(&queue, &item)`으로 바꾸고 반환값으로 성공 여부를 확인합니다. [링 버퍼](#링-버퍼)에서는 인자 세 개를 받던 `push`를 `push_force`로 바꾸고 덮어쓰기 여부를 확인하는 조건을 반대로 바꿉니다. 이제 덮어쓰면 `false`를 반환합니다.

#### 동적 메모리 관리

`-DLWC_ENABLE_ALLOCATOR=ON`으로 빌드하고 `lwc::lwc`를 연결합니다. `_DYNAMIC` 템플릿은 기존 템플릿과 동일한 헤더, 매크로 인자, 초기화 매크로를 사용합니다. 타입 이름을 다르게 지정하면 같은 소스 파일에서 두 방식을 함께 사용할 수 있습니다.

대부분의 동적 템플릿은 `init(self, initial_capacity)`에 1 이상의 초기 크기를 받습니다. 정렬 배열 구간 집합은 `init(self, initial_capacity, first, last)`로, 비트맵과 트리 구간 집합은 `init(self, first, last)`로 초기화합니다.

| 템플릿 | 할당과 확장 방식 |
|---|---|
| `LWC_QUEUE_DYNAMIC`, `LWC_STACK_DYNAMIC` | `push`가 배열 용량을 두 배로 늘립니다. |
| `LWC_DEQUE_DYNAMIC`, `LWC_ARRAYLIST_DYNAMIC` | 양 끝 또는 배열 리스트의 유효한 위치에 삽입하면 용량이 두 배로 늘어납니다. |
| `LWC_RANGESET_DYNAMIC` | 구간 추가나 분할로 공간이 부족하면 용량을 두 배로 늘립니다. 비트맵 삽입 시에는 기존 용량의 두 배와 최종 구간 수 중 큰 값으로 한 번에 확장합니다. |
| `LWC_RANGESET_BITMAP_DYNAMIC` | `init`에서 전체 범위에 필요한 워드를 한 번에 할당합니다. |
| `LWC_RANGESET_RBTREE_DYNAMIC`, `LWC_RANGESET_AVLTREE_DYNAMIC` | 독립 구간 추가나 분할 시 노드를 하나씩 할당합니다. 병합, 삭제, `clear` 시 불필요해진 노드를 즉시 해제합니다. |
| `LWC_HEAP_DYNAMIC` | `insert`가 노드 포인터 배열을 두 배로 늘립니다. 항목의 주소는 유지합니다. |
| `LWC_HASHSET_DYNAMIC` | 새 키를 삽입하면 부하율이 1을 초과하기 전에 버킷 수를 두 배로 늘립니다. |
| `LWC_HASHMAP_DYNAMIC` | 새 키를 삽입하면 버킷 수와 엔트리 용량을 함께 두 배로 늘립니다. |
| `LWC_RINGBUFFER_DYNAMIC` | `push`는 `false`를 반환하고 `push_force`는 가장 오래된 항목을 덮어씁니다. 이 타입만 `resize(self, capacity)`를 제공합니다. |

- **기존 코드 변경** — 큐, 스택, 덱, 배열 리스트, 힙에서 명시적인 `resize` 호출을 제거하고 삽입 결과를 확인합니다. `is_full`을 제공하는 타입에서는 현재 할당된 슬롯을 모두 사용 중인지 알려 줍니다. 자동 확장 타입은 이때도 새 항목을 삽입할 수 있습니다.
- **실패** — 크기 계산 오버플로 또는 할당 실패가 발생하면 `false`를 반환합니다. [구간 집합의 비트맵 삽입](#구간-집합)은 부분 결과를 유지하고, 나머지 연산은 기존 상태를 유지합니다. 중복 키와 잘못된 삽입 위치는 할당 전에 거부합니다.
- **확장 비용** — 키 연산이 O(1)이면 항목 n개를 복사하거나 재해싱하는 데 O(n) 시간이 걸립니다. 확장 중에는 기존 배열과 새 배열이 모두 필요합니다. 확장되면 반복자, 기존 슬롯 주소, 맵 엔트리 포인터가 무효화됩니다. 삭제와 `clear`는 배열의 용량을 줄이지 않습니다.
- **링 버퍼** — 용량을 직접 변경할 때 항목 수와 순서를 유지합니다. 같은 용량이면 할당 없이 성공합니다. 배열이 없거나 용량이 0이거나 항목 수보다 작을 때, 오버플로 또는 할당 실패 시에는 기존 상태를 유지하고 `false`를 반환합니다.
- **소유권** — 자료구조 본체, 내장 노드가 있는 항목, 포인터가 가리키는 객체는 호출자가 관리합니다. 할당된 메모리를 사용하는 동안 [할당자](#할당자-설정)를 그대로 유지하고 자료구조의 얕은 복사를 피합니다. 재초기화하거나 사용을 끝내기 전에 `fini(self)`를 호출하면 내부에서 할당한 메모리를 해제하고 선언 시 초기값으로 되돌립니다. 반복 호출해도 안전합니다.

동적 해시 집합과 맵은 `initial_capacity`를 초기 버킷 수로 사용합니다. 두 타입 모두 `get_bucket_count`로 현재 버킷 수를 확인합니다. 동적 맵의 엔트리 용량은 버킷 수와 같으며 여러 키가 같은 버킷에 연결될 수 있습니다.

### 메모리 요구 사항

아래 표는 GCC의 x86 기본 설정에서 자료구조 하나를 유지하는 데 필요한 메모리 크기를 나타냅니다. 첫 항은 자료구조 본체의 크기이고, 나머지 항은 내장 노드와 배열 또는 버퍼의 크기입니다. 할당자 자체의 관리 비용은 제외합니다. 포인터 크기, 정렬, 패딩은 환경에 따라 달라질 수 있으므로 대상 환경에서 `sizeof`로 확인합니다.

- **N** — 사용 중인 노드 수입니다. 트리는 루트도 포함하며 동적 구간 트리는 구간 하나당 노드 하나를 사용합니다.
- **C** — 슬롯, 비트 또는 블록 단위의 용량입니다. 자료구조가 비어 있어도 전체 용량만큼 공간이 필요합니다.
- **E** — 배열 원소 하나의 바이트 수인 `sizeof(items[0])`입니다.
- **B** — 해시 집합, 해시 맵 또는 문자열 인터닝 테이블의 버킷 수입니다.
- **S** — 블록 하나의 바이트 수입니다. 타입별 API에서는 `sizeof(job_pool_block)`처럼 생성된 블록 타입의 크기를, 기본 API에서는 `lwc_mempool_init`에 전달한 `block_size`를 사용합니다.
- **T** — 인터닝한 서로 다른 문자열 `N`개의 전체 바이트 수입니다. 문자열마다 종료 문자 하나를 포함하며 할당자 자체의 관리 비용은 제외합니다.

| 자료구조 | 32비트 x86 (바이트) | x86-64 (바이트) |
|---|---|---|
| 이중 연결 리스트 | `12 + 8 × N` | `24 + 16 × N` |
| 단일 연결 리스트 | `12 + 4 × N` | `24 + 8 × N` |
| 일반 트리 | `4 + 20 × N` | `8 + 40 × N` |
| 해시 집합 | `12 + 8 × N + 4 × B` | `24 + 16 × N + 8 × B` |
| 해시 맵 (`unsigned int` 키, 포인터 값) | `24 + 16 × C + 4 × B` | `48 + 32 × C + 8 × B` |
| 레드 블랙 트리 | `8 + 16 × N` | `16 + 32 × N` |
| AVL 트리 | `8 + 16 × N` | `16 + 32 × N` |
| 이진 힙 | `12 + 4 × N + 4 × C` | `24 + 8 × N + 8 × C` |
| 큐 | `16 + E × C` | `32 + E × C` |
| 스택 | `12 + E × C` | `24 + E × C` |
| 링 버퍼 | `16 + E × C` | `32 + E × C` |
| 덱 | `16 + E × C` | `32 + E × C` |
| 배열 리스트 | `12 + E × C` | `24 + E × C` |
| 정렬 배열 구간 집합 (`uint32_t` 경계값) | `20 + 8 × C` | `32 + 8 × C` |
| 비트맵 구간 집합 (`uint32_t` 경계값, 허용 정수 C개) | `20 + 4 × ⌈C / 32⌉` | `32 + 4 × ⌈C / 32⌉` |
| 고정 레드 블랙·AVL 구간 트리 (`uint32_t` 경계값) | `20 + 24 × C` | `32 + 40 × C` |
| 동적 레드 블랙·AVL 구간 트리 (`uint32_t` 경계값) | `16 + 24 × N` | `24 + 40 × N` |
| 비트맵 | `4 × ⌈C / 32⌉` | `4 × ⌈C / 32⌉` |
| 메모리 풀 | `4 + C × S` | `8 + C × S` |
| 문자열 인터닝 테이블 | `12 + 8 × B + 28 × N + T` | `24 + 16 × B + 48 × N + T` |

항목을 포함한 전체 메모리를 계산할 때는 같은 객체를 한 번만 셉니다. 순회할 때는 사용 중인 반복자만큼 공간이 추가로 필요합니다.

- **노드 내장형 자료구조** — `N`이 들어간 항을 `N × sizeof(항목 타입)`으로 바꾸면 노드, 항목 데이터, 패딩이 모두 포함됩니다. 해시 집합의 버킷 배열과 이진 힙의 노드 포인터 배열은 계산식에 그대로 둡니다.
- **해시 맵** — 엔트리 배열의 크기는 `C × sizeof(item_map_entry)`이며 키와 값이 모두 포함됩니다. 키나 값이 포인터이면 가리키는 각 객체의 크기를 한 번씩 더합니다.
- **큐, 스택, 링 버퍼, 덱, 배열 리스트** — 배열에 값 자체가 포함됩니다. 포인터를 저장할 때는 가리키는 각 객체의 크기를 한 번씩 더합니다.
- **메모리 풀** — 블록 크기에 항목을 저장할 공간이 이미 포함됩니다.

**x86-64 계산 예시**

- [빠른 시작](#빠른-시작)의 `item_list`는 24바이트이고 `struct item`은 각각 24바이트입니다. 리스트와 항목 두 개의 합은 72바이트입니다. 항목 크기에 16바이트 노드가 이미 포함됩니다.
- 용량이 100인 큐에 `int`를 저장하면 `32 + 4 × 100 = 432`바이트가 필요합니다. `int*`를 저장하면 본체와 배열에 `32 + 8 × 100 = 832`바이트가 필요하고 포인터가 가리키는 정수의 크기는 별도입니다.

### 노드 수명

- **소유권** — 연결된 항목의 주소를 유지하고 메모리를 해제하기 전에 모든 자료구조에서 제거합니다.
- **소속** — 연결되지 않은 노드만 삽입합니다. 한 항목을 여러 자료구조에 동시에 연결하려면 각각 별도의 노드를 사용합니다.
- **삭제** — `remove`는 대상 자료구조에 속한 항목의 연결만 해제합니다. 메모리는 호출자가 관리합니다.
- **비우기** — `clear`는 모든 반복자를 무효화하고 기존 노드의 링크를 그대로 둡니다. 재삽입 전에는 이전 링크를 따라가거나 노드를 다시 삭제하면 안 됩니다.

### 이중 연결 리스트

- **노드 타입** — `struct lwc_linkedlist_node`
- **위치 지정 삽입** — `insert_before`와 `insert_after`의 기준 항목은 대상 리스트에 속해야 합니다.
- **순회** — [`LWC_FOREACH`](include/lwc/foreach.h)는 현재 항목을 방문하기 전에 다음 노드를 저장합니다.
- **순회 중 삭제** — 현재 항목은 삭제할 수 있습니다. 순회를 이어갈 때까지 다음 노드의 연결과 메모리를 유지합니다.
- **비우기** — `clear`는 `head`, `tail`, `count`를 초기화합니다.

| 연산 | 시간 복잡도 (항목 수 n) |
|---|---|
| 초기화, 비우기, 항목 수 조회, 빈 리스트 확인 | O(1) |
| 맨 앞과 뒤에서 조회, 삽입, 삭제 | O(1) |
| 위치를 아는 항목의 앞뒤에 삽입하거나 해당 항목 삭제 | O(1) |
| 이전 또는 다음 항목으로 이동 | O(1) |
| 전체 순회, 값으로 항목 검색 | O(n) |

### 단일 연결 리스트

```c
#include <lwc/forwardlist.h>

struct job {
    const char* name;
    struct lwc_forwardlist_node node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(job_queue, struct job, node)
#include <lwc/template.h>
```

- **저장 방식** — 각 내장 노드에는 `next` 포인터 하나만 저장합니다. 리스트는 `head`, `tail`, `count`를 관리합니다.
- **기준 항목** — `insert_after`와 `remove_after`의 기준 항목은 대상 리스트에 속해야 합니다.
- **순회** — `LWC_FOREACH`는 맨 앞부터 차례로 항목을 방문합니다. 현재 항목은 삭제할 수 있습니다. 순회를 이어갈 때까지 다음 항목의 연결과 메모리를 유지합니다.

| 연산 | 동작 | 최악 시간 복잡도 |
|---|---|---|
| `init`, `clear` | 양 끝 포인터와 항목 수를 초기화하고 기존 노드의 링크는 그대로 유지 | O(1) |
| `add_first`, `add_last` | 맨 앞이나 뒤에 삽입 | O(1) |
| `insert_after` | 기준 항목 바로 뒤에 삽입 | O(1) |
| `remove_first` | 첫 항목을 삭제하고 반환. 빈 리스트이면 `NULL` 반환 | O(1) |
| `remove_after` | 기준 항목의 다음 항목을 삭제하고 반환. 기준 항목이 마지막이면 `NULL` 반환 | O(1) |
| `remove` | 지정한 항목을 찾아 삭제. 해당 항목이 없으면 리스트 유지 | O(n) |
| `get_first`, `get_last`, `get_next` | 첫 항목, 마지막 항목 또는 다음 항목을 반환. 해당 항목이 없으면 `NULL` 반환 | O(1) |
| `get_count`, `is_empty` | 항목 수 조회 또는 빈 리스트 확인 | O(1) |

**[작업 큐 예제](examples/src/forwardlist.c)** — `sample → log → send`에서 `job_queue_remove_after(&queue, &sample)`로 `log`를 취소하고 `sample` 뒤에 `encode`를 삽입합니다. `job_queue_remove_first`를 반복 호출하면 `sample`, `encode`, `send` 순서로 꺼낼 수 있습니다.

### 일반 트리

```c
#include <lwc/tree.h>

struct device {
    const char* name;
    struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(device_tree, struct device, node)
#include <lwc/template.h>
```

트리는 루트 포인터 하나만 저장합니다. 각 노드는 부모, 첫 자식과 마지막 자식, 이전 형제와 다음 형제를 가리키는 포인터를 저장합니다. 자식 수에는 제한이 없으며 호출자가 순서를 정합니다.

1. `device_tree_init(&tree)`로 트리를 초기화합니다. 새 노드는 `{0}` 또는 `device_tree_init_node(&item)`으로 초기화합니다.
2. `device_tree_set_root(&tree, &board)`로 루트를 지정하고 `device_tree_add_last_child(&tree, &board, &bus)`로 마지막 자식에 버스를 추가합니다.
3. 버스와 하위 장치를 함께 옮길 때는 `device_tree_detach(&tree, &bus)`로 분리한 뒤 대상 트리의 부모에 붙이거나 빈 트리의 루트로 지정합니다. 이때 `bus`의 노드를 다시 초기화하면 자식 링크가 사라집니다.

| 연산 | 동작 | 시간 복잡도 |
|---|---|---|
| `set_root` | 빈 트리에 분리된 노드나 서브트리를 루트로 지정 | O(1) |
| `add_first_child`, `add_last_child` | 지정한 부모의 첫 자식 또는 마지막 자식으로 삽입 | O(1) |
| `insert_before`, `insert_after` | 기준 자식의 바로 앞이나 뒤에 형제로 삽입 | O(1) |
| `detach` | 자손을 포함한 서브트리 분리. 루트를 분리하면 빈 트리가 됨 | O(1) |
| `get_root`, `get_parent`, `get_first_child`, `get_last_child`, `get_prev_sibling`, `get_next_sibling` | 해당 항목을 반환하고 없으면 `NULL` 반환 | O(1) |
| `is_empty`, `is_leaf` | 빈 트리인지 또는 자식이 없는 노드인지 확인 | O(1) |
| `get_depth` | 부모 링크를 따라 루트까지의 깊이 계산. 루트의 깊이는 0 | O(h) |
| `get_count` | 루트를 포함한 전체 항목 n개를 순회해 개수 계산 | O(n) |
| `clear` | 루트 포인터만 초기화하고 노드 링크는 그대로 유지. 노드를 개별 재사용할 때는 다시 초기화 | O(1) |

- **소속** — 부모, 기준 형제, 분리할 항목은 지정한 트리에 속해야 합니다. 다른 트리의 루트를 삽입하려면 먼저 원래 트리에서 분리합니다. 소속 확인을 위해 조상 노드를 순회하지 않으므로 호출자가 이 조건을 지켜야 합니다.
- **삽입** — 빈 트리가 아닌 곳에 루트를 지정하거나 루트에 형제를 추가하면 변경 없이 `false`를 반환합니다. 삽입할 항목에 이미 부모가 있거나 해당 트리의 루트인 경우도 같습니다.
- **순회** — `LWC_FOREACH`는 부모를 먼저 방문하는 전위 순회입니다. 후위 순회는 `device_tree_get_postorder_iter(&tree, &iter)`로 시작해 `device_tree_iter_next(&iter)`로 진행합니다. 후위 순회에서만 현재 항목을 분리할 수 있습니다. 그 외의 구조 변경은 반복자를 무효화합니다.
- **서브트리** — `device_tree_get_subtree_iter(&bus, LWC_TREE_PREORDER, &iter)`로 버스와 하위 장치만 방문합니다. `LWC_TREE_POSTORDER`를 지정하면 버스를 마지막에 방문합니다. 두 방식 모두 자식을 첫 번째부터 차례로 방문하며 재귀 호출 없이 항목 n개에 O(n) 시간과 O(1) 추가 공간을 사용합니다.

**[장치 계층 예제](examples/src/tree.c)** — `board → i2c → sensor → spi → flash` 순서로 장치를 시작하고 `sensor → i2c → flash → spi → board` 순서로 종료하면서 분리합니다.

### 해시 집합

- **노드 타입** — `struct lwc_hashset_node`
- **버킷** — `LWC_HASHSET`에는 버킷이 1개 이상인 `struct lwc_hashset_node*` 배열을 제공하고 주소와 크기를 유지합니다. [`LWC_HASHSET_DYNAMIC`](#동적-메모리-관리)은 버킷을 직접 관리하고 자동으로 재해싱합니다.
- **충돌 처리** — 같은 버킷에 속한 항목을 연결 리스트로 관리하는 분리 연결법(separate chaining)
- **키** — 같은 키는 같은 해시값을 가져야 합니다. 키를 변경하려면 항목을 먼저 제거하고 변경 후 다시 삽입합니다.
- **순회** — `LWC_FOREACH`는 버킷 인덱스 오름차순으로 순회합니다. 같은 버킷에서는 최근에 삽입한 항목부터 방문합니다.
- **순회 중 삭제** — 현재 항목은 삭제할 수 있습니다. 그 외의 집합 변경은 반복자를 무효화합니다.

#### 타입별 API

```c
#include <lwc/hashset.h>

struct item {
	unsigned int key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>
```

- **키 지정** — `LWC_KEY_UINT(key)`는 `unsigned int` 타입의 `key` 멤버를 키로 사용합니다.
- **해시 계산 및 비교** — 생성된 함수가 키 연산을 직접 호출하므로 집합에 함수 포인터를 저장하지 않습니다.

| 호출 | 동작 |
|---|---|
| `item_set_init(&set, buckets, bucket_count)` | 성공 시 `true`, 배열이 `NULL`이거나 버킷 수가 0이면 `false` 반환 |
| `item_set_get_bucket_count(&set)` | 버킷 수 반환 |
| `item_set_insert(&set, &item)` | 삽입 성공 시 `true` 반환. 키가 중복되면 기존 항목을 유지하고 `false` 반환 |
| `item_set_find(&set, key)` | 일치하는 항목의 포인터(`struct item*`) 또는 `NULL` 반환 |
| `item_set_remove(&set, &item)` | 지정한 항목의 연결 해제 |

**버킷 3개를 사용하는 [충돌 예제](examples/src/hashset.c)**

1. 키 `1`과 `4`를 차례로 삽입합니다. 두 키 모두 버킷 `1`에 배정되어 `4 → 1` 순서로 연결됩니다.
2. `item_set_find(&set, 1)`로 키가 `1`인 항목을 찾아 삭제합니다.
3. `LWC_FOREACH`로 순회하면 키가 `4`인 항목만 남아 있습니다.

#### 기본 키

- **헤더** — [`<lwc/key.h>`](include/lwc/key.h) (`<lwc/hashset.h>`, `<lwc/hashmap.h>`, `<lwc/rbtree.h>`, `<lwc/avltree.h>`, `<lwc/heap.h>`에 포함)
- **인자** — 항목 또는 생성된 맵 엔트리에서 키로 사용할 멤버 이름

| 멤버 타입 | 키 매크로 |
|---|---|
| `int`, `unsigned int` | `LWC_KEY_INT`, `LWC_KEY_UINT` |
| `short`, `unsigned short` | `LWC_KEY_SHORT`, `LWC_KEY_USHORT` |
| `char`, `unsigned char` | `LWC_KEY_CHAR`, `LWC_KEY_UCHAR` |
| `int8_t`, `uint8_t` | `LWC_KEY_INT8`, `LWC_KEY_UINT8` |
| `int16_t`, `uint16_t` | `LWC_KEY_INT16`, `LWC_KEY_UINT16` |
| `int32_t`, `uint32_t` | `LWC_KEY_INT32`, `LWC_KEY_UINT32` |
| `int64_t`, `uint64_t` | `LWC_KEY_INT64`, `LWC_KEY_UINT64` |
| `const char*` | `LWC_KEY_STR` |

- **정렬 순서** — 트리와 힙에서 모든 기본 키의 기본 순서는 오름차순(`_ASC`)입니다. 예를 들어 `LWC_KEY_UINT(key)`와 `LWC_KEY_UINT_ASC(key)`는 같은 뜻입니다. 내림차순은 `LWC_KEY_UINT_DESC(key)`, `LWC_KEY_STR_DESC(name)`처럼 `_DESC`를 붙여 지정합니다. 접미사는 해시 집합과 해시 맵의 동작에 영향을 주지 않습니다.
- **정수** — 해시 계산에는 `size_t`로 변환한 값을 사용하고 비교에는 원래 타입을 사용합니다.
- **고정폭 정수** — `<stdint.h>`에서 해당 타입을 제공할 때 사용할 수 있습니다.
- **문자열** — 대소문자를 구분해 내용을 비교합니다. 항목이 연결된 동안 널 종료 문자열의 메모리와 내용을 유지합니다.

#### 사용자 정의 키

| 키 정의 | 지원 자료구조 | 같은 키로 판단하는 조건 |
|---|---|---|
| `LWC_KEY_CUSTOM(type, member, compare_fn, hash_fn)` | 해시 집합, 해시 맵, 레드 블랙 트리, AVL 트리, 이진 힙 | `compare_fn(a, b) == 0` |
| `LWC_KEY_HASHED(type, member, hash_fn, equal_fn)` | 해시 집합, 해시 맵 | `equal_fn(a, b)`가 `true` 반환 |
| `LWC_KEY_ORDERED(type, member, compare_fn)` | 레드 블랙 트리, AVL 트리, 이진 힙 | `compare_fn(a, b) == 0` |

각 함수는 키를 값으로 받으며 `<lwc/template.h>`를 포함하기 전에 선언합니다.
`compare_fn`은 첫 번째 키가 두 번째 키보다 앞서면 음수, 같으면 0, 뒤따르면 양수인 `int`를 반환합니다.
`equal_fn`은 두 키가 같은지 `bool`로 반환합니다. `hash_fn`은 키 하나를 받아 `size_t`를 반환합니다. 같은 키는 같은 해시값을 가져야 합니다.

[키 공유 테스트](test/unit/src/tmpl/custom_key.c)에서는 키를 한 번 정의하고 자료구조마다 별도의 노드를 사용합니다.

```c
#define BINARY_KEY LWC_KEY_CUSTOM(struct binary_key, key, compare_key, hash_key)

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, hash_node, BINARY_KEY)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, tree_node, BINARY_KEY)
#include <lwc/template.h>
```

**기존 코드 변경** — `LWC_KEY_CUSTOM`에 `hash_fn`과 `equal_fn`을 전달했다면 [12바이트 키 예제](examples/src/hashset.c)처럼 매크로 이름만 `LWC_KEY_HASHED`로 바꾸면 됩니다. 삭제된 보조 함수 `lwc_equal_str(a, b)`와 매크로 `LWC_KEY_EQUAL_INTEGER(a, b)`를 직접 호출했다면 각각 `strcmp(a, b) == 0`과 `a == b`를 사용합니다.

#### 기본 API

1. `lwc_hashset_init(&set, buckets, bucket_count)`로 초기화합니다.
2. `index = hash % set.bucket_count`로 버킷 인덱스를 계산합니다.
3. `buckets[index]`부터 `next`를 따라가며 키를 직접 비교하고 중복 여부를 확인합니다.
4. `lwc_hashset_insert(&set, index, node)`로 버킷 맨 앞에 노드를 연결합니다. 인덱스가 범위를 벗어나면 `false`를 반환합니다.

#### 시간 복잡도

| 연산 | 평균 | 최악 |
|---|---|---|
| 초기화, 비우기 | O(b) | O(b) |
| 타입별 API의 키 삽입 및 조회 | O(1) | O(n) |
| 위치를 아는 항목 삭제 | O(1) | O(1) |
| 전체 버킷과 항목 순회 | O(b + n) | O(b + n) |

- **기호** — `n`은 항목 수, `b`는 버킷 수
- **키 연산 비용** — 해시 계산과 비교는 각각 O(1)로 가정합니다.
- **평균 시간의 전제** — 해시값이 고르게 분포하고 버킷당 평균 항목 수가 일정한 경우

### 해시 맵

키와 값을 별도 인자로 전달합니다. 맵이 생성한 엔트리에 둘을 함께 저장하므로 값에 키나 노드를 넣을 필요가 없습니다. 두 번째 템플릿 인자가 `entry->value`의 실제 타입입니다. [예제](examples/src/hashmap.c)에서는 문자열 키에 정수를 저장하고, 숫자 키 `42`와 `45`에 같은 센서의 포인터를 저장합니다.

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

- **저장 공간** — `item_map_bucket buckets[3]`과 `item_map_entry entries[2]`를 준비하면 버킷 3개에 최대 2개의 키를 저장할 수 있습니다. 두 배열의 주소를 유지합니다. 이 고정 용량 맵은 메모리를 할당하지 않습니다. [`LWC_HASHMAP_DYNAMIC`](#동적-메모리-관리)은 두 배열을 직접 관리하고 확장합니다.
- **키** — `LWC_KEY_UINT(key)`는 `entry->key` 멤버를 생성합니다. `node`와 `value`는 예약된 멤버 이름입니다. [기본 키](#기본-키), `LWC_KEY_HASHED`, `LWC_KEY_CUSTOM`을 사용할 수 있습니다. 맵은 키를 값으로 복사합니다. 문자열 키는 포인터만 복사하므로 저장하는 동안 원본 문자열의 수명과 내용을 유지합니다.
- **값** — `insert`와 `update`는 전달한 값을 복사합니다. 포인터 값으로 `NULL`도 저장할 수 있습니다. 호출자는 해당 객체를 가리키는 엔트리가 있는 동안 객체의 수명을 유지합니다. 포인터를 교체해도 기존 객체는 해제되지 않습니다.
- **출력** — `int count`나 `struct item* item`처럼 저장 타입과 같은 출력 변수를 별도로 준비합니다. 저장된 값이 `0`이나 `NULL`이어도 `find`와 `remove`는 `true`를 반환합니다. 키가 없으면 `false`를 반환하고 출력값을 그대로 둡니다.
- **기존 코드 변경** — 포인터를 계속 저장하려면 두 번째 인자를 `T`에서 `T*`로, `void`에서 `void*`로 바꿉니다. `find`와 `remove`에 출력 변수의 주소를 전달하고 반환값으로 성공 여부를 확인합니다. 키의 존재 여부만 확인할 때는 `contains`를 사용합니다.

| 호출 | 동작 |
|---|---|
| `item_map_init(&map, buckets, 3, entries, 2)` | 빈 맵으로 초기화합니다. 배열이 `NULL`이거나 크기가 0이면 맵과 두 배열을 그대로 두고 `false`를 반환합니다. |
| `item_map_get_bucket_count(&map)` | 버킷 수를 반환합니다. |
| `item_map_insert(&map, 42, &sensor)` | 값을 복사하고 `true`를 반환합니다. 키가 중복되거나 맵이 가득 차면 기존 항목을 유지하고 `false`를 반환합니다. |
| `item_map_update(&map, 42, &motor)` | 맵이 가득 차 있어도 기존 키의 값만 교체하고 `true`를 반환합니다. 키가 없으면 맵을 그대로 두고 `false`를 반환합니다. |
| `item_map_contains(&map, 42)` | 값을 복사하지 않고 키가 있는지 확인합니다. 키가 있으면 `true`를 반환합니다. |
| `item_map_find(&map, 42, &item)` | 저장된 포인터를 `item`에 복사하고 `true`를 반환합니다. 출력 인자가 `NULL`이면 `false`를 반환합니다. |
| `item_map_remove(&map, 42, &item)` | 삭제한 항목의 포인터를 `item`에 복사하고 `true`를 반환합니다. 값을 버리려면 `NULL`을 전달합니다. 빈자리는 즉시 재사용할 수 있습니다. |
| `item_map_clear(&map)` | 맵을 비우고 모든 엔트리 슬롯을 다시 사용할 수 있게 합니다. |
| `LWC_FOREACH(item_map, &map, entry)` | 버킷을 인덱스 오름차순으로 방문하고 각 버킷에서는 최근에 삽입한 순서로 `const item_map_entry*`를 반환합니다. 순회 중에 값을 갱신해도 순서는 유지됩니다. 다음으로 넘어가기 전에 현재 엔트리를 키로 삭제할 수 있습니다. |

키 연산이 O(1)이고 해시값이 고르게 분포하며 버킷당 평균 항목 수가 일정하면 삽입, 조회, 갱신, 삭제는 평균 O(1)입니다. 최악의 경우 O(n)입니다. 버킷이 b개이고 항목이 n개일 때 초기화와 비우기는 O(b), 전체 순회는 O(b + n)입니다.

### 레드 블랙 트리

```c
#include <lwc/rbtree.h>

struct item {
    unsigned int key;
    struct lwc_rbtree_node node;
};

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **저장 방식** — `item_tree_init(&tree)`로 빈 트리를 초기화합니다. 트리는 루트 포인터와 항목 수를 저장하고, 각 내장 노드는 부모·자식 포인터와 색상을 저장합니다.
- **키** — 모든 [기본 키](#기본-키)를 지원합니다. 키를 변경하려면 항목을 먼저 제거하고 변경 후 다시 삽입합니다.
- **사용자 정의 순서** — 트리만 사용하면 `LWC_KEY_ORDERED(type, member, compare_fn)`을, 해시 집합과 키 정의를 공유하면 [`LWC_KEY_CUSTOM`](#사용자-정의-키)을 사용합니다.
- **검색 순서** — 키의 대소 관계는 비교 함수가 정합니다. 숫자를 내림차순으로 정렬하면 `find_less`는 검색 키보다 큰 수 중 가장 작은 수를 가진 항목을 반환합니다.
- **순회** — `LWC_FOREACH`는 키 순서대로 항목을 방문합니다. 현재 항목은 삭제할 수 있습니다. 그 외의 트리 변경은 반복자를 무효화합니다.

| 호출 | 동작 |
|---|---|
| `item_tree_insert(&tree, &item)` | 삽입 성공 시 `true` 반환. 키가 중복되면 기존 항목을 유지하고 `false` 반환 |
| `item_tree_remove(&tree, &item)` | 지정한 항목의 연결을 해제하고 트리 균형 조정 |
| `item_tree_find(&tree, key)` | 키가 일치하는 항목 또는 `NULL` 반환 |
| `item_tree_find_less(&tree, key)` | 키가 `key`보다 작은 마지막 항목 또는 `NULL` 반환 |
| `item_tree_find_less_equal(&tree, key)` | 키가 `key` 이하인 마지막 항목 또는 `NULL` 반환 |
| `item_tree_find_greater_equal(&tree, key)` | 키가 `key` 이상인 첫 항목 또는 `NULL` 반환 |
| `item_tree_find_greater(&tree, key)` | 키가 `key`보다 큰 첫 항목 또는 `NULL` 반환 |
| `item_tree_get_first(&tree)`, `item_tree_get_last(&tree)` | 첫 항목 또는 마지막 항목 반환. 빈 트리이면 `NULL` 반환 |
| `item_tree_get_prev(&item)`, `item_tree_get_next(&item)` | 이전 또는 다음 항목 반환. 해당 항목이 없으면 `NULL` 반환 |

**[범위 검색 예제](examples/src/rbtree.c)** — `30, 10, 40, 20`을 삽입합니다. `[15, 30]` 범위를 조회하려면 `find_greater_equal(15)`부터 `get_next`로 이동하면서 `find_greater(30)` 직전까지 방문합니다. 결과는 `20`, `30`이고 `40`에서 멈춥니다. 내림차순에서는 `find_greater_equal(30)`부터 `find_greater(15)` 직전까지 방문하면 `30`, `20` 순서로 조회됩니다.

**기본 API** — `parent = NULL`, `link = &tree.root`로 시작합니다. `*link`가 `NULL`이 아닌 동안 `parent = *link`로 갱신하고 키를 비교합니다. 중복 키는 거부하고, 비교 결과에 따라 `&parent->left` 또는 `&parent->right`로 이동합니다. 빈 위치에서 `lwc_rbtree_insert(&tree, parent, link, node)`를 호출합니다.

**최악 시간 복잡도** — 키 비교가 O(1)이면 삽입, 삭제, 검색, 경계 조회, 개별 항목 이동은 O(log n)입니다. 경계를 찾아 연속된 항목 k개를 방문하는 데 O(log n + k), 전체 순회에 O(n)이 걸립니다. 초기화, 비우기, 항목 수 조회, 빈 트리 확인은 O(1)입니다.

### AVL 트리

```c
#include <lwc/avltree.h>

struct item {
    unsigned int key;
    struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **API** — 생성되는 `item_tree_*` 함수와 키 정의, 순회 규칙은 [레드 블랙 트리](#레드-블랙-트리)와 같습니다. `LWC_FOREACH` 순회 중 현재 항목을 삭제할 수 있습니다. 기본 API의 접두사는 `lwc_avltree_*`입니다.
- **균형** — 각 노드는 부모·자식 포인터와 균형값을 저장합니다. 균형값은 오른쪽 서브트리 높이에서 왼쪽 서브트리 높이를 뺀 값입니다. 삽입이나 삭제를 마치면 모든 노드의 균형값은 −1, 0, 1 중 하나입니다.
- **복잡도** — 키 비교가 O(1)이면 삽입, 삭제, 검색은 최악의 경우에도 O(log n)입니다. 삽입과 삭제는 부모 포인터를 따라가며 O(1)의 추가 공간을 사용합니다. 전체 순회는 O(n)입니다.

**[점수별 등급 조회 예제](examples/src/avltree.c)** — 브론즈, 실버, 골드의 최소 점수를 각각 0점, 100점, 200점으로 등록합니다. 150점에서 `find_less_equal`로 현재 등급인 실버를, `find_greater`로 50점을 더 얻으면 도달할 골드를 찾습니다. 내림차순에서는 `find_greater_equal(150)`로 실버를 찾고, 전체 순회 시 골드, 실버, 브론즈 순서로 방문합니다.

### 이진 힙

```c
#include <lwc/heap.h>

struct timer {
    unsigned int deadline;
    struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(timer_heap, struct timer, node, LWC_KEY_UINT_ASC(deadline))
#include <lwc/template.h>
```

- **저장 방식** — 호출자가 `struct lwc_heap_node* nodes[3]`처럼 노드 포인터 배열을 준비합니다. 배열 길이가 힙의 최대 항목 수이며, 사용 중에는 배열의 주소를 유지합니다. 각 내장 노드는 자신의 배열 인덱스를 저장합니다.
- **우선순위** — `LWC_KEY_UINT_ASC(deadline)`은 만료 시각이 가장 이른 타이머부터 꺼내는 최소 힙을, `LWC_KEY_UINT_DESC(deadline)`은 가장 늦은 타이머부터 꺼내는 최대 힙을 만듭니다. 우선순위가 같은 항목을 여러 개 넣을 수 있으며, 꺼낼 때 삽입 순서는 보장하지 않습니다.
- **순회** — `LWC_FOREACH`는 사용 중인 배열 칸을 인덱스 순서로 방문합니다. 힙을 변경하면 반복자가 무효화됩니다. 우선순위 순으로 처리하려면 `pop`을 반복 호출합니다.

| 호출 | 동작 |
|---|---|
| `timer_heap_init(&heap, nodes, 3)` | 배열이 `NULL`이거나 용량이 0이면 `false` 반환. 성공하면 빈 힙으로 초기화하고 `true` 반환 |
| `timer_heap_insert(&heap, &timer)` | 삽입 성공 시 `true` 반환. 힙이 가득 차면 힙과 타이머를 그대로 두고 `false` 반환 |
| `timer_heap_get_top(&heap)`, `timer_heap_pop(&heap)` | 가장 일찍 만료되는 타이머를 반환하며 `pop`은 해당 타이머를 힙에서 제거. 빈 힙이면 둘 다 `NULL` 반환 |
| `timer_heap_remove(&heap, &timer)` | 힙에 등록된 특정 타이머 취소 |
| `timer_heap_update(&heap, &timer)` | 힙에 등록된 타이머 하나의 만료 시각을 변경한 직후 호출해 힙 순서 복원 |
| `timer_heap_clear(&heap)` | 항목 수만 0으로 초기화. 배열에 남은 포인터와 노드의 이전 인덱스는 재삽입 전까지 사용 금지 |

**[타이머 예제](examples/src/heap.c)** — `sample`, `send`, `retry`의 만료 시각을 각각 10ms, 30ms, 20ms로 등록합니다. `retry`를 5ms로 앞당기고 `send`를 취소하면 `retry`, `sample` 순서로 꺼낼 수 있습니다. 같은 두 타이머를 최대 힙에 넣으면 `sample`, `retry` 순서로 꺼낼 수 있습니다.

**기본 API** — `lwc_heap_insert`, `lwc_heap_remove`, `lwc_heap_update`, `lwc_heap_pop`의 마지막 인자로 노드 비교 함수를 전달합니다. 첫 번째 노드의 우선순위가 더 높으면 음수, 같으면 0, 더 낮으면 양수를 반환합니다. 같은 힙에는 항상 동일한 비교 순서를 사용합니다.

**시간 복잡도** — 키 비교가 O(1)이면 삽입, 삭제, 최상위 항목 꺼내기, 우선순위 변경은 최악의 경우에도 O(log n)입니다. 초기화, 비우기, 최상위 항목 조회, 항목 수와 용량 조회, 빈 힙과 가득 찬 힙 확인은 O(1)입니다. 전체 순회는 O(n)입니다.

### 큐와 스택

```c
#include <lwc/queue.h>
#include <lwc/stack.h>

struct event {
    int id;
};

#define LWC_TEMPLATE LWC_QUEUE(event_queue, struct event*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_STACK(event_stack, struct event*)
#include <lwc/template.h>
```

큐는 원형 배열을 사용합니다. 스택은 배열의 첫 칸부터 항목을 연속으로 저장하며, 비어 있지 않을 때 맨 위 항목은 `items[count - 1]`에 있습니다. 호출자가 자료구조마다 별도의 고정 용량 배열을 준비합니다. 예를 들어 `struct event* items[3]`처럼 선언합니다. 1 이상의 모든 용량을 지원하며 배열의 모든 칸을 사용할 수 있습니다.

| 연산 | FIFO 큐 | LIFO 스택 |
|---|---|---|
| `push` | 큐의 뒤에 추가 | 스택의 맨 위에 추가 |
| `pop` | 가장 먼저 넣은 항목 제거 | 가장 나중에 넣은 항목 제거 |
| 삭제 없이 조회 | `get_first`, `get_last` | `get_top` |
| `LWC_FOREACH` | 먼저 넣은 항목부터 순회 | 맨 위에서 아래로 순회 |

- **초기화** — `event_queue_init(&queue, items, 3)`으로 빈 큐를 초기화합니다. 큐와 스택 모두 배열이 `NULL`이거나 용량이 0이면 기존 상태를 유지하고 `false`를 반환합니다.
- **소유권** — 사용 중인 배열의 주소를 유지합니다. 포인터를 저장할 때는 해당 항목을 모두 제거할 때까지 객체를 유지합니다. 같은 포인터와 널 포인터도 여러 번 넣을 수 있습니다.
- **경계 조건** — 가득 차면 `push`가 `false`를 반환합니다. 비어 있으면 `pop`과 원소 조회 함수는 모두 `false`를 반환하고 출력값을 그대로 둡니다.
- **상태 관리** — 두 자료구조 모두 `get_count`, `get_capacity`, `is_empty`, `is_full`을 제공합니다. `clear`는 배열 내용을 그대로 두고 자료구조를 비웁니다.
- **순회** — 자료구조를 변경하면 반복자가 무효화됩니다. 전체 순회는 O(n), 개별 연산은 O(1)입니다.

**[이벤트 큐](examples/src/queue.c)** — 용량이 2인 큐가 가득 차면 `connect`를 꺼내고 `close` 삽입을 다시 시도합니다. 이후 `send`, `close` 순서로 꺼냅니다.

**[실행 취소 스택](examples/src/stack.c)** — `insert`, `move`, `resize`를 차례로 넣은 다음 `pop`을 반복 호출해 역순으로 작업을 취소합니다.

### 링 버퍼

링 버퍼는 고정 용량의 원형 배열에 항목을 저장합니다. 기존 항목을 보존하려면 `push`를, 최신 항목을 유지하려면 `push_force`를 사용합니다. [두 칸짜리 링 버퍼 예제](examples/src/ringbuffer.c)에서 `push`는 `20` 삽입을 거부하고 `[0, 10]`을 유지합니다. `push_force`로 `[connect, send]`에 `close`를 넣으면 `connect`를 덮어쓰고 `[send, close]`가 남습니다.

```c
#include <lwc/ringbuffer.h>

struct event {
    const char* name;
};

#define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event*)
#include <lwc/template.h>
```

`struct event* items[2]`를 준비해 `event_buffer_init(&buffer, items, 2)`를 호출합니다. 1 이상의 모든 용량을 지원합니다. 배열이 `NULL`이거나 용량이 0이면 기존 상태를 유지하고 `false`를 반환합니다.

| 연산 | 빈칸이 있을 때 | 가득 찼을 때 |
|---|---|---|
| `push(&buffer, item)` | 삽입하고 `true` 반환 | 삽입을 거부하고 `false` 반환. 기존 항목 유지 |
| `push_force(&buffer, item, &evicted)` | 삽입하고 `true` 반환. `evicted` 유지 | 가장 오래된 값을 `evicted`에 복사하고 새 값으로 덮어쓴 뒤 `false` 반환 |

두 함수 모두 **삽입 전에 빈칸이 있었는지**를 반환합니다. `false`를 반환했을 때 `push`는 삽입을 거부했지만 `push_force`는 이미 새 항목을 삽입한 상태입니다. `evicted`는 `push_force`가 `false`를 반환했을 때만 읽습니다. 덮어쓴 값이 필요 없으면 마지막 인자로 `NULL`을 전달합니다.

| 연산 | 동작 |
|---|---|
| `pop(&buffer, &item)` | 가장 오래된 값을 꺼내 `item`에 저장하고 `true`를 반환합니다. 비어 있으면 `item`을 그대로 두고 `false`를 반환합니다. 값이 필요 없으면 `NULL`을 전달합니다. |
| `get_first`, `get_last`, `get_at` | 가장 오래된 값, 최신 값, 지정한 인덱스의 값을 각각 출력 변수에 복사하고 `true` 반환. 가장 오래된 항목의 인덱스는 0이며 원소가 없거나 출력 인자가 `NULL`이면 `false` 반환 |
| `get_count`, `get_capacity`, `is_empty`, `is_full` | 항목 수, 용량, 빈 상태, 가득 찬 상태 확인 |
| `clear` | 배열 내용을 그대로 두고 버퍼를 비움 |
| `LWC_FOREACH` | 가장 오래된 항목부터 최신 항목까지 순회. 버퍼를 변경하면 반복자가 무효화됨 |

사용 중에는 배열의 주소를 유지합니다. 같은 포인터를 여러 번 넣을 수 있으므로 덮어쓴 포인터가 버퍼에 남아 있을 수 있습니다. 마지막으로 남은 포인터가 제거될 때까지 항목을 유지합니다. 개별 연산은 O(1), 전체 순회는 O(n)입니다.

### 덱과 배열 리스트

```c
#include <lwc/arraylist.h>
#include <lwc/deque.h>

struct job {
    int id;
};

#define LWC_TEMPLATE LWC_DEQUE(job_deque, struct job*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(job_list, struct job*)
#include <lwc/template.h>
```

덱은 원형 배열에 항목을 저장합니다. 배열 리스트는 배열의 첫 칸부터 `count`개를 연속으로 사용합니다. 두 자료구조 모두 인덱스는 0부터 시작하며 용량은 고정됩니다.

- **저장 공간** — 자료구조마다 별도의 배열을 준비합니다. 예를 들어 작업 포인터 3개를 저장하려면 `struct job* items[3]`을 사용합니다. 사용 중에는 배열의 주소를 유지합니다. 같은 포인터를 여러 번 넣을 수 있으며, 마지막으로 남은 포인터를 제거할 때까지 항목을 유지합니다.
- **초기화** — `job_deque_init(&jobs, deque_items, 3)`과 `job_list_init(&list, list_items, 3)`은 각각 세 칸을 모두 사용할 수 있는 빈 자료구조를 만듭니다. 배열이 `NULL`이거나 용량이 0이면 기존 상태를 유지하고 `false`를 반환합니다.
- **삽입과 교체** — 성공하면 `true`를 반환합니다. 인덱스가 범위를 벗어나거나 가득 찬 상태에서 삽입하면 기존 상태를 유지하고 `false`를 반환합니다.
- **조회와 삭제** — `struct job* job`을 선언하고 `job_list_get_at(&list, 1, &job)`이나 `job_list_remove_at(&list, 1, &job)`을 호출하면 인덱스 1의 포인터를 `job`에 복사하고 `true`를 반환합니다. `remove_at`만 해당 원소를 삭제합니다. 인덱스가 범위를 벗어나면 두 함수 모두 `false`를 반환합니다.
- **상태 관리** — 두 자료구조 모두 `get_count`, `get_capacity`, `is_empty`, `is_full`을 제공합니다. `clear`는 배열 내용을 그대로 두고 자료구조를 비웁니다.
- **순회** — `LWC_FOREACH`는 첫 항목부터 마지막 항목까지 O(n)에 순회합니다. 자료구조를 변경하면 반복자가 무효화됩니다.

| 연산 | 덱 | 배열 리스트 | 최악 시간 복잡도 |
|---|---|---|---|
| 맨 앞에 삽입 | `push_first` | `add_first` | 덱 O(1), 배열 리스트 O(n) |
| 맨 뒤에 삽입 | `push_last` | `add_last` | O(1) |
| 첫 항목 삭제 | `pop_first` | `remove_first` | 덱 O(1), 배열 리스트 O(n) |
| 마지막 항목 삭제 | `pop_last` | `remove_last` | O(1) |
| 항목 조회 | `get_first`, `get_last`, `get_at` | `get_first`, `get_last`, `get_at` | O(1) |
| 0 이상 `count` 이하의 위치에 삽입 | — | `insert_at(&list, index, item)` | O(n), 맨 뒤는 O(1) |
| 기존 항목 교체, 가득 찬 경우에도 가능 | — | `set_at(&list, index, item)` | O(1) |
| 순서를 유지하며 삭제 | — | `remove_at(&list, index, &item)` | O(n) |
| 삭제한 자리에 마지막 항목 이동 | — | `swap_remove_at(&list, index, &item)` | O(1) |

**[작업 덱](examples/src/deque.c)** — `sample`과 `log`를 맨 뒤에 추가한 뒤 `alarm`을 맨 앞에 추가합니다. `pop_last`로 `log`를 취소하고 `pop_first`를 두 번 호출하면 `alarm`, `sample` 순서로 작업을 꺼냅니다.

**[장치 배열 리스트](examples/src/arraylist.c)** — `[led, fan, sensor, motor]`에서 인덱스 1을 삭제합니다. 첫 삭제에서는 `fan`을 받아 다시 넣고, 두 번째 삭제에서는 출력 인자에 `NULL`을 전달합니다. `remove_at`은 `[led, sensor, motor]`를, `swap_remove_at`은 `[led, motor, sensor]`를 남깁니다.

### 구간 집합

네 가지 구간 집합 모두 닫힌 구간 `[first, last]` 안에서 부호 있는 정수나 부호 없는 정수를 관리합니다. 초기화 후 연산은 동일합니다. [패킷 수신 예제](examples/src/rangeset.c)에서는 배열 슬롯 두 개로 0번부터 9번까지의 패킷 수신 여부를 관리합니다. 4번 패킷을 받으면 `[0, 3]`과 `[5, 9]`가 `[0, 9]`로 합쳐집니다.

| 템플릿 | `packet_set`의 고정 저장 공간 | 적합한 경우 |
|---|---|---|
| `LWC_RANGESET` | `packet_set_range ranges[N]` | 구간 수가 적고 순차 순회가 잦을 때 |
| `LWC_RANGESET_BITMAP` | `uint32_t words[W]` | 범위가 한정적이고 단일 값 변경이나 비트맵 입력이 잦을 때 |
| `LWC_RANGESET_RBTREE` | `packet_set_node nodes[N]` | 독립 구간이 많고 삽입과 삭제가 잦을 때 |
| `LWC_RANGESET_AVLTREE` | `packet_set_node nodes[N]` | 독립 구간이 많고 AVL 트리로 균형을 유지할 때 |

고정형은 `init(self, storage, length, first, last)`에 배열과 **배열 원소 수**를 전달합니다. N은 동시에 저장할 수 있는 최대 구간 수입니다. W는 허용 정수 하나당 1비트씩 전체 범위를 담는 데 필요한 32비트 워드 수 이상이어야 합니다. 고정 배열과 고정 비트맵은 헤더만으로 사용할 수 있습니다. 고정 트리는 라이브러리의 트리와 메모리 풀 함수를 사용합니다. 네 방식 모두 `LWC_RANGESET_TMPL_INITIALIZER`를 사용하며 [동적 할당](#동적-메모리-관리)도 지원합니다.

```c
#include <lwc/rangeset.h>

#define LWC_TEMPLATE LWC_RANGESET(packet_set, unsigned int)
#include <lwc/template.h>

int main(void) {
    packet_set received = LWC_RANGESET_TMPL_INITIALIZER;
    packet_set_range ranges[2];

    if(!packet_set_init(&received, ranges, 2, 0, 9))
        return 1;

    if(!packet_set_insert_range(&received, 0, 3))
        return 1;

    if(!packet_set_insert_range(&received, 5, 9))
        return 1;

    if(!packet_set_insert(&received, 4))
        return 1;

    return packet_set_is_complete(&received) ? 0 : 1;
}
```

- **저장 공간** — `init`은 빈 집합으로 시작합니다. 경계값이 뒤바뀌거나 저장 공간이 없거나 부족하면 실패합니다. `clear`는 지정한 범위를 유지하며 동적 트리에서는 모든 노드를 해제합니다. 구간 집합에서 `get_capacity`는 제거했습니다.
- **삽입과 삭제** — `insert`와 `remove`는 정수 하나를, `insert_range`와 `remove_range`는 양 끝값을 포함한 구간을 처리합니다. 겹치거나 인접한 구간은 합쳐지고 구간 중간을 삭제하면 둘로 나뉩니다. 이미 존재하는 값을 삽입하거나 없는 값을 삭제해도 성공합니다.
- **비트맵 삽입** — `insert_bitmap(self, start, bitmap, capacity)`은 i번 비트가 1이면 `start + i`를 추가합니다. `bitmap`에는 `const uint32_t*`를, `capacity`에는 1 이상의 **유효 비트 수**를 전달합니다. [`LWC_BITMAP`](#비트맵)과 같이 첫 워드의 최하위 비트가 0번입니다. 0인 비트는 기존 값에 영향을 주지 않고 마지막 워드의 미사용 상위 비트는 무시합니다. [예제](examples/src/rangeset.c)에서는 0부터 시작하는 10비트 값 `0x3ef`로 위 두 구간을 한 번에 삽입합니다.
- **비트맵 범위** — 비트맵이 `NULL`이거나 비트 수가 0이거나 비트에 대응하는 범위가 초기화 시 지정한 범위를 벗어나면 기존 상태를 유지하고 `false`를 반환합니다. 범위를 벗어난 비트가 0이어도 마찬가지입니다. 입력 비트맵은 집합의 저장 공간과 별도로 준비합니다.
- **비트맵 부분 삽입** — `insert_bitmap`은 기존 구간과 겹치거나 인접한 구간을 먼저 합칩니다. 이후 남은 슬롯에 독립 구간을 작은 값부터 채웁니다. 공간이 부족하거나 확장에 실패하면 반영한 결과를 유지하고 `false`를 반환합니다. 예를 들어 슬롯 두 개에 `[1, 1] [3, 3]`이 있을 때 2, 5, 7을 추가하면 `[1, 3] [5, 5]`가 남습니다. 공간 확보 후 같은 비트맵으로 재시도하면 7도 추가됩니다. 비트맵 방식은 초기화할 때 모든 유효한 입력을 담을 공간을 확보합니다.
- **단일 값·구간 삽입과 삭제** — 양 끝값이 뒤바뀌거나 지정한 범위를 벗어나거나 공간이 부족하면 기존 상태를 유지하고 `false`를 반환합니다. 독립된 구간을 추가하거나 구간이 둘로 나뉠 때는 배열 슬롯이나 트리 노드가 하나 더 필요합니다.
- **조회** — `is_complete`는 초기화할 때 지정한 범위의 모든 정수가 있는지 확인합니다. `contains`는 정수 하나를, `contains_range`는 닫힌 구간 전체를 포함하는지 확인합니다. `intersects`는 조회 구간이 지정한 범위를 벗어나도 하나 이상 겹치면 `true`를 반환합니다. 양 끝값이 뒤바뀐 구간을 조회하면 `false`를 반환합니다.
- **검색과 순회** — `find(self, value, out)`은 해당 정수를 포함하는 구간을 별도의 출력 변수에 복사합니다. 값이 없거나 출력 인자가 `NULL`이면 출력값을 유지하고 `false`를 반환합니다. `LWC_FOREACH`는 `const packet_set_range*`로 구간을 오름차순으로 방문합니다. 비트맵 반복자는 내부의 구간 객체를 재사용하므로 값이 계속 필요하면 다음 구간으로 이동하기 전에 복사합니다. 집합을 변경하면 반복자와 구간 포인터가 무효화됩니다.
- **시간 복잡도** — `is_complete`는 네 방식 모두 O(1)입니다. 구간이 n개일 때 배열과 트리의 조회는 O(log n), 순회는 O(n)입니다. 배열의 삽입·삭제는 최악의 경우 O(n), b비트 비트맵 삽입은 O(n + b)입니다. 트리에서 노드 k개에 영향을 주는 구간 변경은 최악의 경우 O((k + 1) log(n + 1))입니다. 비트맵에서 단일 값의 조회·삽입·삭제는 O(1)이며 나머지 연산은 해당 워드를 순회합니다.

### 비트맵

`LWC_BITMAP`은 헤더만으로 사용할 수 있습니다. 비트 수는 컴파일 시점에 결정되는 양의 정수 상수식으로 지정합니다. 각 객체는 `uint32_t` 배열인 `words`만 내장합니다. 구조체를 대입하면 배열 전체가 복사되어 두 객체를 독립적으로 사용할 수 있습니다.

```c
#include <lwc/bitmap.h>

#define LWC_TEMPLATE LWC_BITMAP(channel_flags, 10)
#include <lwc/template.h>

int main(void) {
    channel_flags active = LWC_BITMAP_TMPL_INITIALIZER;

    if(!channel_flags_set(&active, 9))
        return 1;

    return channel_flags_test(&active, 9) ? 0 : 1;
}
```

- **초기화** — `LWC_BITMAP_TMPL_INITIALIZER`로 선언하거나 `channel_flags_init(&active)`를 호출하면 모든 비트가 0이 됩니다. [채널 상태 저장 예제](examples/src/bitmap.c)에서는 9번 채널을 끄기 전에 비트맵을 복사해 이전 상태를 보관합니다.
- **개별 비트** — `set`은 비트를 1로, `unset`은 0으로 만들고 `flip`은 값을 반전합니다. 위 예제에서는 인덱스가 0부터 9 사이이면 이미 원하는 값인 경우에도 `true`를 반환합니다. 범위를 벗어나면 상태를 유지하고 `false`를 반환합니다. `test`는 유효한 인덱스의 비트가 1일 때만 `true`를 반환합니다.
- **저장 방식** — 0번 비트는 `words[0]`의 최하위 비트입니다. 배열을 직접 수정해도 마지막 워드의 미사용 상위 비트는 조회에서 제외됩니다. `clear`는 모든 비트를 0으로, `fill`은 유효한 비트를 1로, 미사용 비트를 0으로 만듭니다.
- **상태 조회** — `get_capacity`는 선언한 비트 수를, `get_count`는 1인 비트 수를 반환합니다. `is_empty`는 1인 비트를, `is_full`은 0인 비트를 발견하는 즉시 `false`를 반환합니다.
- **비트 수 계산** — GCC와 Clang은 비트 수 계산용 내장 함수를 사용합니다. x86과 x64에서는 컴파일 대상이 `POPCNT`를 지원할 때만 사용합니다. MSVC의 x86과 x64 빌드에서는 스레드별로 첫 호출 시 CPU의 `POPCNT` 지원 여부를 확인해 저장합니다. 내장 함수를 사용하지 않는 경우에는 SWAR 방식으로 계산합니다.
- **시간 복잡도** — 개별 비트 연산과 `get_capacity`는 O(1)입니다. 워드가 w개일 때 나머지 연산은 최악의 경우 O(w)입니다.

### 메모리 풀

호출자가 준비한 버퍼를 같은 크기의 블록으로 나누어 할당합니다. 풀에는 첫 번째 빈 블록을 가리키는 포인터 하나만 저장합니다. 블록이 n개이면 `init`은 O(n), `alloc`, `free`, `is_full`은 각각 O(1)입니다.

```c
#include <lwc/mempool.h>

struct job {
    int id;
};

#define LWC_TEMPLATE LWC_MEMPOOL(job_pool, struct job)
#include <lwc/template.h>

int main(void) {
    job_pool pool;
    job_pool_block blocks[2];
    struct job* job;

    if(!job_pool_init(&pool, blocks, 2))
        return 1;

    job = job_pool_alloc(&pool);
    if(job == NULL)
        return 1;

    job->id = 7;
    job_pool_free(&pool, job);
    return 0;
}
```

- **타입별 저장 공간** — 템플릿이 생성하는 `job_pool_block` 공용체는 항목과 연결 포인터에 필요한 크기와 정렬을 보장합니다. 포인터보다 작은 항목도 사용할 수 있습니다. `job_pool`은 `struct lwc_mempool`을 내장하고 `sizeof(job_pool_block)`을 블록 크기로 사용합니다.
- **바이트 버퍼** — 기본 API에서는 `struct lwc_mempool`과 최소 `block_size * capacity`바이트의 쓰기 가능한 버퍼를 준비하고 `lwc_mempool_init(&pool, buf, block_size, capacity)`를 호출합니다. 블록 크기는 최소 `sizeof(void*)`여야 합니다. 버퍼를 포인터 경계에 맞춰 정렬할 필요는 없습니다.
- **링크** — 두 API 모두 같은 구현을 사용합니다. `lwc` 라이브러리를 링크하거나 [`src/mempool.c`](src/mempool.c)를 프로그램과 함께 컴파일합니다.
- **초기화** — `init`은 각 블록의 첫 `sizeof(void*)`바이트에 다음 블록의 주소를 기록해 배열 순서대로 연결합니다. 두 API 모두 버퍼가 `NULL`이거나 용량이 0이거나 전체 크기가 `SIZE_MAX`를 초과하면 풀과 버퍼를 변경하지 않고 `false`를 반환합니다.
- **할당** — `alloc`은 처음에는 배열 순서대로 블록을 할당하며 반환된 블록이 있으면 가장 최근에 반환한 블록부터 재사용합니다. 블록 내용은 초기화하지 않으며 빈 블록이 없으면 `NULL`을 반환합니다.
- **수명** — 사용 중에는 저장 공간의 주소를 유지합니다. 항목을 모든 자료구조에서 제거한 뒤 할당한 풀에 `free`로 한 번만 반환합니다. 반환 시 블록의 앞부분을 덮어씁니다. `free`에 `NULL`을 전달하면 아무 동작도 하지 않습니다.
- **재초기화** — 모든 항목을 다른 자료구조에서 제거한 뒤 같은 인자로 `init`을 다시 호출합니다. 기존 할당은 모두 무효화되며 다음 할당은 첫 블록부터 시작합니다. 무효화된 포인터는 `free`에 전달하면 안 됩니다.
- **상태 조회** — 빈 블록이 없으면 `is_full`이 참입니다. 할당 개수가 필요하면 호출자가 직접 관리합니다.

**[블록 재사용 예제](examples/src/mempool.c)** — `sample`과 `log`에 두 블록을 모두 할당하면 세 번째 할당은 `NULL`을 반환합니다. `sample`의 블록을 반환한 뒤 `send`에 같은 주소가 할당되는지 확인합니다. `log`와 `send`의 블록을 반환하면 두 블록을 다시 사용할 수 있습니다.

### 문자열 인터닝

`-DLWC_ENABLE_ALLOCATOR=ON`으로 빌드하고 [`<lwc/strintern.h>`](include/lwc/strintern.h)를 포함한 뒤 `lwc::lwc`를 연결합니다. 문자열 인터닝 테이블(`struct lwc_strintern`)은 내용이 같은 C 문자열의 복사본을 하나만 보관합니다. 같은 테이블에서 얻은 유효한 포인터끼리는 주소를 비교해 문자열이 같은지 확인할 수 있습니다.

[토픽 이름 공유 예제](examples/src/strintern.c)에서 송신자와 수신자가 각각 `"temperature"`로 `lwc_strintern_acquire`를 호출합니다. 둘은 같은 포인터를 받고 참조를 하나씩 갖습니다. 송신자가 참조를 반환해도 수신자는 문자열을 계속 읽을 수 있습니다. 수신자까지 참조를 반환하면 테이블이 복사본을 해제합니다.

- **초기화** — 호출자가 `struct lwc_avltree` 배열을 준비하고 `lwc_strintern_init(&table, buckets, bucket_count)`를 호출합니다. 초기화 시 동적 할당은 없으며 배열이 `NULL`이거나 버킷 수가 0이면 `false`를 반환합니다. 테이블을 사용하는 동안 배열의 주소를 유지하고 해당 테이블 전용으로 사용합니다. `LWC_STRINTERN_INITIALIZER`는 테이블의 필드를 0으로만 초기화합니다.
- **조회** — 32비트 djb2 해시값으로 `hash % bucket_count`를 계산해 버킷을 선택합니다. 해당 버킷에 서로 다른 문자열이 M개일 때 AVL 트리에서 O(log M)개의 노드를 방문합니다. 키의 상위 32비트에는 문자열의 바이트 길이, 하위 32비트에는 해시값을 저장합니다. 길이순 정렬은 각 버킷 안에서만 유지됩니다. 두 값이 모두 같으면 원본 바이트를 비교해 해시 충돌을 구분합니다.
- **공유** — `lwc_strintern_acquire`는 호출에 성공할 때마다 참조를 하나씩 획득합니다. 빈 문자열을 허용하고 대소문자를 구분합니다. 입력이 `NULL`이거나 종료 문자를 제외한 길이가 `UINT32_MAX`바이트를 초과할 때, 또는 할당 실패나 오버플로가 발생할 때는 테이블을 변경하지 않고 `NULL`을 반환합니다. `lwc_strintern_get_count`는 서로 다른 문자열 수를 반환합니다.
- **수명** — 참조를 획득할 때마다 같은 테이블과 반환받은 포인터로 `lwc_strintern_release`를 한 번씩 호출합니다. 다른 참조가 남아 있으면 O(1), 마지막 참조를 반환하면 저장된 해시값으로 버킷을 찾아 O(log M)에 항목을 삭제합니다. `lwc_strintern_clear`는 모든 버킷을 순회하며 참조를 무효화합니다. 같은 버킷 배열로 테이블을 바로 재사용할 수 있습니다.

### 빌드 및 테스트

- **빌드 도구** — CMake 3.20 이상
- **실행 위치** — 저장소 루트
- **단독 빌드 기본값** — 정적 라이브러리와 단위 테스트를 빌드합니다. 단일 구성 생성기에서 빌드 타입을 지정하지 않으면 `RelWithDebInfo`를 사용합니다.

**예제 포함 빌드 및 단위 테스트 실행**

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DLWC_ENABLE_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L unit --output-on-failure
```

| CMake 옵션 | 기본값 | 활성화 시 동작 |
|---|---|---|
| `BUILD_SHARED_LIBS` | `OFF` | 공유 라이브러리 빌드 |
| `BUILD_TESTING` | `ON` | 단독 빌드에서 단위 테스트 빌드 및 등록 |
| `LWC_INSTALL` | 단독 빌드 시 `ON`, 하위 디렉터리로 추가 시 `OFF` | 라이브러리, 헤더, 라이선스 및 CMake 패키지 설치 |
| `LWC_ENABLE_EXAMPLES` | `OFF` | 예제 프로그램 빌드 |
| `LWC_ENABLE_ALLOCATOR` | `OFF` | [할당자 설정 API](include/lwc/allocator.h), [동적 템플릿](#동적-메모리-관리), [문자열 인터닝](#문자열-인터닝) 활성화 |
| `LWC_ENABLE_WERROR` | `OFF` | 컴파일러 경고를 오류로 처리 |
| `LWC_ENABLE_SANITIZERS` | `OFF` | 지원하는 GCC 및 Clang 환경에서 AddressSanitizer와 UndefinedBehaviorSanitizer 활성화 |
| `LWC_BUILD_RANDOMIZED_TESTS` | `OFF` | `BUILD_TESTING=ON`일 때 [기본 자료구조의 무작위 테스트](test/randomized/README.md) 추가 |
| `LWC_BUILD_BENCHMARKS` | `OFF` | `BUILD_TESTING=ON`일 때 [기본 자료구조의 벤치마크](test/benchmark/README.md) 추가 |
| `LWC_ENABLE_COVERAGE` | `OFF` | GCC에서 [단위 테스트 커버리지 측정](test/coverage/README.md) 활성화 |

#### 할당자 설정

`-DLWC_ENABLE_ALLOCATOR=ON`으로 빌드하고 `<lwc/allocator.h>`를 포함한 뒤 `lwc::lwc`를 연결합니다. 동적 자료구조와 문자열 인터닝 테이블은 전역 할당자를 공유하며 기본 함수 쌍은 `malloc`과 `free`입니다. 사용자 정의 할당자는 각 저장 타입에 필요한 정렬을 보장해야 합니다.

사용자 정의 할당자는 최초 할당 전에 설정합니다. **할당된 메모리가 남아 있는 동안에는 할당자를 변경하지 않습니다.** 변경하려면 모든 동적 자료구조에 `fini`를 호출하고 모든 문자열 인터닝 테이블을 비운 뒤 이 할당자로 할당한 나머지 메모리도 모두 해제합니다. 이 규약은 호출자가 지켜야 하며 여러 스레드에서 할당자 사용과 변경이 겹치지 않도록 동기화합니다.

`lwc_set_allocator(&allocator)`는 `struct lwc_allocator`의 두 함수 포인터를 복사합니다. 인자나 함수 포인터 중 하나라도 `NULL`이면 기존 설정을 유지하고 `false`를 반환합니다. `lwc_get_allocator()`는 현재 함수 쌍의 복사본을 반환합니다.

#### 다른 CMake 프로젝트에서 lwc 사용하기

**소스에서 빌드** — 프로젝트의 `lightweight-collections` 하위 디렉터리에 이 저장소를 두고, 상위 `CMakeLists.txt`에서 `my_app` 타깃을 정의한 뒤 다음 두 줄을 추가합니다.

```cmake
add_subdirectory(lightweight-collections)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

상위 프로젝트의 빌드 타입을 그대로 유지하며, 상위 프로젝트에서 `BUILD_TESTING`을 켜도 lwc 테스트는 빌드하지 않습니다. `add_subdirectory()`로 추가하면 기존 `lwc` 타깃도 사용할 수 있습니다.

**설치한 패키지 사용** — 라이브러리 저장소 루트에서 다음 명령을 실행합니다. `/path/to/prefix`는 원하는 설치 경로로 바꿉니다.

```sh
cmake -S . -B build/install -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/install --config Release
cmake --install build/install --config Release --prefix /path/to/prefix
```

애플리케이션의 CMake 구성 시 `-DCMAKE_PREFIX_PATH=/path/to/prefix`를 지정하고, 애플리케이션의 `CMakeLists.txt`에서 설치한 타깃을 연결합니다.

```cmake
find_package(lwc CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

설치 전에도 같은 `find_package()` 호출을 사용할 수 있습니다. `LWC_INSTALL=ON`으로 lwc를 빌드한 뒤 애플리케이션을 구성할 때 `-Dlwc_DIR=/path/to/lightweight-collections/build/install`로 라이브러리의 빌드 디렉터리를 지정합니다.
