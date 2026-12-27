add_executable(linkedlist_example src/linkedlist.c)
target_link_libraries(linkedlist_example PRIVATE lwc)
lwc_enable_warnings(linkedlist_example)

add_executable(slist_example src/slist.c)
target_link_libraries(slist_example PRIVATE lwc)
lwc_enable_warnings(slist_example)

add_executable(hashtable_example src/hashtable.c)
target_link_libraries(hashtable_example PRIVATE lwc)
lwc_enable_warnings(hashtable_example)

add_executable(rbtree_example src/rbtree.c)
target_link_libraries(rbtree_example PRIVATE lwc)
lwc_enable_warnings(rbtree_example)

add_executable(avltree_example src/avltree.c)
target_link_libraries(avltree_example PRIVATE lwc)
lwc_enable_warnings(avltree_example)

add_executable(heap_example src/heap.c)
target_link_libraries(heap_example PRIVATE lwc)
lwc_enable_warnings(heap_example)
