cmake_minimum_required(VERSION 3.20)

project(lightweight-collections LANGUAGES C)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(LWC_IS_TOP_LEVEL ON)
    if(NOT CMAKE_CONFIGURATION_TYPES AND "${CMAKE_BUILD_TYPE}" STREQUAL "")
        set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
    endif()

    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
else()
    set(LWC_IS_TOP_LEVEL OFF)
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(LWC_ENABLE_WERROR "Treat compiler warnings as errors" OFF)
option(LWC_ENABLE_DEBUG_CHECKS "Check collection preconditions at runtime" OFF)
option(LWC_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(LWC_ENABLE_ALLOCATOR "Enable the allocator API, dynamic collections and string interning" OFF)

function(lwc_enable_warnings target)
    if(MSVC OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        target_compile_options(${target} PRIVATE
            /W4
            $<$<BOOL:${LWC_ENABLE_WERROR}>:/WX>
        )
    elseif(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        target_compile_options(${target} PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wshadow
            -Wconversion
            -Wstrict-prototypes
            -Wmissing-prototypes
            $<$<BOOL:${LWC_ENABLE_WERROR}>:-Werror>
        )

        if(CMAKE_C_COMPILER_ID STREQUAL "GNU" AND CMAKE_C_COMPILER_VERSION VERSION_GREATER_EQUAL 8)
            target_compile_options(${target} PRIVATE -Wcast-align=strict)
        else()
            target_compile_options(${target} PRIVATE -Wcast-align)
        endif()
    endif()
endfunction()

function(lwc_add_executable target source)
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE lwc)
    lwc_enable_warnings(${target})
endfunction()

if(LWC_ENABLE_SANITIZERS)
    if(MSVC OR CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC" OR
            NOT CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        message(FATAL_ERROR "LWC_ENABLE_SANITIZERS requires GCC or Clang with a GNU-style driver")
    endif()

    # Stop on the first UBSan error so CTest cannot report a passing test.
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer)
endif()

add_library(lwc src/lwc_linkedlist.c src/lwc_forwardlist.c src/lwc_tree.c src/lwc_hashset.c
    src/lwc_rbtree.c src/lwc_avltree.c src/lwc_heap.c src/lwc_mempool.c)
add_library(lwc::lwc ALIAS lwc)
target_compile_features(lwc PUBLIC c_std_99)
target_include_directories(lwc PUBLIC "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
lwc_enable_warnings(lwc)

if(LWC_ENABLE_DEBUG_CHECKS)
    target_compile_definitions(lwc PUBLIC LWC_ENABLE_DEBUG_CHECKS)
endif()

if(LWC_ENABLE_ALLOCATOR)
    target_sources(lwc PRIVATE src/lwc_allocator.c src/lwc_strintern.c)
    target_compile_definitions(lwc PUBLIC LWC_ENABLE_ALLOCATOR)
endif()

if(CMAKE_C_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(lwc PUBLIC /Zc:preprocessor)
endif()

if(WIN32 AND BUILD_SHARED_LIBS)
    set_target_properties(lwc PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)

    # Keep examples and tests next to the DLL so Windows can find it at runtime.
    if(NOT DEFINED CMAKE_RUNTIME_OUTPUT_DIRECTORY)
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
    endif()
endif()

if(LWC_ENABLE_SANITIZERS)
    target_link_options(lwc PUBLIC -fsanitize=address,undefined)
endif()

option(LWC_ENABLE_EXAMPLES "Build example programs" OFF)
option(LWC_ENABLE_COVERAGE "Enable GCC coverage instrumentation" OFF)
option(LWC_INSTALL "Install lwc and its CMake package" ${LWC_IS_TOP_LEVEL})

if(LWC_ENABLE_COVERAGE)
    if(NOT CMAKE_C_COMPILER_ID STREQUAL "GNU")
        message(FATAL_ERROR "LWC_ENABLE_COVERAGE requires GCC")
    endif()

    target_compile_options(lwc PRIVATE -O0 -g --coverage)
    target_link_options(lwc PUBLIC --coverage)
endif()

if(LWC_ENABLE_EXAMPLES)
    add_subdirectory(examples)
endif()

if(LWC_IS_TOP_LEVEL)
    include(CTest)
    if(BUILD_TESTING)
        add_subdirectory(test)
    endif()
endif()

if(LWC_INSTALL)
    include(GNUInstallDirs)
    include(CMakePackageConfigHelpers)

    set(lwc_cmake_dir "${CMAKE_INSTALL_LIBDIR}/cmake/lwc")
    configure_package_config_file(cmake/lwcConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/lwcConfig.cmake"
        INSTALL_DESTINATION "${lwc_cmake_dir}"
        NO_SET_AND_CHECK_MACRO)

    install(TARGETS lwc EXPORT lwcTargets INCLUDES DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    export(EXPORT lwcTargets NAMESPACE lwc:: FILE "${CMAKE_CURRENT_BINARY_DIR}/lwcTargets.cmake")
    install(DIRECTORY include/lwc DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}" FILES_MATCHING PATTERN "*.h")
    install(FILES LICENSE DESTINATION "${CMAKE_INSTALL_DATADIR}/licenses/lwc")
    install(EXPORT lwcTargets NAMESPACE lwc:: DESTINATION "${lwc_cmake_dir}")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/lwcConfig.cmake" DESTINATION "${lwc_cmake_dir}")
endif()
