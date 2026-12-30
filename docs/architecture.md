# Architecture

[Quick start](../README.md#quick-start) · [Using templates](templates.md) · [Linked list](#appending-an-item-to-a-linked-list) · [Queue](#how-queues-and-deques-share-a-circular-array) · [Key operations](#selecting-key-operations) · [한국어](ko/architecture.md)

Search the repository for `item_list_add_last` from the [quick start](../README.md#quick-start) and you will find calls to it. Where is the definition? The example supplies the name `item_list`, and the preprocessor appends `_add_last` to form the function name.

The **linked list** and **queue** examples show how two collections can share a template implementation. The **hash set** shows how generated functions call separately compiled code.

## Design and directory layout

By default, `lwc` uses storage supplied by the caller. Each template defines the collection state and the public operations for its item type. Both linked lists, fixed heaps and fixed memory pools are implemented entirely in headers.

The collection headers share node conversion, circular arrays, search algorithms and storage growth through `internal/`. Hash tables and trees also use compiled functions for bucket links, traversal and balancing.

| Location | What to look for |
|---|---|
| [`include/lwc/`](../include/lwc/) | Each collection header defines its public types, template macros and generated operations. |
| [`include/lwc/template.h`](../include/lwc/template.h) | Selects the collection header and sets up the macros for one type. |
| [`include/lwc/internal/`](../include/lwc/internal/) | Shared algorithms, storage and function declarations, key setup, diagnostics and debug checks. |
| [`src/`](../src/) | Separately compiled code implements shared node operations, the allocator and string interning. |

A collection header has two sections. The include guard protects the node declarations and configuration macros. When you include `<lwc/template.h>`, it defines `LWC_TMPL_GENERATE` and includes the selected header again. The section outside the guard generates one type and its functions.

The selected header clears `LWC_TMPL_GENERATE` before including dependencies. This lets a hash map use the bucket nodes from the hash set header without generating a set. Fields of generated types and declarations in `internal/` are implementation details.

## Appending an item to a linked list

The [linked list example](../examples/basic/src/linkedlist.c) embeds the links inside each item. This is what makes the list **intrusive**.

```c
#include <lwc/linkedlist.h>

struct item {
	int value;
	struct lwc_linkedlist_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>
```

### Generated functions and shared code

Here are the parts of the preprocessed output needed to follow an append.

```c
typedef struct item_list {
	struct lwc_linkedlist_node* head;
	struct lwc_linkedlist_node* tail;
	size_t count;
} item_list;

static inline void item_list_add_last(item_list* lwc_self, struct item* lwc_item) {
	item_list_link(lwc_self, lwc_self->tail, NULL, &lwc_item->node);
}
```

`item_list_add_last(&list, &one)` calls `item_list_link` with the old tail and `NULL` as the new node's neighbors. This function points the old tail's `next` and the list's `tail` at the new node and increments the count. In an empty list, the new node becomes both the head and the tail.

The [shared list template](../include/lwc/internal/list.h) generates both functions. The [doubly linked list](../include/lwc/linkedlist.h) defines `LWC_TMPL_DOUBLY_LINKED` to include the code that updates `prev`.

### Getting the item back from its node

After appending `one` and then `two`, the list points directly into the two objects.

```text
  list.head                              list.tail
      |                                      |
      v                                      v
   one.node  ---------- next ---------->  two.node
             <--------- prev -----------
```

`item_list_get_first(&list)` reads the head pointer `&one.node` in the [shared list template](../include/lwc/internal/list.h) and passes it to [`item_list_from_node`](../include/lwc/internal/from_node.h). This function returns `NULL` for a null pointer. For a live node, it uses [`LWC_TMPL_ITEM_ADDRESS`](../include/lwc/template.h) to recover the start of the item.

```text
&one                              &one.node
  |                                   |
  v                                   v
  [ value | optional padding          | node.prev | node.next ]
  <--- offsetof(struct item, node) --->
```

`offsetof` gives the distance in bytes, including any padding. Subtracting that distance from the node address converted to `char*` yields the address of `one`. Keep the item at a stable address while linked. To put an item in two lists at once, give each list its own node as in the [unit test's item definition](../test/unit/src/tmpl/linkedlist_tmpl.h). See [node lifetime](memory.md#node-lifetime) for the effects of removing an item and clearing a list.

### How the preprocessor builds a function name

The `LWC_LINKEDLIST` invocation expands to six fields defined in [`linkedlist.h`](../include/lwc/linkedlist.h).

```text
("lwc/linkedlist.h", item_list, struct item, node, (), 0)
```

[`template.h`](../include/lwc/template.h) uses `LWC_TMPL_APPLY` to pass this list to a macro that selects one field. The first field names the header to include. The next three supply `LWC_TYPE`, `LWC_ITEM_TYPE` and `LWC_NODE_MEMBER`. The last two specify extra options and whether to use dynamic storage. This list has no extra options and uses no dynamic storage.

Search [`internal/list.h`](../include/lwc/internal/list.h) for `LWC_NAME(_add_last)` to find the function shown above. `LWC_NAME` expands `LWC_TYPE` first, then uses `##` to join `item_list` and `_add_last` into a single identifier.

Each inclusion of `template.h` can generate a different type, so the file deliberately has no include guard. It undefines `LWC_TEMPLATE` and its temporary macros at the end. To inspect the result, run this command from the repository root with GCC or Clang and search the output for `item_list_add_last`.

```sh
cc -std=c99 -Iinclude -E -P examples/basic/src/linkedlist.c
```

## How queues and deques share a circular array

Where does `int_queue_push` in the [queue example](../examples/basic/src/queue.c) write to the array?

1. With `LWC_QUEUE(int_queue, int)`, `template.h` includes [`queue.h`](../include/lwc/queue.h) again to generate `int_queue`.
2. That header defines `LWC_TMPL_PUSH_BACK` as `LWC_NAME(_push)`. The [deque](../include/lwc/deque.h) defines the same macro as `LWC_NAME(_push_last)`.
3. Both headers include [`internal/circular.h`](../include/lwc/internal/circular.h). Search there for `LWC_TMPL_PUSH_BACK` to find the function that checks for space and writes the value at index `_slot(self, count)`.

In the example's two-slot queue, the order of the values in memory changes as the queue wraps around.

| After operation | `head` | `items[0]` | `items[1]` | Pop order |
|---|---:|---:|---:|---|
| Push 0 and 10 | 0 | 0 | 10 | 0, 10 |
| Pop 0 | 1 | 0 (unused) | 10 | 10 |
| Push 20 | 1 | 20 | 10 | 10, 20 |

The fixed-capacity queue is [entirely implemented in headers](templates.md#why-array-backed-collections-use-headers). In the [dynamic queue example](../examples/dynamic/src/queue.c), pushing 30 first calls `_ensure_space` from [`internal/dynamic.h`](../include/lwc/internal/dynamic.h) to copy 10 and 20 into a new array in FIFO order. [`lwc_allocator.c`](../src/lwc_allocator.c) provides the allocator for this step.

## Selecting key operations

The [hash set example](../examples/basic/src/hashset.c) uses `LWC_KEY_UINT(key)` to select the item's `unsigned int key` member. [`key.h`](../include/lwc/key.h) groups the key type, member name, hash operations and ordering operation in the template's options field.

For hash sets and maps, [`internal/key_begin.h`](../include/lwc/internal/key_begin.h) defines `LWC_HASH_FN` to compute a hash and `LWC_MATCH_FN` to test keys for a match. For balanced trees and heaps it defines `LWC_COMPARE_FN` to compare keys in order. Once the functions are generated, [`internal/key_end.h`](../include/lwc/internal/key_end.h) undefines these macros.

| Collection | Generated functions | Shared C functions |
|---|---|---|
| [Hash set](../include/lwc/hashset.h), [hash map](../include/lwc/hashmap.h) | Select a bucket by hash and compare keys to detect duplicates. | [Link or unlink nodes in a bucket.](../src/lwc_hashtable.c) |
| [AVL and red-black trees](../include/lwc/internal/binary_tree.h) | Compare keys to find the insertion point. | [Link, traverse and rotate nodes](../src/lwc_binary_tree.h) and restore balance in the [AVL tree](../src/lwc_avltree.c) or [red-black tree](../src/lwc_rbtree.c). |
| [Binary heap](../include/lwc/heap.h) | Compare item keys directly while reordering the node pointers. | None |

For example, with three buckets, keys 1 and 4 both select bucket 1. `lwc_hashtable_link` prepends each new node, so inserting 1 and then 4 produces the chain `4 → 1`. A call to `item_set_find(&set, 1)` checks 4 and then 1 in [`_find_in_bucket`](../include/lwc/internal/hash.h) to find the original item.

To see how the tests cover this behavior, look for `test_insert_prepends_to_matching_bucket` in the [bucket link tests](../test/unit/src/hashset.c) for the links and `test_find_compares_keys_along_chain` in the [typed API tests](../test/unit/src/tmpl/hashset.c) for the key comparisons.

Each heap generates `_sift` for its item type and ordering. The compiler can inline key comparisons, but multiple heap types can repeat the reordering code and increase executable size. If code size matters, measure a program that uses all the heap types you intend to deploy.
