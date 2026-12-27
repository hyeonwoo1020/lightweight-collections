add_executable(dlinkedlist_example src/dlinkedlist.c)
target_link_libraries(dlinkedlist_example PRIVATE lwc)
lwc_enable_warnings(dlinkedlist_example)

add_executable(slinkedlist_example src/slinkedlist.c)
target_link_libraries(slinkedlist_example PRIVATE lwc)
lwc_enable_warnings(slinkedlist_example)

add_executable(tree_example src/tree.c)
target_link_libraries(tree_example PRIVATE lwc)
lwc_enable_warnings(tree_example)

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

add_executable(queue_example src/queue.c)
target_link_libraries(queue_example PRIVATE lwc)
lwc_enable_warnings(queue_example)

add_executable(stack_example src/stack.c)
target_link_libraries(stack_example PRIVATE lwc)
lwc_enable_warnings(stack_example)

add_executable(ringbuffer_example src/ringbuffer.c)
target_link_libraries(ringbuffer_example PRIVATE lwc)
lwc_enable_warnings(ringbuffer_example)

add_executable(deque_example src/deque.c)
target_link_libraries(deque_example PRIVATE lwc)
lwc_enable_warnings(deque_example)

add_executable(arraylist_example src/arraylist.c)
target_link_libraries(arraylist_example PRIVATE lwc)
lwc_enable_warnings(arraylist_example)

add_executable(mempool_example src/mempool.c)
target_link_libraries(mempool_example PRIVATE lwc)
lwc_enable_warnings(mempool_example)
