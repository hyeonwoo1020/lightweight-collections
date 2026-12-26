add_executable(linkedlist_example src/linkedlist.c)
target_link_libraries(linkedlist_example PRIVATE lwc)
lwc_enable_warnings(linkedlist_example)

add_executable(linkedlist_multiple_example src/linkedlist_multiple.c)
target_link_libraries(linkedlist_multiple_example PRIVATE lwc)
lwc_enable_warnings(linkedlist_multiple_example)

add_executable(hashtable_example src/hashtable.c)
target_link_libraries(hashtable_example PRIVATE lwc)
lwc_enable_warnings(hashtable_example)

add_executable(rbtree_example src/rbtree.c)
target_link_libraries(rbtree_example PRIVATE lwc)
lwc_enable_warnings(rbtree_example)

add_executable(avltree_example src/avltree.c)
target_link_libraries(avltree_example PRIVATE lwc)
lwc_enable_warnings(avltree_example)
