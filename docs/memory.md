# Memory requirements

[All collections](../README.md#collections) · [Quick start](../README.md#quick-start) · [Dynamic storage](templates.md#dynamic-storage) · [한국어](ko/memory.md)

The table shows how much memory one collection needs with GCC's default x86 layouts. The first term is the size of the collection object. The other terms cover embedded nodes, arrays and buffers. Allocator overhead is excluded. Use `sizeof` on your target to account for differences in pointer size, alignment and padding.

- **N** — Number of items with an embedded node, including the root of a tree.
- **C** — Capacity in slots, bits or blocks. The full array is required even when the collection is empty.
- **E** — Bytes per array element, `sizeof(items[0])`.
- **B** — Number of buckets in the hash set, hash map or string intern table.
- **S** — Bytes per pool block. Use the generated block size, such as `sizeof(item_pool_block)`.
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
| Deque | `16 + E × C` | `32 + E × C` |
| Array list | `12 + E × C` | `24 + E × C` |
| Bitmap | `4 × ⌈C / 32⌉` | `4 × ⌈C / 32⌉` |
| Fixed memory pool | `4 + C × S` | `8 + C × S` |
| Dynamic memory pool (K chunks) | `16 + C × S + 4 × K` | `32 + C × S + 8 × K` |
| String intern table | `12 + 8 × B + 28 × N + T` | `24 + 16 × B + 48 × N + T` |

To include the items themselves, count each object once. Allow extra space for any active iterators.

- **Intrusive collections** — Replace the term containing `N` with `N × sizeof(your_item_type)` to include the node, payload and padding. Keep the bucket array term for hash sets and the node pointer array term for heaps.
- **Hash maps** — The entry array takes `C × sizeof(item_map_entry)` bytes, including both keys and values. For pointer keys or values, add the size of each distinct object they reference.
- **Queues, stacks, deques and array lists** — The array already includes the values. For pointers, add the size of each distinct object they reference.
- **Memory pools** — The blocks already include space for the items.

**Examples on x86-64**

- In the [quick start](../README.md#quick-start), `int_queue` and `int buffer[4]` together use `32 + 4 × 4 = 48` bytes.
- The [linked list example](collections/linkedlist.md) uses 24 bytes for `item_list` and 24 bytes for each `struct item`. The list and its two items total 72 bytes. Each item already includes its 16-byte node.
- A 100-slot queue of `int` values needs `32 + 4 × 100 = 432` bytes. For `int*`, the queue and array need `32 + 8 × 100 = 832` bytes, plus the referenced integers.

## Node lifetime

- **Ownership** — Keep linked items at stable addresses. Unlink each item from every collection before freeing it.
- **Membership** — Insert only unlinked nodes. To link one item into multiple collections at once, use one node per collection.
- **Removal** — `remove` unlinks an item that belongs to the collection without freeing it.
- **Clearing** — `clear` empties the collection and invalidates its iterators. Do not follow stale links or remove a node again until you reinsert it.
