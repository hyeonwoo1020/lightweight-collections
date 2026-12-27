## Collection benchmarks

From the repository root, build the benchmarks in a separate Release directory.
Use `-V` to see the measurements for passing tests.

```sh
cmake -S . -B build/benchmark -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DLWC_BUILD_BENCHMARKS=ON
cmake --build build/benchmark --config Release --target benchmarks
ctest --test-dir build/benchmark -C Release -L benchmark -V
```

To build and run just the hash table benchmark, use the same configuration and run

```sh
cmake --build build/benchmark --config Release --target benchmark_hashtable
ctest --test-dir build/benchmark -C Release -R '^benchmark_hashtable$' -V
```

### Reading the results

Each row reports the median time per operation in nanoseconds (`ns/op`).
After one warm-up batch, each benchmark takes seven samples. Each sample
repeats the workload 64 times with 4,096 items, giving 262,144 operations
per row per sample. The runner times each step separately. For example,
`hashtable.find_hit` measures lookups in an already populated table.

The timed loops include storing returned pointers for verification.
Input generation, collection initialization and result checks run outside
the timed loops. Checks remain active in Release builds. CTest runs the
benchmarks serially and applies no performance thresholds.

The timer uses `QueryPerformanceCounter` on Windows, `CLOCK_MONOTONIC`
where available on other platforms, and C process time (`clock()`) as a
fallback. Compare runs on the same machine with the same compiler and
build flags. Disable sanitizers and coverage when measuring performance.

### Workloads

| Collection | Timed operations in batch order |
|---|---|
| Linked list and forward list | Append, traverse from head to tail, remove from the head. |
| N-ary tree | Append children to a single root, visit them in preorder, detach them in insertion order. |
| Hash table, red-black tree and AVL tree | Insert shuffled even keys, look up each stored key, look up each adjacent odd key, remove known nodes. The hash table uses 2,049 buckets. |
| Binary heap | Insert shuffled priorities, pop in ascending order. |
| Queue and stack | Push to capacity, then pop in FIFO or LIFO order. |
| Ring buffer | Fill, overwrite every slot, then pop the replacements. |
| Deque | Push at the front, pop at the back. |
| Array list | Append, read shuffled indices, repeatedly swap-remove at index zero. |
| Memory pool | Allocate all blocks, then free them in reverse order. |
