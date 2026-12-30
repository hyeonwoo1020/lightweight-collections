# Collection examples

Each source file is a standalone C99 program. Start with a [basic example](basic/src/),
then open the file with the same name in [dynamic/src/](dynamic/src/) to see
what changes when the collection manages its own storage. The
[advanced examples](#advanced-examples) show how to use these APIs together.

## Build and run

Run these commands from the repository root to build all examples.

```sh
cmake -S . -B build -DLWC_ENABLE_EXAMPLES=ON -DLWC_ENABLE_ALLOCATOR=ON
cmake --build build --config Release
./build/examples/queue_example
./build/examples/dynamic_queue_example
./build/examples/advanced_timer_scheduler_example
```

The executable paths above assume a single-configuration generator on Unix.
To build just one example, use its target name, such as
`cmake --build build --config Release --target dynamic_queue_example`.
With `LWC_ENABLE_ALLOCATOR=OFF`, CMake skips the dynamic examples,
[string interning](basic/src/strintern.c) and the
[custom allocator](advanced/src/custom_allocator.c).

## Compare storage behavior

The basic examples supply their own storage. The dynamic examples pass an
initial size to `init` and call `fini` on every exit after successful
initialization. Each program prints the actual capacity or bucket count
before and after growth.

| Collection | Basic | Dynamic | What to look for in the dynamic example |
|---|---|---|---|
| Queue | [queue.c](basic/src/queue.c) | [queue.c](dynamic/src/queue.c) | A wrapped queue grows from 2 to 4 slots and returns `10, 20, 30` in FIFO order. |
| Stack | [stack.c](basic/src/stack.c) | [stack.c](dynamic/src/stack.c) | The third push doubles capacity. Pops return `20, 10, 0`. |
| Deque | [deque.c](basic/src/deque.c) | [deque.c](dynamic/src/deque.c) | Pushing at the front and then at the back grows capacity from 1 to 2 to 4. |
| Array list | [arraylist.c](basic/src/arraylist.c) | [arraylist.c](dynamic/src/arraylist.c) | Inserting at index 1 grows the array and turns `[10, 30]` into `[10, 20, 30]`. |
| Heap | [heap.c](basic/src/heap.c) | [heap.c](dynamic/src/heap.c) | The node pointer array grows. The caller's items pop in key order `1, 2, 3`. |
| Hash set | [hashset.c](basic/src/hashset.c) | [hashset.c](dynamic/src/hashset.c) | Rehashing moves key 3 to a different bucket while preserving the item's address. |
| Hash map | [hashmap.c](basic/src/hashmap.c) | [hashmap.c](dynamic/src/hashmap.c) | The bucket count and entry capacity double. Keys 42 and 45 still reference the same item. |
| Memory pool | [mempool.c](basic/src/mempool.c) | [mempool.c](dynamic/src/mempool.c) | Each new chunk adds one block. Earlier pointers remain valid as capacity grows from 1 to 2 to 3. |

For direct compiler commands and the full list of basic programs, see
[compiling individual examples](../docs/build.md#compiling-individual-examples)
and the [collection table](../README.md#collections).

## Advanced examples

Each program runs a fixed sequence without user input or an operating system
timer. The CMake target for `advanced/src/<name>.c` is `advanced_<name>_example`.

| Program | Collections | What to watch |
|---|---|---|
| [Timer scheduler](advanced/src/timer_scheduler.c) | Heap, hash set, memory pool | Reschedule `retry` by ID, cancel `send` and reuse its block for `flush`. At 15 ms, the scheduler runs the overdue `sample` before `flush`. |
| [LRU cache](advanced/src/lru_cache.c) | Hash set, doubly linked list, memory pool | Reading key 1 promotes it. Inserting key 3 evicts key 2. Updating key 1 keeps both entries. |
| [Device tree](advanced/src/device_tree.c) | N-ary tree | Move a hub and its sensor to a second bus. Start parents first and shut down children first. |
| [Undo and redo](advanced/src/undo_redo.c) | Two stacks | Undo and redo a brightness change. After another undo, choosing 70 clears the redo history. |
| [Custom allocator](advanced/src/custom_allocator.c) | Dynamic queue | Reject one allocation, inspect the original queue and retry. Three requests yield two allocations and two releases. Requires `LWC_ENABLE_ALLOCATOR=ON`. |

The scheduler and cache each use a fixed pool. Every live object has two
embedded nodes, one for each collection that links it. Remove both links
before returning the object to the pool. Keep the initialized scheduler and
cache at stable addresses because their collections point into their own storage.
