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
[randomized tests](../randomized/README.md) are disabled by default.

GCC attributes generated functions to their definitions in `include/lwc/tmpl/` and `include/lwc/tmpl/common/`.
For example, shared queue and deque operations appear in `include/lwc/tmpl/common/circular.h`.
The default report includes these headers.
Types generated from the same template share source lines, so check function
and branch coverage alongside line coverage.
