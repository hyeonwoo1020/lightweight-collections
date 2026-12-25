## Randomized linked list test

This optional test compares the list with an array after each of 10,000
operations. The fixed seed reproduces the sequence with the same C library.

Use a separate build with coverage disabled to keep the unit test counts
independent of this run.

```sh
cmake -S . -B build/randomized -DLWC_BUILD_RANDOMIZED_TESTS=ON -DLWC_ENABLE_COVERAGE=OFF
cmake --build build/randomized --target randomized_linkedlist_test
ctest --test-dir build/randomized -L randomized --output-on-failure
```
