## Randomized tests

Each optional test runs 10,000 operations. The fixed seed reproduces the
sequence with the same C library.

- The doubly linked list test compares node links and order with an array.
- The singly linked list test checks the head, tail, count and each forward
  link against an array, including insertions and removals after a given node.
- The N-ary tree test moves subtrees between parents and compares links,
  depths, preorder and postorder with arrays of child indices.
- The hash table test distributes 32 keys across five buckets. It checks
  lookups, collision chains and traversal order after insertions, duplicate
  attempts, removals and clears.
- The red-black tree test checks parent links, root color, red children
  and black height after each insertion or removal. It compares traversal,
  exact lookup and all four comparison searches with an array indexed by key.
- The AVL tree test recomputes both subtree heights at each node after every
  update. It checks balance factors, parent links, traversal and all five
  searches against the expected keys.
- The binary heap test checks node indices, parent order and the minimum
  priority after insertions, removals, pops and priority changes. The input
  includes equal priorities and insertions into a full heap.
- The queue test checks FIFO order, both endpoints and traversal against
  a linear array as entries wrap around a five-slot buffer.
- The stack test checks LIFO order, the top and traversal against a linear
  array after pushes, pops and clears in a five-slot buffer.
- The ring buffer test compares buffers of `void*` and `int*` with a linear
  array of the five most recent entries. It checks evictions, pops, indexing
  and traversal.
- The deque test checks logical indices and traversal against a linear array
  after pushes and pops at either end of a five-slot circular buffer.
- The array list test checks contiguous storage, indexing and traversal after
  insertions, replacements, ordered removals and swap removals.
- The memory pool test checks both APIs against an array of block indices.
  It verifies allocation order, full status and live data after allocations,
  releases and reinitializations.

Use a separate build with coverage disabled to keep the unit test counts
independent of this run.

```sh
cmake -S . -B build/randomized -DLWC_BUILD_RANDOMIZED_TESTS=ON -DLWC_ENABLE_COVERAGE=OFF
cmake --build build/randomized --target randomized_linkedlist_test randomized_forwardlist_test randomized_tree_test randomized_hashtable_test randomized_rbtree_test randomized_avltree_test randomized_heap_test randomized_queue_test randomized_stack_test randomized_ringbuffer_test randomized_deque_test randomized_arraylist_test randomized_mempool_test
ctest --test-dir build/randomized -L randomized --output-on-failure
```
