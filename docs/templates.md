# Collection templates

[All collections](../README.md#collections) · [Finding a generated function](#finding-a-generated-function) · [Iterator invalidation](#iterator-invalidation) · [Dynamic storage](#dynamic-storage) · [Allocator configuration](allocator.md) · [한국어](ko/templates.md)

1. Include the collection's public header.
2. Define the item type, or choose the bit count for a bitmap. Only intrusive collections require an embedded node.
3. At file scope, define `LWC_TEMPLATE` using one of the macros below.
4. Include [`<lwc/template.h>`](../include/lwc/template.h) to generate the collection type and functions. All templates except bitmaps and memory pools provide iterators. Memory pools provide a block type.

To use the same generated type in several source files, put its template definition and the `#include <lwc/template.h>` line in a shared header with an include guard. Include that header wherever you use the type.

For collections that take a key definition, choose a [built-in key](collections/hashset.md#built-in-keys) or define a [custom key](collections/hashset.md#custom-keys).

| Macro | Arguments in order |
|---|---|
| [`LWC_LINKEDLIST`](collections/linkedlist.md) | List type, item type, node member |
| [`LWC_FORWARDLIST`](collections/forwardlist.md) | List type, item type, node member |
| [`LWC_TREE`](collections/tree.md) | Tree type, item type, node member |
| [`LWC_HASHSET`](collections/hashset.md) | Set type, item type, node member, key definition |
| [`LWC_HASHMAP`](collections/hashmap.md) | Map type, value type, key definition |
| [`LWC_RBTREE`](collections/rbtree.md) | Tree type, item type, node member, key definition |
| [`LWC_AVLTREE`](collections/avltree.md) | Tree type, item type, node member, key definition |
| [`LWC_HEAP`](collections/heap.md) | Heap type, item type, node member, key definition |
| [`LWC_QUEUE`](collections/queue-stack.md) | Queue type, item type |
| [`LWC_STACK`](collections/queue-stack.md) | Stack type, item type |
| [`LWC_DEQUE`](collections/deque-arraylist.md) | Deque type, item type |
| [`LWC_ARRAYLIST`](collections/deque-arraylist.md) | List type, item type |
| [`LWC_BITMAP`](collections/bitmap.md) | Bitmap type, number of bits |
| [`LWC_MEMPOOL`](collections/mempool.md) | Pool type, item type |

- **Multiple types** — Repeat steps 3 and 4 for each type. The header undefines `LWC_TEMPLATE` after each inclusion. Each example is a separate program, so several examples reuse names such as `item_list`. Give each generated type a distinct name when combining examples in one file.
- **Syntax** — Omit the trailing semicolon on both `#define` and `#include` lines.
- **Typed API** — The collection type supplies the function prefix. In the [quick start](../README.md#quick-start), `item_list_*` functions work with `struct item*`.
- **Array-backed collections** — Fixed-capacity queues, stacks, deques and array lists are [header-only](#why-array-backed-collections-use-headers). The second template argument specifies the [element type](#array-element-types) stored in each slot.
- **Linked lists, heaps and memory pools** — Both linked lists, fixed-capacity heaps and fixed pools need only the headers. Dynamic heaps and pools also require `src/lwc_allocator.c`.
- **Balanced trees** — AVL and red-black trees share the [typed API implementation](../include/lwc/tmpl/common/binary_tree.h). Each tree uses its own node type and balancing code in [`lwc_avltree.c`](../src/lwc_avltree.c) or [`lwc_rbtree.c`](../src/lwc_rbtree.c).
- **Migrating node calls** — Declare a collection with a template and pass item pointers to its functions. For example, after declaring `LWC_LINKEDLIST(item_list, struct item, node)`, call `item_list_add_last(&list, &one)`. Keep internal headers out of application code.
- **At declaration** — `*_TMPL_INITIALIZER` sets every pointer to `NULL` and every integer to `0`. For example, `item_list list = LWC_LINKEDLIST_TMPL_INITIALIZER;` declares an empty list.
- **Before use** — `*_init` prepares the collection for use. Linked lists, trees and bitmaps already represent valid empty collections after zero initialization. Collections that require external storage need a successful `*_init` call first. For example, `LWC_QUEUE_TMPL_INITIALIZER` leaves the queue with zero capacity until `item_queue_init(&queue, items, 2)` supplies two slots.

## Finding a generated function

In application code, include the collection's public header and `<lwc/template.h>`. To read the implementation, start with the header of the same name under [`tmpl/`](../include/lwc/tmpl/). Its `@see` references point to shared operations in [`tmpl/common/`](../include/lwc/tmpl/common/). The headers in [`internal/`](../include/lwc/internal/) declare shared storage and functions and handle key setup, cleanup and template diagnostics.

In the [queue example](../examples/basic/src/queue.c), `LWC_QUEUE(int_queue, int)` from [`queue.h`](../include/lwc/queue.h) tells [`template.h`](../include/lwc/template.h) to include [`tmpl/queue.h`](../include/lwc/tmpl/queue.h). That header defines `LWC_TMPL_PUSH_BACK` as `LWC_NAME(_push)`, which expands to `int_queue_push`. Search for `LWC_TMPL_PUSH_BACK` in [`tmpl/common/circular.h`](../include/lwc/tmpl/common/circular.h) to find the function body.

## Array element types

The queue, stack, deque and array list examples each run `examples_int()` followed by `examples_struct_pointer()`. The pointer examples declare `struct item one = { .value = 1 };`, store `&one` in the array and use `struct item* item` for lookups.

For the fixed-capacity templates with an assignable type `T`, supply `T items[N]` and pass a `T` to each insertion. This works for integers, structures and pointers, including `void*`. The caller owns the array and any objects referenced by pointers.

| Queue template | Storage | Push | Lookup | Pop |
|---|---|---|---|---|
| [`LWC_QUEUE(int_queue, int)`](../examples/basic/src/queue.c) | `int items[2]` | `int_queue_push(&queue, 0)` | `int_queue_get_first(&queue, &value)` | `int_queue_pop(&queue, &value)` |
| [`LWC_QUEUE(item_queue, struct item*)`](../examples/basic/src/queue.c) | `struct item* items[2]` | `item_queue_push(&queue, &one)` | `item_queue_get_first(&queue, &item)` | `item_queue_pop(&queue, &item)` |

Use a separate output variable of type `T` for lookups and removals. The examples above use `int value` and `struct item* item`.

- **Lookup** — `get_first`, `get_last`, `get_top` and `get_at` copy the stored value to the output and return `true` without removing the entry. A stored `0` or `NULL` is a valid result. If the entry is missing or the output argument is `NULL`, the call returns `false` and leaves any supplied output unchanged.
- **Removal** — `pop` and `remove` operations return `true` on success and copy the removed value to the output. Pass `NULL` to discard the value. Failure returns `false` and leaves the collection and output unchanged.
- **Traversal** — `LWC_FOREACH` provides a slot address (`T*`), such as `int*` or `struct item**`. You can write through it and continue iterating. After insertion or removal, the slot may be unused or hold a different value.

## Iterator invalidation

The same rules apply to [`LWC_FOREACH`](../include/lwc/foreach.h) and direct calls to `*_iter_next`.

- **Value changes** — You can keep iterating after writing to an occupied slot, calling `set_at` on an array list or calling `update` on a hash map. In intrusive collections, you can change an item's data as long as its embedded node, key and priority stay unchanged.
- **Structural changes** — Insertion, removal, `clear`, storage growth and rehashing invalidate iterators. A heap's `update` also invalidates iterators because it can move items. Reinitializing the collection or calling `fini` invalidates all existing iterators.

| Collection | Removal and detachment allowed during traversal |
|---|---|
| [Doubly linked list](collections/linkedlist.md), [singly linked list](collections/forwardlist.md) | Remove the current item and keep its successor linked and alive. |
| [Hash set](collections/hashset.md), [hash map](collections/hashmap.md), [AVL tree](collections/avltree.md), [red-black tree](collections/rbtree.md) | Remove only the current item. In a hash map, remove the current entry by key. |
| [N-ary tree](collections/tree.md) | Detach the current item only in postorder. `LWC_FOREACH` uses preorder. |

Once an iterator is invalid, do not call `*_iter_next` on it again. Exit `LWC_FOREACH` with `break` and start a new traversal if needed.

## Why array-backed collections use headers

The queue, stack, deque and array list templates generate `static inline` functions for each element type. The compiler can see the entire operation at the call site. For example, a [fixed-capacity stack push](../include/lwc/tmpl/stack.h) checks capacity, stores the value in `items[count]` and increments `count`. The compiler can keep `count` in a register across all three steps. The [shared circular array implementation](../include/lwc/tmpl/common/circular.h) generates both the queue’s `push` and the deque’s `push_last` from the same function body.

For such short operations, calling a shared function can take more code than it saves. We tested a version that moved the capacity check and count update into a separate `.c` file. The function returned the slot index on success or `SIZE_MAX` on failure. The caller had to preserve the address of the stack object and the value across the call, check the result and store the value.

We compiled a function that returns the result of `int_stack_push(stack, value)` for a fixed-capacity `int` stack. The table shows machine code sizes from GCC 15.2 on x86-64. The index function is counted separately because callers share one copy.

| Compiler options | Caller (header only) | Caller (separate `.c`) | Index function (separate `.c`) |
|---|---:|---:|---:|
| `-Os` | 34 B | 48 B | 28 B |
| `-Os -flto` | 34 B | 40 B | Inlined |

Link-time optimization (`-flto`) removed the call in this example, but the `SIZE_MAX` check remained. The compiler decides whether to inline a function. Code size varies with the target, compiler options and how many types and call sites the program uses.

The [dynamic variants](#dynamic-storage) also implement [array growth](../include/lwc/tmpl/common/dynamic.h) in a header. When building directly, define `LWC_ENABLE_ALLOCATOR` and compile [`src/lwc_allocator.c`](../src/lwc_allocator.c) once for the shared allocator.

## Dynamic storage

Configure CMake with `-DLWC_ENABLE_ALLOCATOR=ON` and link `lwc::lwc`. The `_DYNAMIC` variants use the same headers, macro arguments and zero initializers as the original templates. Give each type a distinct name to use both forms in one file.

Call `init(self, initial_capacity)` with a positive size.

| Dynamic example | When inserting into a full collection |
|---|---|
| [`LWC_QUEUE_DYNAMIC`](../examples/dynamic/src/queue.c), [`LWC_STACK_DYNAMIC`](../examples/dynamic/src/stack.c) | `push` doubles the array. |
| [`LWC_DEQUE_DYNAMIC`](../examples/dynamic/src/deque.c), [`LWC_ARRAYLIST_DYNAMIC`](../examples/dynamic/src/arraylist.c) | Inserting at either end or at a valid list index doubles the array. |
| [`LWC_HEAP_DYNAMIC`](../examples/dynamic/src/heap.c) | `insert` doubles the node pointer array and preserves item addresses. |
| [`LWC_HASHSET_DYNAMIC`](../examples/dynamic/src/hashset.c) | A new key doubles the bucket count before the load factor would exceed one. |
| [`LWC_HASHMAP_DYNAMIC`](../examples/dynamic/src/hashmap.c) | A new key doubles both the bucket count and entry capacity. |
| [`LWC_MEMPOOL_DYNAMIC`](../examples/dynamic/src/mempool.c) | `alloc` adds another [chunk](collections/mempool.md) of `initial_capacity` blocks. Live item addresses stay valid. |

- **Failure** — Size overflow or allocation failure leaves the collection unchanged. Initialization and insertion return `false`. Pool allocation returns `NULL`. Duplicate keys and invalid insertion indices fail before allocation.
- **Array growth** — Copying or rehashing n entries takes O(n) time for constant-time key operations. Old and new arrays coexist during growth. Growth invalidates iterators, slot addresses and map entry pointers. Removal and `clear` retain capacity.
- **Capacity** — Where available, `is_full` reports whether all current slots are occupied. A growing collection can still accept another entry.
- **Ownership** — The caller manages the collection object, caller-supplied intrusive items and objects referenced by stored pointers. Keep the [allocator](allocator.md) unchanged and avoid shallow copies while storage is live. Call `fini(self)` before reinitializing or discarding a collection. It releases the arrays or pool chunks and restores the zero initializer. Repeated calls are safe.

Dynamic hash sets and maps use `initial_capacity` as the initial bucket count. Both expose `get_bucket_count`. A dynamic map's entry capacity equals its bucket count. Multiple keys can share a bucket.

## Dynamic queue example

The [runnable queue example](../examples/dynamic/src/queue.c) shows how the array grows after the queue wraps around.

The short example below focuses on initialization and cleanup. Save it as `queue_demo.c` in the repository root. The queue starts with one slot. The second push grows the array to two slots. The program prints `10` and `20` in order, then releases the array. Both insertion failure paths also release it.

```c
#include <lwc/queue.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_QUEUE_DYNAMIC(int_queue, int)
#include <lwc/template.h>

int main(void) {
	int_queue queue;
	int value;

	if(!int_queue_init(&queue, 1))
		return 1;

	if(!int_queue_push(&queue, 10)) {
		int_queue_fini(&queue);
		return 1;
	}

	if(!int_queue_push(&queue, 20)) {
		int_queue_fini(&queue);
		return 1;
	}

	while(int_queue_pop(&queue, &value)) {
		printf("%d\n", value);
	}

	int_queue_fini(&queue);
	return 0;
}
```

```sh
cc -std=c99 -Iinclude -DLWC_ENABLE_ALLOCATOR queue_demo.c src/lwc_allocator.c -o queue_demo
./queue_demo
```
