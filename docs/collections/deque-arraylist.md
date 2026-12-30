# Deque and array list

[All collections](../../README.md#collections) · [Dynamic storage](../templates.md#dynamic-storage) · [`deque.h`](../../include/lwc/deque.h) · [`arraylist.h`](../../include/lwc/arraylist.h) · [한국어](../ko/collections/deque-arraylist.md)

```c
#include <lwc/arraylist.h>
#include <lwc/deque.h>

struct item {
    int value;
};

#define LWC_TEMPLATE LWC_DEQUE(item_deque, struct item*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(item_list, struct item*)
#include <lwc/template.h>
```

The deque stores entries in a circular array. The array list keeps the first `count` slots contiguous. Both use zero-based indices and a fixed capacity.

- **Storage** — Declare `struct item* deque_items[3]` for the deque and `struct item* list_items[4]` for the array list. Keep the array at a stable address and each item alive until its last entry is removed. Duplicate pointers are allowed.
- **Initialization** — `item_deque_init(&deque, deque_items, 3)` supplies three slots for the deque. `item_list_init(&list, list_items, 4)` supplies four for the list. A NULL array or zero capacity returns `false` and leaves the collection unchanged.
- **Insertion and replacement** — Return `true` on success. An invalid index or insertion into a full list or deque returns `false` and preserves all entries.
- **Lookup and removal** — With `struct item* item`, both `item_list_get_at(&list, 1, &item)` and `item_list_remove_at(&list, 1, &item)` copy the pointer at index 1 to `item` and return `true`. Only `remove_at` removes the entry. Both return `false` if the index is out of range.
- **State** — Both provide `get_count`, `get_capacity`, `is_empty` and `is_full`. `clear` empties the collection without writing to the array.
- **Traversal** — `LWC_FOREACH` visits entries from first to last in O(n) time. You can write through a slot or call `set_at` on an array list and keep iterating. Insertion, removal and `clear` [invalidate iterators](../templates.md#iterator-invalidation).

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

**[Both ends of a deque](../../examples/basic/src/deque.c)** — Append `2` and `3`, then prepend `1`. From `[1, 2, 3]`, `pop_last` removes `3` and two calls to `pop_first` remove `1` and `2`.

**[Two ways to remove an entry](../../examples/basic/src/arraylist.c)** — Remove index 1 from `[1, 2, 3, 4]` with `remove_at`. The remaining entries are `[1, 3, 4]`. Reinsert `2` at index 1 and call `swap_remove_at` at the same index. The last entry fills the gap, leaving `[1, 4, 3]`.
