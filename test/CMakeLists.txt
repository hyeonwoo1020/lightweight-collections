add_subdirectory(unit)

option(LWC_BUILD_RANDOMIZED_TESTS "Build randomized tests" OFF)
if(LWC_BUILD_RANDOMIZED_TESTS)
    add_subdirectory(randomized)
endif()
