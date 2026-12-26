function(lwc_add_test name source)
    add_executable(${name} ${source})
    target_link_libraries(${name} PRIVATE lwc)
    lwc_enable_warnings(${name})

    if(LWC_ENABLE_COVERAGE)
        target_compile_options(${name} PRIVATE -O0 -g --coverage)
    endif()

    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES LABELS unit)
endfunction()

lwc_add_test(linkedlist_test src/linkedlist.c)
lwc_add_test(tmpl_linkedlist_test src/tmpl/linkedlist.c)
lwc_add_test(hashtable_test src/hashtable.c)
lwc_add_test(tmpl_hashtable_test src/tmpl/hashtable.c)
lwc_add_test(tmpl_hashtable_keys_test src/tmpl/hashtable_keys.c)
