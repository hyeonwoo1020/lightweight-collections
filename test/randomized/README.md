## Randomized tests

Each optional test runs 10,000 operations. The fixed seed reproduces the
sequence with the same C library.

- The doubly linked list test compares both links of every node with an array
  after insertions at either end, insertions before or after a chosen node,
  and removals.
- The singly linked list test checks the head, tail, count and each forward
  link against an array, including insertions and removals after a given node.
- The N-ary tree test moves subtrees between parents and compares links,
  depths, preorder and postorder with arrays of child indices.
- The hash set test distributes 32 keys across five buckets. It checks
  lookups, collision chains and traversal order after insertions, duplicate
  attempts, removals and clears.
- The hash map test maps 19 keys to four shared values in seven entry slots
  and three buckets. It checks lookup, traversal, capacity and slot reuse
  against an array indexed by key.
- The red-black tree test predicts the exact shape and colors after each
  insertion. It checks parent links, root color, red children, black height,
  traversal and all five searches after every update.
- The AVL tree test predicts the exact shape after each insertion. It
  recomputes subtree heights to check balance factors and verifies parent
  links, traversal and all five searches after every update.
- The binary heap test checks node indices, parent order and the minimum
  priority after insertions, removals, pops and priority changes. The input
  includes equal priorities and insertions into a full heap.
- The queue test checks FIFO order, both endpoints, physical slots and
  traversal against a linear array as entries wrap around a five-slot buffer.
- The stack test checks LIFO order, the top and traversal against a linear
  array after pushes, pops and clears in a five-slot buffer.
- The ring buffer test compares buffers of `void*` and `int*` with a five-slot
  linear array. It checks rejection by `push`, eviction by `push_force`, pops,
  physical slots, indexing and traversal.
- The deque test checks physical slots, logical indices and traversal against
  a linear array after pushes and pops at either end of a five-slot buffer.
- The array list test checks contiguous storage, indexing and traversal after
  insertions, replacements, ordered removals and swap removals.
- The range set tests compare all four storage types with one flag per integer
  in a 99-value domain. They check updates, cross-word bitmap insertions, partial
  results in four slots, lookup, iteration and complete coverage. Enabling the
  allocator also tests all four dynamic variants.
- The bitmap test compares all 37 bits, the set-bit count and the empty and
  full states with a boolean array after single-bit updates, clears and fills.
- The memory pool test checks both APIs against an array of block indices.
  It verifies each free-list link, allocation order, full status and live
  data after allocations, releases and reinitializations.

The red-black and AVL tests use separate reference trees with only child
links. Each model predicts the root and children before the library inserts
a key. After a removal, the test checks the tree invariants and expected
keys, then copies the resulting shape into the model for the next insertion.

Use a separate build with coverage disabled to keep the unit test counts
independent of this run.

```sh
cmake -S . -B build/randomized -DLWC_BUILD_RANDOMIZED_TESTS=ON -DLWC_ENABLE_COVERAGE=OFF
cmake --build build/randomized --target randomized_linkedlist_test randomized_forwardlist_test randomized_tree_test randomized_hashset_test randomized_hashmap_test randomized_rbtree_test randomized_avltree_test randomized_heap_test randomized_queue_test randomized_stack_test randomized_ringbuffer_test randomized_deque_test randomized_arraylist_test randomized_rangeset_test randomized_rangeset_bitmap_test randomized_rangeset_rbtree_test randomized_rangeset_avltree_test randomized_bitmap_test randomized_mempool_test
ctest --test-dir build/randomized -L randomized --output-on-failure
```
