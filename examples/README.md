# Collection examples

Each source file is a standalone C99 program. Start with a [basic example](basic/src/),
then open the file with the same name in [dynamic/src/](dynamic/src/) to see
what changes when the collection manages its own storage.

## Build and run

Run these commands from the repository root to build both sets of examples.

```sh
cmake -S . -B build -DLWC_ENABLE_EXAMPLES=ON -DLWC_ENABLE_ALLOCATOR=ON
cmake --build build --config Release
./build/examples/queue_example
./build/examples/dynamic_queue_example
```

The executable paths above assume a single-configuration generator on Unix.
To build just one example, use its target name, such as
`cmake --build build --config Release --target dynamic_queue_example`.
With `LWC_ENABLE_ALLOCATOR=OFF`, CMake skips the dynamic examples and
[string interning](basic/src/strintern.c).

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
