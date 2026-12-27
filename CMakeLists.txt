cmake_minimum_required(VERSION 3.20)

project(lightweight-collections LANGUAGES C)

if(NOT CMAKE_CONFIGURATION_TYPES AND "${CMAKE_BUILD_TYPE}" STREQUAL "")
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_SHARED_LIBS "Build shared libraries" OFF)
option(LWC_ENABLE_WERROR "Treat compiler warnings as errors" OFF)
option(LWC_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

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

    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
endif()

add_library(lwc src/dlinkedlist.c src/slinkedlist.c src/tree.c src/hashtable.c src/rbtree.c src/avltree.c src/heap.c
    src/queue.c src/stack.c src/ringbuffer.c src/deque.c src/arraylist.c src/mempool.c)
target_include_directories(lwc PUBLIC include)
lwc_enable_warnings(lwc)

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

include(CTest)
option(LWC_ENABLE_EXAMPLES "Build example programs" OFF)
option(LWC_ENABLE_COVERAGE "Enable GCC coverage instrumentation" OFF)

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

if(BUILD_TESTING)
    add_subdirectory(test)
endif()
