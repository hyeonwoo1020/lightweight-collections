# Queue and stack

[All collections](../../README.md#collections) · [Dynamic storage](../templates.md#dynamic-storage) · [`queue.h`](../../include/lwc/queue.h) · [`stack.h`](../../include/lwc/stack.h) · [한국어](../ko/collections/queue-stack.md)

```c
#include <lwc/queue.h>
#include <lwc/stack.h>

struct item {
    int value;
};

#define LWC_TEMPLATE LWC_QUEUE(item_queue, struct item*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_STACK(item_stack, struct item*)
#include <lwc/template.h>
```

The queue uses a circular array. The stack stores entries in consecutive slots starting at index zero, with the top at `items[count - 1]` when nonempty. The examples use `struct item* items[2]` for the queue and `struct item* items[3]` for the stack. Each collection uses all the slots in its own array. Any positive capacity works.

| Operation | FIFO queue | LIFO stack |
|---|---|---|
| `push` | Append at the back | Push onto the top |
| `pop` | Remove the oldest entry | Remove the newest entry |
| Inspect without removing | `get_first`, `get_last` | `get_top` |
| `LWC_FOREACH` | Oldest to newest | Top to bottom |

- **Initialization** — `item_queue_init(&queue, items, 2)` initializes an empty queue with two slots. Both initializers return `false` for a NULL array or zero capacity and leave the collection unchanged.
- **Ownership** — Keep the array available. For the pointer examples, keep each object alive while referenced. Duplicate and null pointers are allowed.
- **Boundary cases** — `push` returns `false` when full. On an empty collection, `pop` and all element getters return `false` and leave the output unchanged.
- **State** — Both collections provide `get_count`, `get_capacity`, `is_empty` and `is_full`. `clear` discards all entries without writing to the slots.
- **Traversal** — You can write through a slot and keep iterating. A successful `push` or `pop`, or a call to `clear`, [invalidates iterators](../templates.md#iterator-invalidation). Traversal takes O(n) time. Each individual operation takes O(1).

**[Retrying a push](../../examples/basic/src/queue.c)** — With `1` and `2` in a two-slot queue, pushing `3` fails. Pop `1` and retry the push. The next two calls to `pop` return `2` and `3`.

**[Inspecting the top](../../examples/basic/src/stack.c)** — Push `1`, `2` and `3`. `get_top` copies the pointer to `three` into `item` and leaves the stack intact. Repeated calls to `pop` yield `3`, `2` and `1`.
