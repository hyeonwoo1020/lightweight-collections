# Doubly linked list

[All collections](../../README.md#collections) · [Quick start](../../README.md#quick-start) · [Node lifetime](../memory.md#node-lifetime) · [`linkedlist.h`](../../include/lwc/linkedlist.h) · [Example](../../examples/basic/src/linkedlist.c) · [한국어](../ko/collections/linkedlist.md)

- **Embedded node** — `struct lwc_linkedlist_node`
- **Positional insertion** — The reference item for `insert_before` or `insert_after` must belong to the list.
- **Traversal** — [`LWC_FOREACH`](../../include/lwc/foreach.h) saves the next node before visiting the current item.
- **Removal during traversal** — You may remove the current item. Keep the saved node alive and linked until traversal resumes.
- **Clearing** — `clear` resets `head`, `tail` and `count`.

| Operation | Time for n items |
|---|---|
| Initialize, clear, get the count or check for an empty list | O(1) |
| Get, insert or remove an item at either end | O(1) |
| Insert before or after a known item, or remove it | O(1) |
| Move to the previous or next item | O(1) |
| Traverse the list or search by value | O(n) |
