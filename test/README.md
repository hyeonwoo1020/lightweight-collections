# Testing lwc

Run the commands below from the repository root. A standalone build enables
unit tests by default. Randomized tests and benchmarks are optional.

The [CMake presets](../docs/build.md#cmake-presets) use matching names for
configuration, builds and test runs. For example, the `sanitizer` preset
runs both unit and randomized tests with ASan and UBSan.

```sh
cmake --preset sanitizer
cmake --build --preset sanitizer
ctest --preset sanitizer
```

## Unit tests

```sh
cmake -S . -B build/unit -DBUILD_TESTING=ON
cmake --build build/unit --config Release
ctest --test-dir build/unit -C Release -L unit --output-on-failure
```

Add `-DLWC_ENABLE_ALLOCATOR=ON` to the configure command to test the allocator,
dynamic collections and string interning.

Use `-R` to select a test by name. For example, this runs the fixed-capacity
queue tests for both pointers and structures.

```sh
ctest --test-dir build/unit -C Release -R '^tmpl_queue_test$' --output-on-failure
```

## Finding a unit test

| What to check | Where to look | Example |
|---|---|---|
| Node links, storage layout and library-wide checks | [`unit/src/`](unit/src/) | [Linked list node operations](unit/src/linkedlist.c) |
| Generated APIs for each collection | [`unit/src/tmpl/`](unit/src/tmpl/) | [Typed linked lists](unit/src/tmpl/linkedlist.c) |
| Operations shared by templates | [`unit/src/tmpl/common/`](unit/src/tmpl/common/) | [Circular indexing for queues and deques](unit/src/tmpl/common/circular.c) |
| Diagnostics for invalid templates | [`unit/compile_fail/`](unit/compile_fail/) | [An ordered key used with a hash map](unit/compile_fail/hashmap_ordered_key.c) |

The [unit test configuration](unit/CMakeLists.txt) lists the CTest names.
CTest builds each invalid template separately and checks the compiler's
diagnostic. These cases run with the `unit` label.

## Optional checks

Follow the linked guides to configure and build each suite. The commands
below use the build directories from those guides.

| Guide | CMake option | Run with |
|---|---|---|
| [Runtime API checks](../docs/build.md#runtime-api-checks) | `-DLWC_ENABLE_DEBUG_CHECKS=ON` | `ctest --test-dir build/checks -C Debug -L debug --output-on-failure` |
| [Randomized tests](randomized/README.md) | `-DLWC_BUILD_RANDOMIZED_TESTS=ON` | `ctest --test-dir build/randomized -L randomized --output-on-failure` |
| [Benchmarks](benchmark/README.md) | `-DLWC_BUILD_BENCHMARKS=ON` | `ctest --test-dir build/benchmark -C Release -L benchmark -V` |
| [Unit test coverage](coverage/README.md) | `-DLWC_ENABLE_COVERAGE=ON` | `ctest --test-dir build -L unit --output-on-failure` |

For coverage, start with a fresh GCC build and run
`gcovr --config test/coverage/gcovr.cfg` after the unit tests.

With runtime checks enabled, the `debug` tests also run under the `unit` label.
Each case runs in a separate process. The test passes only if the process
fails and reports the expected diagnostic. Enable `LWC_ENABLE_ALLOCATOR`
to include the string interning case.
