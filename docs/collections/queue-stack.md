# Queue and stack

[All collections](../../README.md#collections) · [Dynamic storage](../templates.md#dynamic-storage) · [`queue.h`](../../include/lwc/queue.h) · [`stack.h`](../../include/lwc/stack.h) · [한국어](../ko/collections/queue-stack.md)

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

**[Event queue](../../examples/src/queue.c)** — With two slots, pop `connect` from the full queue and retry pushing `close`. The queue now returns `send`, then `close`.

**[Undo stack](../../examples/src/stack.c)** — Push `insert`, `move` and `resize`. Undo the edits in reverse order with repeated calls to `pop`.
