add_subdirectory(unit)

option(LWC_BUILD_RANDOMIZED_TESTS "Build randomized tests" OFF)
if(LWC_BUILD_RANDOMIZED_TESTS)
    add_subdirectory(randomized)
endif()

option(LWC_BUILD_BENCHMARKS "Build collection benchmarks" OFF)
if(LWC_BUILD_BENCHMARKS)
    add_subdirectory(benchmark)
endif()
