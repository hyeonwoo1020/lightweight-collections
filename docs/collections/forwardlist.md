# Singly linked list

[All collections](../../README.md#collections) · [Node lifetime](../memory.md#node-lifetime) · [`forwardlist.h`](../../include/lwc/forwardlist.h) · [한국어](../ko/collections/forwardlist.md)

```c
#include <lwc/forwardlist.h>

struct item {
    int value;
    struct lwc_forwardlist_node node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(item_list, struct item, node)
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

**[Removing and inserting a successor](../../examples/basic/src/forwardlist.c)** — Start with `1 → 2 → 4`. `item_list_remove_after(&list, &one)` removes `2`. Insert `3` after `1` with `item_list_insert_after(&list, &one, &three)`. Repeated calls to `item_list_remove_first` return the items in order `1 → 3 → 4`.
