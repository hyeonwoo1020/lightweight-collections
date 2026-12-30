# Doubly linked list

[All collections](../../README.md#collections) · [Node lifetime](../memory.md#node-lifetime) · [`linkedlist.h`](../../include/lwc/linkedlist.h) · [Example](../../examples/basic/src/linkedlist.c) · [한국어](../ko/collections/linkedlist.md)

Each item contains a node so the list can link the items directly. This example prints `1` and `2` and [removes each item during traversal](../templates.md#iterator-invalidation). Compile it with the same commands as the [quick start](../../README.md#quick-start).

```c
#include <lwc/linkedlist.h>

#include <stdio.h>

struct item {
	int value;
	struct lwc_linkedlist_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>

int main(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);

	LWC_FOREACH(item_list, &list, item) {
		printf("%d\n", item->value);
		item_list_remove(&list, item);
	}

	return 0;
}
```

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
