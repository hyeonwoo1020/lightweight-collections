## Collection benchmarks

From the repository root, build the benchmarks in a separate Release directory.
Use `-V` to see the measurements for passing tests.

```sh
cmake -S . -B build/benchmark -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DLWC_BUILD_BENCHMARKS=ON
cmake --build build/benchmark --config Release --target benchmarks
ctest --test-dir build/benchmark -C Release -L benchmark -V
```

To build and run just the hash set benchmark, use the same configuration and run

```sh
cmake --build build/benchmark --config Release --target benchmark_hashset
ctest --test-dir build/benchmark -C Release -R '^benchmark_hashset$' -V
```

### Reading the results

Each row identifies the operation, item count (`n`) and scenario. After one
warm-up batch, the runner takes seven samples and reports the median in
nanoseconds per operation (`ns/op`). It times each step separately. For
example, `hashset.find_hit` measures lookups in an already populated set.

| Items per batch | Batches per sample | Operations per sample |
|---:|---:|---:|
| 64 | 4,096 | 262,144 |
| 1,024 | 256 | 262,144 |
| 4,096 | 64 | 262,144 |
| 65,536 | 4 | 262,144 |

The timed loops include storing returned pointers for verification.
Each batch incurs timer and function call overhead, which has the largest
effect on short operations at 64 items. Treat these values as batch averages.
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
| Linked list and forward list | Append, traverse from head to tail, remove from the head. Link the same array of nodes in address order (`sequential`) and in a fixed permutation (`shuffled`). |
| N-ary tree | Append children to a single root, visit them in preorder, detach them in insertion order. |
| Hash set, hash map, red-black tree and AVL tree | In the `default` scenario, insert shuffled even keys, look up each stored key and look up each adjacent odd key. Remove by key in the map and by known node in the other collections. The set and map use `n / 2 + 1` buckets. |
| Binary heap | Insert shuffled priorities, pop in ascending order. |
| Queue and stack | Push to capacity, then pop in FIFO or LIFO order. |
| Ring buffer | Use `push` to fill the buffer and then overwrite every slot. Pop the replacements in FIFO order. |
| Deque | Push at the front, pop at the back. |
| Array list | Append, read shuffled indices, repeatedly swap-remove at index zero. |
| Memory pool and C allocator | Allocate all blocks, then free them in reverse order. Each `malloc` requests `sizeof(int_pool_block)` bytes. Pool initialization is excluded. |

### Hash set and hash map load and collisions

Load is the number of items divided by the number of buckets. The map has
one entry slot per item in every scenario. The additional
scenarios use the integer key modulo the bucket count. All missing keys
probe occupied buckets so that a miss traverses the entire chain.

| Scenario | Buckets | Keys per occupied bucket |
|---|---:|---:|
| `load=0.5 uniform` | 2n | 1 |
| `load=1 uniform` | n | 1 |
| `load=2 uniform` | n / 2 | 2 |
| `load=4 uniform` | n / 4 | 4 |
| `load=1 clustered` | n | 8 |

Compare the two load-one rows to isolate the effect of collisions. Both use
the same permutation of integers from 0 to n − 1. The clustered case multiplies
each key by eight, leaving seven out of every eight buckets empty.

### Comparing compiler optimizations

With Python 3 and GCC or Clang using a GNU-style driver, run

```sh
python3 test/benchmark/compare.py
```

The script builds the static library and benchmarks separately for `-O2`,
`-O3` and `-Os`. It runs the tests in sequence and writes one row per
operation, size and scenario to `build/benchmark-compare/results.csv`.
The three timing columns use `ns/op`. Each build directory also contains
its own `results.log`. Ordinary CTest runs do not require Python.

On Linux, inspect the compiled library sections with GNU `size` after the
comparison. These totals exclude code generated from templates in callers
and the storage that callers supply for their collections.

```sh
for option in O2 O3 Os; do
    echo "$option"
    size -t "build/benchmark-compare/$option/liblwc.a"
done
```
