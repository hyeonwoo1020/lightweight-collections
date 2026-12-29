/**
 * @file
 * @brief Checks zero initialization of base and generated collection types.
 */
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
#include <lwc/tree.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>

struct item {
	int key;
	struct lwc_linkedlist_node link;
	struct lwc_forwardlist_node forward;
	struct lwc_tree_node tree;
	struct lwc_hashset_node hash;
	struct lwc_rbtree_node rb;
	struct lwc_avltree_node avl;
	struct lwc_heap_node heap;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, link)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_FORWARDLIST(item_forwardlist, struct item, forward)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_TREE(item_tree, struct item, tree)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, hash, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item*, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(item_rbtree, struct item, rb, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_AVLTREE(item_avltree, struct item, avl, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HEAP(item_heap, struct item, heap, LWC_KEY_INT(key))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_QUEUE(int_queue, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_STACK(int_stack, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(int_buffer, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_DEQUE(int_deque, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(int_list, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET(int_set, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_BITMAP(flags, 33)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_MEMPOOL(int_pool, int)
#include <lwc/template.h>

/* Both doubly linked lists have no endpoints or entries. */
static void test_linkedlist_initializer(void) {
	static struct lwc_linkedlist base = LWC_LINKEDLIST_INITIALIZER;
	static item_list typed = LWC_LINKEDLIST_TMPL_INITIALIZER;

	assert(base.head == NULL);
	assert(base.tail == NULL);
	assert(base.count == 0);
	assert(typed.list.head == NULL);
	assert(typed.list.tail == NULL);
	assert(typed.list.count == 0);
}

/* Both singly linked lists have no endpoints or entries. */
static void test_forwardlist_initializer(void) {
	static struct lwc_forwardlist base = LWC_FORWARDLIST_INITIALIZER;
	static item_forwardlist typed = LWC_FORWARDLIST_TMPL_INITIALIZER;

	assert(base.head == NULL);
	assert(base.tail == NULL);
	assert(base.count == 0);
	assert(typed.list.head == NULL);
	assert(typed.list.tail == NULL);
	assert(typed.list.count == 0);
}

/* Neither N-ary tree has a root. */
static void test_tree_initializer(void) {
	static struct lwc_tree base = LWC_TREE_INITIALIZER;
	static item_tree typed = LWC_TREE_TMPL_INITIALIZER;

	assert(base.root == NULL);
	assert(typed.tree.root == NULL);
}

/* Neither set has bucket storage or entries. */
static void test_hashset_initializer(void) {
	static struct lwc_hashset base = LWC_HASHSET_INITIALIZER;
	static item_set typed = LWC_HASHSET_TMPL_INITIALIZER;

	assert(base.buckets == NULL);
	assert(base.bucket_count == 0);
	assert(base.count == 0);
	assert(typed.set.buckets == NULL);
	assert(typed.set.bucket_count == 0);
	assert(typed.set.count == 0);
}

/* The map has no buckets, entry storage or reusable slots. */
static void test_hashmap_initializer(void) {
	static item_map map = LWC_HASHMAP_TMPL_INITIALIZER;

	assert(map.set.buckets == NULL);
	assert(map.set.bucket_count == 0);
	assert(map.set.count == 0);
	assert(map.entries == NULL);
	assert(map.capacity == 0);
	assert(map.free_head == NULL);
}

/* Both red-black trees have a null root and zero nodes. */
static void test_rbtree_initializer(void) {
	static struct lwc_rbtree base = LWC_RBTREE_INITIALIZER;
	static item_rbtree typed = LWC_RBTREE_TMPL_INITIALIZER;

	assert(base.root == NULL);
	assert(base.count == 0);
	assert(typed.tree.root == NULL);
	assert(typed.tree.count == 0);
}

/* Both AVL trees have a null root and zero nodes. */
static void test_avltree_initializer(void) {
	static struct lwc_avltree base = LWC_AVLTREE_INITIALIZER;
	static item_avltree typed = LWC_AVLTREE_TMPL_INITIALIZER;

	assert(base.root == NULL);
	assert(base.count == 0);
	assert(typed.tree.root == NULL);
	assert(typed.tree.count == 0);
}

/* Neither heap has node storage, capacity or entries. */
static void test_heap_initializer(void) {
	static struct lwc_heap base = LWC_HEAP_INITIALIZER;
	static item_heap typed = LWC_HEAP_TMPL_INITIALIZER;

	assert(base.nodes == NULL);
	assert(base.capacity == 0);
	assert(base.count == 0);
	assert(typed.heap.nodes == NULL);
	assert(typed.heap.capacity == 0);
	assert(typed.heap.count == 0);
}

/* The queue starts at index zero without storage or entries. */
static void test_queue_initializer(void) {
	static int_queue queue = LWC_QUEUE_TMPL_INITIALIZER;

	assert(queue.items == NULL);
	assert(queue.capacity == 0);
	assert(queue.count == 0);
	assert(queue.head == 0);
}

/* The stack has no storage, capacity or entries. */
static void test_stack_initializer(void) {
	static int_stack stack = LWC_STACK_TMPL_INITIALIZER;

	assert(stack.items == NULL);
	assert(stack.capacity == 0);
	assert(stack.count == 0);
}

/* The ring buffer starts at index zero without storage or entries. */
static void test_ringbuffer_initializer(void) {
	static int_buffer buffer = LWC_RINGBUFFER_TMPL_INITIALIZER;

	assert(buffer.items == NULL);
	assert(buffer.capacity == 0);
	assert(buffer.count == 0);
	assert(buffer.head == 0);
}

/* The deque starts at index zero without storage or entries. */
static void test_deque_initializer(void) {
	static int_deque deque = LWC_DEQUE_TMPL_INITIALIZER;

	assert(deque.items == NULL);
	assert(deque.capacity == 0);
	assert(deque.count == 0);
	assert(deque.head == 0);
}

/* The array list has no storage, capacity or entries. */
static void test_arraylist_initializer(void) {
	static int_list list = LWC_ARRAYLIST_TMPL_INITIALIZER;

	assert(list.items == NULL);
	assert(list.capacity == 0);
	assert(list.count == 0);
}

/* The range set has no storage and both bounds are zero until initialization. */
static void test_rangeset_initializer(void) {
	static int_set set = LWC_RANGESET_TMPL_INITIALIZER;

	assert(set.items == NULL);
	assert(set.capacity == 0);
	assert(set.count == 0);
	assert(set.first == 0);
	assert(set.last == 0);
}

/* The bitmap starts with both words clear and its full capacity available. */
static void test_bitmap_initializer(void) {
	static flags bits = LWC_BITMAP_TMPL_INITIALIZER;

	assert(bits.words[0] == 0);
	assert(bits.words[1] == 0);
	assert(flags_get_count(&bits) == 0);
	assert(flags_get_capacity(&bits) == 33);
}

/* Neither pool has a free block linked to its head. */
static void test_mempool_initializer(void) {
	static struct lwc_mempool base = LWC_MEMPOOL_INITIALIZER;
	static int_pool typed = LWC_MEMPOOL_TMPL_INITIALIZER;

	assert(base.head == NULL);
	assert(typed.pool.head == NULL);
}

int main(void) {
	test_linkedlist_initializer();
	test_forwardlist_initializer();
	test_tree_initializer();
	test_hashset_initializer();
	test_hashmap_initializer();
	test_rbtree_initializer();
	test_avltree_initializer();
	test_heap_initializer();
	test_queue_initializer();
	test_stack_initializer();
	test_ringbuffer_initializer();
	test_deque_initializer();
	test_arraylist_initializer();
	test_rangeset_initializer();
	test_bitmap_initializer();
	test_mempool_initializer();
	return 0;
}
