# Build and test

[All collections](../README.md#collections) · [Allocator configuration](allocator.md) · [한국어](ko/build.md)

## Building with CMake

- **Build tool** — CMake 3.20 or later
- **Working directory** — Repository root
- **Standalone defaults** — Static library and unit tests. Single-configuration generators use `RelWithDebInfo` if no build type is set.

**Build with examples and run unit tests**

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DLWC_ENABLE_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L unit --output-on-failure
```

| CMake option | Default | Effect when enabled |
|---|---|---|
| `BUILD_SHARED_LIBS` | `OFF` | Build a shared library. |
| `BUILD_TESTING` | `ON` | Build and register unit tests in standalone builds. |
| `LWC_INSTALL` | `ON` standalone, `OFF` as a subdirectory | Install the library, headers, license and CMake package. |
| `LWC_ENABLE_EXAMPLES` | `OFF` | Build the [basic and advanced examples](../examples/README.md). Add `LWC_ENABLE_ALLOCATOR=ON` for the dynamic examples, string interning and the custom allocator. |
| `LWC_ENABLE_ALLOCATOR` | `OFF` | Enable the [allocator API](../include/lwc/allocator.h), [dynamic templates](templates.md#dynamic-storage) and [string interning](collections/strintern.md). |
| `LWC_ENABLE_WERROR` | `OFF` | Treat compiler warnings as errors. |
| `LWC_ENABLE_SANITIZERS` | `OFF` | Enable AddressSanitizer and UndefinedBehaviorSanitizer on supported GCC and Clang toolchains. |
| `LWC_BUILD_RANDOMIZED_TESTS` | `OFF` | Add [randomized tests for the default collections](../test/randomized/README.md) when `BUILD_TESTING=ON`. |
| `LWC_BUILD_BENCHMARKS` | `OFF` | Add [benchmarks for the default collections](../test/benchmark/README.md) when `BUILD_TESTING=ON`. |
| `LWC_ENABLE_COVERAGE` | `OFF` | Enable GCC instrumentation for [unit test coverage](../test/coverage/README.md). |

## Compiling individual examples

Run these commands from the repository root with a C99 compiler. The fixed-capacity queue needs only headers.

```sh
cc -std=c99 -Iinclude examples/basic/src/queue.c -o queue
./queue
```

The [timer scheduler](../examples/advanced/src/timer_scheduler.c) uses a heap for deadlines, a hash set for ID lookups and a fixed pool for timer storage.

```sh
cc -std=c99 -Iinclude examples/advanced/src/timer_scheduler.c src/lwc_heap.c src/lwc_hashset.c src/lwc_mempool.c -o timer_scheduler
./timer_scheduler
```

String interning uses AVL trees for its buckets and the library allocator for its strings. Define `LWC_ENABLE_ALLOCATOR` when compiling both the application and the library sources.

```sh
cc -std=c99 -Iinclude -DLWC_ENABLE_ALLOCATOR examples/basic/src/strintern.c src/lwc_strintern.c src/lwc_avltree.c src/lwc_allocator.c -o strintern
./strintern
```

The [dynamic queue](../examples/dynamic/src/queue.c) needs only `src/lwc_allocator.c`. It grows from two slots to four while preserving FIFO order.

```sh
cc -std=c99 -Iinclude -DLWC_ENABLE_ALLOCATOR examples/dynamic/src/queue.c src/lwc_allocator.c -o dynamic_queue
./dynamic_queue
```

## Using lwc in another CMake project

**From source** — Place the repository in the `lightweight-collections` subdirectory of your project. After defining the `my_app` target, add these lines to your `CMakeLists.txt`.

```cmake
add_subdirectory(lightweight-collections)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

This preserves the parent build type and skips lwc tests even when the parent enables `BUILD_TESTING`. The existing `lwc` target also works with `add_subdirectory()`.

**From an installed package** — Run these commands from the library root, replacing `/path/to/prefix` with your installation directory.

```sh
cmake -S . -B build/install -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/install --config Release
cmake --install build/install --config Release --prefix /path/to/prefix
```

Configure your application with `-DCMAKE_PREFIX_PATH=/path/to/prefix` and use the installed target in its `CMakeLists.txt`.

```cmake
find_package(lwc CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

To use the same `find_package()` call before installation, build lwc with `LWC_INSTALL=ON` and configure your application with `-Dlwc_DIR=/path/to/lightweight-collections/build/install` pointing to the library's build directory.
