# Deque and array list

[All collections](../../README.md#collections) · [Dynamic storage](../templates.md#dynamic-storage) · [`deque.h`](../../include/lwc/deque.h) · [`arraylist.h`](../../include/lwc/arraylist.h) · [한국어](../ko/collections/deque-arraylist.md)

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

**[Job deque](../../examples/src/deque.c)** — Append `sample` and `log`, then prepend `alarm`. Cancel `log` with `pop_last`. Two calls to `pop_first` retrieve `alarm` and `sample`, in that order.

**[Device array list](../../examples/src/arraylist.c)** — Start from `[led, fan, sensor, motor]` and remove index 1. The first removal saves `fan` for reinsertion. The second discards it. The remaining entries are `[led, sensor, motor]` with `remove_at` and `[led, motor, sensor]` with `swap_remove_at`.
