## Unit test coverage

Run from the repository root with GCC, CMake and gcovr installed.
Use a fresh build directory for each measurement to avoid accumulating counts.

```sh
cmake -S . -B build -DLWC_ENABLE_COVERAGE=ON
cmake --build build
ctest --test-dir build --output-on-failure
gcovr --config test/coverage/gcovr.cfg
```

Open `build/index.html` to view the coverage report. The optional
[randomized test](../randomized/README.md) is disabled by default.

GCC records the generated functions in `include/lwc/tmpl/linkedlist.h` and
`include/lwc/tmpl/hashtable.h`. The default report includes both headers.
Types generated from the same template share source lines, so check function
and branch coverage alongside line coverage.
