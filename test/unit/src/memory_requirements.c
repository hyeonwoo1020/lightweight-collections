/**
 * @file
 * @brief Checks the 32-bit and 64-bit x86 memory requirements in the README.
 */
#if defined(__i386__) || defined(_M_IX86) || defined(__x86_64__) || defined(_M_X64)

#include <lwc/allocator.h>
#include <lwc/arraylist.h>
#include <lwc/avltree.h>
#include <lwc/bitmap.h>
#include <lwc/deque.h>
#include <lwc/forwardlist.h>
#include <lwc/hashmap.h>
#include <lwc/hashset.h>
#include <lwc/heap.h>
#include <lwc/linkedlist.h>
#include <lwc/mempool.h>
#include <lwc/queue.h>
#include <lwc/rangeset.h>
#include <lwc/rbtree.h>
#include <lwc/ringbuffer.h>
#include <lwc/stack.h>
#include <lwc/strintern.h>
#include <lwc/tree.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

static const bool is_32_bit = sizeof(void*) == 4;

/* Keep the quick-start item separate so its padding is part of the example. */
struct item {
	int value;
	struct lwc_linkedlist_node node;
};

struct record {
	int key;
	struct lwc_forwardlist_node link;
	struct lwc_tree_node tree;
	struct lwc_hashset_node hash;
	struct lwc_rbtree_node rb;
	struct lwc_avltree_node avl;
	struct lwc_heap_node heap;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_FORWARDLIST(record_list, struct record, link)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_TREE(record_tree, struct record, tree)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHSET(record_set, struct record, hash, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item*, LWC_KEY_UINT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(record_rbtree, struct record, rb, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_AVLTREE(record_avltree, struct record, avl, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HEAP(record_heap, struct record, heap, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_QUEUE(int_queue, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_QUEUE(int_ptr_queue, int*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_STACK(int_stack, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(int_buffer, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_DEQUE(int_deque, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(int_array, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET(id_set, uint32_t)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_BITMAP(id_bitmap_set, uint32_t)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_RBTREE(id_rb_set, uint32_t)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_AVLTREE(id_avl_set, uint32_t)
#include <lwc/template.h>

#ifdef LWC_ENABLE_ALLOCATOR
#define LWC_TEMPLATE LWC_RANGESET_RBTREE_DYNAMIC(dynamic_id_rb_set, uint32_t)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_AVLTREE_DYNAMIC(dynamic_id_avl_set, uint32_t)
#include <lwc/template.h>
#endif

#define LWC_TEMPLATE LWC_BITMAP(flags_65, 65)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_MEMPOOL(int_pool, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_MEMPOOL(item_pool, struct item)
#include <lwc/template.h>

/* Check the fixed list object and the two links embedded in each item. */
static void test_linkedlist_object_and_node_sizes(void) {
	assert(sizeof(struct lwc_linkedlist) == (is_32_bit ? 12u : 24u));
	assert(sizeof(item_list) == sizeof(struct lwc_linkedlist));
	assert(sizeof(struct lwc_linkedlist_node) == (is_32_bit ? 8u : 16u));
}

/* The two quick-start items already include their nodes and alignment padding. */
static void test_quick_start_list_with_two_items(void) {
	assert(sizeof(struct item) == (is_32_bit ? 12u : 24u));
	assert(sizeof(item_list) + sizeof(struct item[2]) == (is_32_bit ? 36u : 72u));
}

/* Check the list object and the single link per item. */
static void test_forwardlist_object_and_node_sizes(void) {
	assert(sizeof(struct lwc_forwardlist) == (is_32_bit ? 12u : 24u));
	assert(sizeof(record_list) == sizeof(struct lwc_forwardlist));
	assert(sizeof(struct lwc_forwardlist_node) == (is_32_bit ? 4u : 8u));
}

/* The root pointer belongs to the tree. Each node, including the root, has five links. */
static void test_tree_object_and_node_sizes(void) {
	assert(sizeof(struct lwc_tree) == (is_32_bit ? 4u : 8u));
	assert(sizeof(record_tree) == sizeof(struct lwc_tree));
	assert(sizeof(struct lwc_tree_node) == (is_32_bit ? 20u : 40u));
}

/* Check the fixed set, embedded node and separate bucket head independently. */
static void test_hashset_object_node_and_bucket_sizes(void) {
	struct lwc_hashset set;

	assert(sizeof(struct lwc_hashset) == (is_32_bit ? 12u : 24u));
	assert(sizeof(record_set) == sizeof(struct lwc_hashset));
	assert(sizeof(struct lwc_hashset_node) == (is_32_bit ? 8u : 16u));
	assert(sizeof(set.buckets[0]) == (is_32_bit ? 4u : 8u));
}

/* Each unsigned key shares an entry with two links and a value pointer. */
static void test_hashmap_object_entry_and_bucket_sizes(void) {
	assert(sizeof(item_map) == (is_32_bit ? 24u : 48u));
	assert(sizeof(item_map_entry) == (is_32_bit ? 16u : 32u));
	assert(sizeof(item_map_bucket) == (is_32_bit ? 4u : 8u));
}

/* The red-black node size includes the color and trailing padding. */
static void test_rbtree_object_and_node_sizes(void) {
	assert(sizeof(struct lwc_rbtree) == (is_32_bit ? 8u : 16u));
	assert(sizeof(record_rbtree) == sizeof(struct lwc_rbtree));
	assert(sizeof(struct lwc_rbtree_node) == (is_32_bit ? 16u : 32u));
}

/* The AVL node size includes the balance factor and trailing padding. */
static void test_avltree_object_and_node_sizes(void) {
	assert(sizeof(struct lwc_avltree) == (is_32_bit ? 8u : 16u));
	assert(sizeof(record_avltree) == sizeof(struct lwc_avltree));
	assert(sizeof(struct lwc_avltree_node) == (is_32_bit ? 16u : 32u));
}

/* The heap stores an index per item and a node pointer per capacity slot. */
static void test_heap_object_node_and_slot_sizes(void) {
	struct lwc_heap heap;

	assert(sizeof(struct lwc_heap) == (is_32_bit ? 12u : 24u));
	assert(sizeof(record_heap) == sizeof(struct lwc_heap));
	assert(sizeof(struct lwc_heap_node) == (is_32_bit ? 4u : 8u));
	assert(sizeof(heap.nodes[0]) == (is_32_bit ? 4u : 8u));
}

/* Count all 100 integer slots in the README queue example, even when empty. */
static void test_queue_with_one_hundred_slots(void) {
	int_queue queue;

	assert(sizeof(int_queue) == (is_32_bit ? 16u : 32u));
	assert(sizeof(queue.items[0]) == 4);
	assert(sizeof(queue) + 100 * sizeof(queue.items[0]) == (is_32_bit ? 416u : 432u));
}

/* A queue of pointers needs one address per slot, excluding the integers themselves. */
static void test_pointer_queue_with_one_hundred_slots(void) {
	int_ptr_queue queue;

	assert(sizeof(queue) == sizeof(int_queue));
	assert(sizeof(queue.items[0]) == (is_32_bit ? 4u : 8u));
	assert(sizeof(queue) + 100 * sizeof(queue.items[0]) == (is_32_bit ? 416u : 832u));
}

/* Check the stack object and its caller-provided integer slots. */
static void test_stack_object_and_slot_sizes(void) {
	int_stack stack;

	assert(sizeof(stack) == (is_32_bit ? 12u : 24u));
	assert(sizeof(stack.items[0]) == 4);
}

/* Check the circular buffer object and the integer stored in each slot. */
static void test_ringbuffer_object_and_slot_sizes(void) {
	int_buffer buffer;

	assert(sizeof(buffer) == (is_32_bit ? 16u : 32u));
	assert(sizeof(buffer.items[0]) == 4);
}

/* Check the deque object and the integer stored in each slot. */
static void test_deque_object_and_slot_sizes(void) {
	int_deque deque;

	assert(sizeof(deque) == (is_32_bit ? 16u : 32u));
	assert(sizeof(deque.items[0]) == 4);
}

/* Check the array list object and the integer stored in each slot. */
static void test_arraylist_object_and_slot_sizes(void) {
	int_array list;

	assert(sizeof(list) == (is_32_bit ? 12u : 24u));
	assert(sizeof(list.items[0]) == 4);
}

/* The set and each of its range slots hold two 32-bit endpoints. */
static void test_rangeset_object_and_slot_sizes(void) {
	assert(sizeof(id_set) == (is_32_bit ? 20u : 32u));
	assert(sizeof(id_set_range) == 8);
}

/* Fixed trees include a free list. Dynamic trees allocate only live nodes. */
static void test_rangeset_bitmap_and_tree_sizes(void) {
	assert(sizeof(id_bitmap_set) == (is_32_bit ? 20u : 32u));
	assert(sizeof(id_rb_set) == (is_32_bit ? 20u : 32u));
	assert(sizeof(id_avl_set) == sizeof(id_rb_set));
	assert(sizeof(id_rb_set_node) == (is_32_bit ? 24u : 40u));
	assert(sizeof(id_avl_set_node) == sizeof(id_rb_set_node));
#ifdef LWC_ENABLE_ALLOCATOR
	assert(sizeof(dynamic_id_rb_set) == (is_32_bit ? 16u : 24u));
	assert(sizeof(dynamic_id_avl_set) == sizeof(dynamic_id_rb_set));
	assert(sizeof(dynamic_id_rb_set_node) == sizeof(id_rb_set_node));
	assert(sizeof(dynamic_id_avl_set_node) == sizeof(id_avl_set_node));
#endif
}

/* A 65-bit bitmap needs exactly three 32-bit words on both x86 targets. */
static void test_bitmap_contains_only_the_word_array(void) {
	flags_65 bits;

	assert(sizeof(bits.words) == 12);
	assert(sizeof(bits) == sizeof(bits.words));
}

/* A block shares storage between its item and the free link. */
static void test_mempool_object_and_block_sizes(void) {
	assert(sizeof(struct lwc_mempool) == (is_32_bit ? 4u : 8u));
	assert(sizeof(int_pool) == sizeof(struct lwc_mempool));
	assert(sizeof(int_pool_block) == (is_32_bit ? 4u : 8u));
	assert(sizeof(item_pool_block) == (is_32_bit ? 12u : 24u));
}

#ifdef LWC_ENABLE_ALLOCATOR
static size_t allocation_size;

static void* record_allocation_size(size_t size) {
	allocation_size = size;
	return malloc(size);
}

/* "cat" needs four bytes after the header. Some x86 ABIs align the key to eight bytes. */
static void test_strintern_object_and_entry_sizes(void) {
	struct key_alignment {
		char byte;
		uint64_t key;
	};
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_allocator allocator = { record_allocation_size, free };
	struct lwc_strintern table;
	struct lwc_avltree buckets[3];
	const char* value;
	bool success;

	success = lwc_set_allocator(&allocator);
	assert(success);
	success = lwc_strintern_init(&table, buckets, 3);
	assert(success);

	value = lwc_strintern_acquire(&table, "cat");

	assert(value != NULL);
	assert(sizeof(table) == (is_32_bit ? 12u : 24u));
	assert(sizeof(buckets[0]) == (is_32_bit ? 8u : 16u));
	if(is_32_bit)
		assert(allocation_size == (offsetof(struct key_alignment, key) == 4 ? 32u : 36u));
	else
		assert(allocation_size == 52u);

	lwc_strintern_release(&table, value);
	success = lwc_set_allocator(&original);
	assert(success);
}
#endif

int main(void) {
	test_linkedlist_object_and_node_sizes();
	test_quick_start_list_with_two_items();
	test_forwardlist_object_and_node_sizes();
	test_tree_object_and_node_sizes();
	test_hashset_object_node_and_bucket_sizes();
	test_hashmap_object_entry_and_bucket_sizes();
	test_rbtree_object_and_node_sizes();
	test_avltree_object_and_node_sizes();
	test_heap_object_node_and_slot_sizes();
	test_queue_with_one_hundred_slots();
	test_pointer_queue_with_one_hundred_slots();
	test_stack_object_and_slot_sizes();
	test_ringbuffer_object_and_slot_sizes();
	test_deque_object_and_slot_sizes();
	test_arraylist_object_and_slot_sizes();
	test_rangeset_object_and_slot_sizes();
	test_rangeset_bitmap_and_tree_sizes();
	test_bitmap_contains_only_the_word_array();
	test_mempool_object_and_block_sizes();
#ifdef LWC_ENABLE_ALLOCATOR
	test_strintern_object_and_entry_sizes();
#endif
	return 0;
}

#else

/* The README lists byte counts only for x86 targets. */
int main(void) {
	return 77;
}

#endif
