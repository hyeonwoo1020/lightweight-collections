# lightweight-collections

[한국어](README.ko.md) · [Quick start](#quick-start) · [Collections](#collections) · [Templates](docs/templates.md) · [Architecture](docs/architecture.md) · [Storage](#storage) · [CMake](#cmake)

`lwc` provides type-specific collections for **C99** on embedded systems, Linux and Windows.
By default, you supply the storage and the library makes no dynamic allocations.
Selected collections can grow automatically when you enable the [allocator](docs/allocator.md).

> [!IMPORTANT]
> This project is still in development. The public API may change before the first release, and backward compatibility is not guaranteed.
> Use [templates](docs/templates.md) to declare collections. Pass item pointers to the generated functions and use the generated block type for pool storage.

## Quick start

Save this as `main.c` in the repository root. Each item contains its own list node, so the list can link the two items directly. The program prints each value and [removes the current item](docs/templates.md#iterator-invalidation) as it goes.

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

Run these commands with a C99 compiler and standard C headers, including `<stdint.h>`. The program prints `1` and `2` on separate lines.

```sh
cc -std=c99 -Iinclude main.c -o demo
./demo
```

`LWC_LINKEDLIST` names the list type, the item type and the node member. Including [`<lwc/template.h>`](include/lwc/template.h) generates `item_list` and its `item_list_*` functions. Repeat the `#define` and `#include` pair for each [typed collection](docs/templates.md).

## Collections

Select a collection for its API or a basic example for a complete program.
The [example guide](examples/README.md) pairs each dynamic example with its basic version.
The [advanced examples](examples/README.md#advanced-examples) include a timer scheduler and an LRU cache built with fixed storage.
For a [direct build](docs/build.md#compiling-individual-examples), use `-Iinclude` and the source files listed for each collection. The table shows the default templates. [Dynamic templates](#storage) also need `src/lwc_allocator.c`.
With [CMake](#cmake), link `lwc::lwc` once.

| Collection | Public header | Files in `src/` | Basic example |
|---|---|---|---|
| [FIFO queue](docs/collections/queue-stack.md) | [`<lwc/queue.h>`](include/lwc/queue.h) | Header only | [Retry a push when full](examples/basic/src/queue.c) |
| [LIFO stack](docs/collections/queue-stack.md) | [`<lwc/stack.h>`](include/lwc/stack.h) | Header only | [Inspect and pop the top](examples/basic/src/stack.c) |
| [Double-ended queue](docs/collections/deque-arraylist.md) | [`<lwc/deque.h>`](include/lwc/deque.h) | Header only | [Insert and remove at both ends](examples/basic/src/deque.c) |
| [Array list](docs/collections/deque-arraylist.md) | [`<lwc/arraylist.h>`](include/lwc/arraylist.h) | Header only | [Ordered and swap removal](examples/basic/src/arraylist.c) |
| [Fixed-size bitmap](docs/collections/bitmap.md) | [`<lwc/bitmap.h>`](include/lwc/bitmap.h) | Header only | [Channel flags](examples/basic/src/bitmap.c) |
| [Intrusive doubly linked list](docs/collections/linkedlist.md) | [`<lwc/linkedlist.h>`](include/lwc/linkedlist.h) | Header only | [Basic operations](examples/basic/src/linkedlist.c) |
| [Intrusive singly linked list](docs/collections/forwardlist.md) | [`<lwc/forwardlist.h>`](include/lwc/forwardlist.h) | Header only | [Insert and remove after an item](examples/basic/src/forwardlist.c) |
| [Intrusive N-ary tree](docs/collections/tree.md) | [`<lwc/tree.h>`](include/lwc/tree.h) | [`lwc_tree.c`](src/lwc_tree.c) | [Preorder and postorder traversal](examples/basic/src/tree.c) |
| [Intrusive hash set](docs/collections/hashset.md) | [`<lwc/hashset.h>`](include/lwc/hashset.h) | [`lwc_hashtable.c`](src/lwc_hashtable.c) | [Collisions and 12-byte keys](examples/basic/src/hashset.c) |
| [Hash map](docs/collections/hashmap.md) | [`<lwc/hashmap.h>`](include/lwc/hashmap.h) | [`lwc_hashtable.c`](src/lwc_hashtable.c) | [Integer counts and shared object pointers](examples/basic/src/hashmap.c) |
| [Intrusive red-black tree](docs/collections/rbtree.md) | [`<lwc/rbtree.h>`](include/lwc/rbtree.h) | [`lwc_rbtree.c`](src/lwc_rbtree.c) | [Range search and removal](examples/basic/src/rbtree.c) |
| [Intrusive AVL tree](docs/collections/avltree.md) | [`<lwc/avltree.h>`](include/lwc/avltree.h) | [`lwc_avltree.c`](src/lwc_avltree.c) | [Find neighboring keys](examples/basic/src/avltree.c) |
| [Intrusive binary heap](docs/collections/heap.md) | [`<lwc/heap.h>`](include/lwc/heap.h) | Header only | [Update a key and compare pop order](examples/basic/src/heap.c) |
| [Fixed-size memory pool](docs/collections/mempool.md) | [`<lwc/mempool.h>`](include/lwc/mempool.h) | Header only | [Block reuse](examples/basic/src/mempool.c) |
| [String interning](docs/collections/strintern.md) | [`<lwc/strintern.h>`](include/lwc/strintern.h) | [`lwc_strintern.c`](src/lwc_strintern.c), [`lwc_avltree.c`](src/lwc_avltree.c), [`lwc_allocator.c`](src/lwc_allocator.c) | [Shared topic names](examples/basic/src/strintern.c) |

**Queues, stacks, deques and array lists** [define all operations in headers](docs/templates.md#why-array-backed-collections-use-headers) so the compiler can optimize index calculations and element access together. Fixed-capacity templates need only the headers. Dynamic variants also require [`src/lwc_allocator.c`](src/lwc_allocator.c).

**String interning** requires [`LWC_ENABLE_ALLOCATOR`](#storage). Each table stores one shared copy of each distinct string.

The **hash map** and **hash set** share the same bucket operations. Run its example from the repository root.

```sh
cc -std=c99 -Iinclude examples/basic/src/hashmap.c src/lwc_hashtable.c -o hashmap
./hashmap
```

## Storage

Array-backed collections copy each value into a slot. Intrusive collections link a node embedded in your object. Keep its address stable until you unlink it. See [node lifetime](docs/memory.md#node-lifetime) and [memory requirements](docs/memory.md).

| Integer queue | Fixed capacity | Dynamic capacity |
|---|---|---|
| Template | `LWC_QUEUE(int_queue, int)` | `LWC_QUEUE_DYNAMIC(int_queue, int)` |
| Initialization | `int items[8];` then `int_queue_init(&queue, items, 8)` | `int_queue_init(&queue, 8)` |
| Push when full | Returns `false` and keeps all entries | Doubles capacity or returns `false` if growth fails |
| Cleanup | The caller owns `items` | Call `int_queue_fini(&queue)` |

To use `_DYNAMIC` templates or string interning, configure CMake with `-DLWC_ENABLE_ALLOCATOR=ON`. If you compile directly, pass `-DLWC_ENABLE_ALLOCATOR` to each compilation and compile `src/lwc_allocator.c` once.

To keep the latest N entries, use a [fixed-capacity queue](docs/collections/queue-stack.md) with N slots. When the queue is full, call `pop` to remove the oldest entry before calling `push`.

[Dynamic queue example](docs/templates.md#dynamic-queue-example) · [Growth rules](docs/templates.md#dynamic-storage) · [Custom allocator](docs/allocator.md)

## CMake

Use CMake 3.20 or later. Place this repository in a `lightweight-collections` subdirectory and add these lines to your project's `CMakeLists.txt` after defining the `my_app` target.

```cmake
add_subdirectory(lightweight-collections)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

For an installed package, replace `add_subdirectory(...)` with `find_package(lwc CONFIG REQUIRED)`. See [installation and build options](docs/build.md).

The [CMake presets](docs/build.md#cmake-presets) provide separate builds for debugging, release, sanitizers, coverage, benchmarks and randomized tests.

To build the examples and run the [unit tests](test/README.md), run these commands from the library root.

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DLWC_ENABLE_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L unit --output-on-failure
```

[Randomized tests](test/randomized/README.md) · [Benchmarks](test/benchmark/README.md) · [Coverage](test/coverage/README.md) · [MIT license](LICENSE)
