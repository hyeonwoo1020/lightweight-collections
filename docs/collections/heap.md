# Binary heap

[All collections](../../README.md#collections) · [Node lifetime](../memory.md#node-lifetime) · [Dynamic storage](../templates.md#dynamic-storage) · [`heap.h`](../../include/lwc/heap.h) · [한국어](../ko/collections/heap.md)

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

**[Timer example](../../examples/src/heap.c)** — Schedule `sample`, `send` and `retry` at 10, 30 and 20 ms. Move `retry` to 5 ms and cancel `send`. The remaining timers pop in order, `retry` then `sample`. A max-heap pops the same timers in reverse order, `sample` then `retry`.

**Base API** — Pass a node comparator as the last argument to `lwc_heap_insert`, `lwc_heap_remove`, `lwc_heap_update` and `lwc_heap_pop`. It must return a negative value when the first node has higher priority, zero for a tie and a positive value otherwise. Use the same ordering throughout.

**Complexity** — With O(1) comparisons, insertion, removal, popping and priority updates take O(log n) worst-case time. Initialization, clearing, top, count, capacity and empty/full checks take O(1). Traversal takes O(n).
