/* Give disabled templates a temporary ID in the second argument of LWC_TMPL_CHECK. */
#if defined(LWC_TMPL_CHECK) && !defined(LWC_ENABLE_ALLOCATOR)
#define LWC_QUEUE_DYNAMIC(...) , 1
#define LWC_STACK_DYNAMIC(...) , 2
#define LWC_RINGBUFFER_DYNAMIC(...) , 3
#define LWC_DEQUE_DYNAMIC(...) , 4
#define LWC_ARRAYLIST_DYNAMIC(...) , 5
#define LWC_HEAP_DYNAMIC(...) , 6
#define LWC_HASHSET_DYNAMIC(...) , 7
#define LWC_HASHMAP_DYNAMIC(...) , 8
#define LWC_RANGESET_DYNAMIC(...) , 9

#if LWC_TMPL_CHECK(LWC_TEMPLATE)
#define LWC_TMPL_DISABLED_ID LWC_TMPL_CHECK(LWC_TEMPLATE)
#endif
#endif

#ifndef LWC_TMPL_DISABLED_ID
#define LWC_TMPL_DISABLED_ID 0
#endif

/* Report a missing header first if the fixed template is also unavailable. */
#if defined(LWC_QUEUE) && LWC_TMPL_DISABLED_ID == 1
#error "LWC_QUEUE_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#elif defined(LWC_STACK) && LWC_TMPL_DISABLED_ID == 2
#error "LWC_STACK_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#elif defined(LWC_RINGBUFFER) && LWC_TMPL_DISABLED_ID == 3
#error "LWC_RINGBUFFER_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#elif defined(LWC_DEQUE) && LWC_TMPL_DISABLED_ID == 4
#error "LWC_DEQUE_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#elif defined(LWC_ARRAYLIST) && LWC_TMPL_DISABLED_ID == 5
#error "LWC_ARRAYLIST_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#elif defined(LWC_HEAP) && LWC_TMPL_DISABLED_ID == 6
#error "LWC_HEAP_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#elif defined(LWC_HASHSET) && LWC_TMPL_DISABLED_ID == 7
#error "LWC_HASHSET_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#elif defined(LWC_HASHMAP) && LWC_TMPL_DISABLED_ID == 8
#error "LWC_HASHMAP_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#elif defined(LWC_RANGESET) && LWC_TMPL_DISABLED_ID == 9
#error "LWC_RANGESET_DYNAMIC requires LWC_ENABLE_ALLOCATOR."
#else
#error "Invalid LWC_TEMPLATE definition. Check that the collection header is included."
#endif

#undef LWC_TMPL_DISABLED_ID
#if defined(LWC_TMPL_CHECK) && !defined(LWC_ENABLE_ALLOCATOR)
#undef LWC_QUEUE_DYNAMIC
#undef LWC_STACK_DYNAMIC
#undef LWC_RINGBUFFER_DYNAMIC
#undef LWC_DEQUE_DYNAMIC
#undef LWC_ARRAYLIST_DYNAMIC
#undef LWC_HEAP_DYNAMIC
#undef LWC_HASHSET_DYNAMIC
#undef LWC_HASHMAP_DYNAMIC
#undef LWC_RANGESET_DYNAMIC
#endif
