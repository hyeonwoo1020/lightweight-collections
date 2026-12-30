# Binary heap

[All collections](../../README.md#collections) · [Node lifetime](../memory.md#node-lifetime) · [Dynamic storage](../templates.md#dynamic-storage) · [`heap.h`](../../include/lwc/heap.h) · [한국어](../ko/collections/heap.md)

```c
#include <lwc/heap.h>

struct item {
    unsigned int key;
    struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(item_heap, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **Storage** — Supply an array such as `struct lwc_heap_node* nodes[3]`. Its length limits the number of items. Keep the array alive at a fixed address. Each embedded node tracks its array index.
- **Order** — `LWC_KEY_UINT_ASC(key)` creates a min-heap that pops the smallest key first. `LWC_KEY_UINT_DESC(key)` creates a max-heap that pops the largest key first. Equal keys are allowed, with no guarantee of insertion order.
- **Traversal** — `LWC_FOREACH` visits occupied slots in array order. Insertion, removal, `clear` and priority changes via `update` [invalidate iterators](../templates.md#iterator-invalidation). To process items in priority order, call `pop` repeatedly.

| Call | Behavior |
|---|---|
| `item_heap_init(&heap, nodes, 3)` | Returns `false` for a null array or zero capacity. Otherwise initializes an empty heap and returns `true`. |
| `item_heap_insert(&heap, &one)` | Returns `true` on success. A full heap returns `false` and leaves the heap and item unchanged. |
| `item_heap_get_top(&heap)`, `item_heap_pop(&heap)` | Both return the top item or `NULL` if empty. Only `pop` removes it. |
| `item_heap_remove(&heap, &three)` | Removes the specified item from the heap. |
| `item_heap_update(&heap, &two)` | Restores heap order. Call immediately after changing the key of an item in the heap. |
| `item_heap_clear(&heap)` | Resets the count, leaving old slots and indices untouched. Reinsert an item before using its index again. |

**[Updating a key](../../examples/basic/src/heap.c)** — Insert keys `1`, `3` and `2` into a min-heap. Set `two.key` to `0`, call `item_heap_update(&heap, &two)` and remove `three`. The min-heap pops `0` then `1`. A max-heap with the same two keys pops `1` then `0`.

**Base API** — Pass a node comparator as the last argument to `lwc_heap_insert`, `lwc_heap_remove`, `lwc_heap_update` and `lwc_heap_pop`. It must return a negative value when the first node has higher priority, zero for a tie and a positive value otherwise. Use the same ordering throughout.

**Complexity** — With O(1) comparisons, insertion, removal, popping and priority updates take O(log n) worst-case time. Initialization, clearing, top, count, capacity and empty/full checks take O(1). Traversal takes O(n).
