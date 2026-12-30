# Ring buffer

[All collections](../../README.md#collections) · [Dynamic storage](../templates.md#dynamic-storage) · [`ringbuffer.h`](../../include/lwc/ringbuffer.h) · [한국어](../ko/collections/ringbuffer.md)

A ring buffer keeps the most recent entries in a circular array. In the [two-slot examples](../../examples/src/ringbuffer.c), pushing `20` into `[0, 10]` leaves `[10, 20]`. Pushing `close` into `[connect, send]` evicts `connect` and leaves `[send, close]`.

```c
#include <lwc/ringbuffer.h>

struct event {
    const char* name;
};

#define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event*)
#include <lwc/template.h>
```

Use `struct event* items[2]` with `event_buffer_init(&buffer, items, 2)`. Any positive capacity is valid. A NULL array or zero capacity returns `false` and leaves the buffer unchanged.

`push` always inserts the new item. Its return value tells you **whether it overwrote the oldest entry**. Pass `NULL` as the last argument to discard the overwritten value.

| Operation | Behavior |
|---|---|
| `push(&buffer, item, &evicted)` | If full, copy the oldest value to `evicted`, overwrite it and return `true`. Otherwise, append the item, leave `evicted` unchanged and return `false`. |
| `pop(&buffer, &item)` | Remove the oldest value and return `true`. If empty, leave `item` unchanged and return `false`. Pass `NULL` to discard the value. |
| `get_first`, `get_last`, `get_at` | Copy the oldest, newest or indexed value to the output and return `true`. Index zero is the oldest. Return `false` for a missing entry or a `NULL` output. |
| `get_count`, `get_capacity`, `is_empty`, `is_full` | Check the number of entries, capacity or occupancy. |
| `clear` | Discard all entries without writing to the slots. |
| `LWC_FOREACH` | Visit entries from oldest to newest. Any change invalidates iterators. |

Keep the array at a stable address. Duplicate pointers are allowed, so an overwritten pointer can still appear in the buffer. Keep each item alive until its last entry is gone. Individual operations take O(1) time and traversal takes O(n).
