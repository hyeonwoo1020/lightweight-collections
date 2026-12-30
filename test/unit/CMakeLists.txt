function(lwc_add_test name source)
    lwc_add_executable(${name} ${source})

    if(LWC_ENABLE_COVERAGE)
        target_compile_options(${name} PRIVATE -O0 -g --coverage)
    endif()

    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES LABELS unit)
endfunction()

# Compile each invalid template only when CTest checks its diagnostic.
function(lwc_add_compile_error_test name source line diagnostic)
    add_library(${name} OBJECT EXCLUDE_FROM_ALL ${source})
    target_link_libraries(${name} PRIVATE lwc)
    add_test(NAME ${name} COMMAND "${CMAKE_COMMAND}" --build "${CMAKE_BINARY_DIR}"
        --config "$<CONFIG>" --target ${name})

    # GCC can point at the key directly. Clang reports it in a later expansion note.
    if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$" AND
            NOT CMAKE_C_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        get_filename_component(filename "${source}" NAME)
        set(location "${filename}:${line}:[0-9]+:")
        set(diagnostic "${location}.*${diagnostic}|${diagnostic}.*${location}")
    endif()

    set_tests_properties(${name} PROPERTIES LABELS unit RESOURCE_LOCK lwc_build
        PASS_REGULAR_EXPRESSION "${diagnostic}")
endfunction()

if(LWC_ENABLE_ALLOCATOR)
    lwc_add_test(allocator_test src/allocator.c)
    lwc_add_test(tmpl_dynamic_test src/tmpl/dynamic.c)
    lwc_add_test(tmpl_hash_dynamic_test src/tmpl/hash_dynamic.c)
    lwc_add_test(strintern_test src/strintern.c)
endif()

lwc_add_test(linkedlist_test src/linkedlist.c)
lwc_add_test(tmpl_linkedlist_test src/tmpl/linkedlist.c)
lwc_add_test(forwardlist_test src/forwardlist.c)
lwc_add_test(tmpl_forwardlist_test src/tmpl/forwardlist.c)
lwc_add_test(tree_test src/tree.c)
lwc_add_test(tmpl_tree_test src/tmpl/tree.c)
lwc_add_test(hashset_test src/hashset.c)
lwc_add_test(tmpl_hashset_test src/tmpl/hashset.c)
lwc_add_test(tmpl_hashset_keys_test src/tmpl/hashset_keys.c)
lwc_add_test(tmpl_hashmap_test src/tmpl/hashmap.c)
lwc_add_test(rbtree_test src/rbtree.c)
lwc_add_test(tmpl_rbtree_test src/tmpl/rbtree.c)
lwc_add_test(avltree_test src/avltree.c)
lwc_add_test(tmpl_avltree_test src/tmpl/avltree.c)
lwc_add_test(heap_test src/heap.c)
lwc_add_test(tmpl_heap_test src/tmpl/heap.c)
lwc_add_test(circular_test src/circular.c)
lwc_add_test(queue_test src/queue.c)
lwc_add_test(tmpl_queue_test src/tmpl/queue.c)
lwc_add_test(stack_test src/stack.c)
lwc_add_test(tmpl_stack_test src/tmpl/stack.c)
lwc_add_test(deque_test src/deque.c)
lwc_add_test(tmpl_deque_test src/tmpl/deque.c)
lwc_add_test(arraylist_test src/arraylist.c)
lwc_add_test(tmpl_arraylist_test src/tmpl/arraylist.c)
lwc_add_test(tmpl_bitmap_test src/tmpl/bitmap.c)
lwc_add_test(mempool_test src/mempool.c)
lwc_add_test(tmpl_mempool_test src/tmpl/mempool.c)
lwc_add_test(tmpl_custom_key_test src/tmpl/custom_key.c)
lwc_add_test(tmpl_key_order_test src/tmpl/key_order.c)
lwc_add_compile_error_test(tmpl_hashmap_ordered_key_test compile_fail/hashmap_ordered_key.c 6
    "LWC_HASHMAP requires a hashable key.*LWC_KEY_HASHED or LWC_KEY_CUSTOM")
lwc_add_compile_error_test(tmpl_avltree_hashed_key_test compile_fail/avltree_hashed_key.c 17
    "LWC_AVLTREE requires an ordered key.*LWC_KEY_ORDERED or LWC_KEY_CUSTOM")
lwc_add_test(initializer_test src/initializer.c)
lwc_add_test(memory_requirements_test src/memory_requirements.c)
set_tests_properties(memory_requirements_test PROPERTIES SKIP_RETURN_CODE 77)
