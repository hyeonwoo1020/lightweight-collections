/**
 * @file
 * @brief Checks storage ownership and growth of dynamic collections.
 */
#include <lwc/allocator.h>
#include <lwc/arraylist.h>
#include <lwc/deque.h>
#include <lwc/heap.h>
#include <lwc/mempool.h>
#include <lwc/queue.h>
#include <lwc/ringbuffer.h>
#include <lwc/stack.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

struct job {
	int priority;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP_DYNAMIC(job_heap, struct job, node, LWC_KEY_INT_DESC(priority))
#include <lwc/template.h>

/* Generating a dynamic heap must leave no storage selectors for the next type. */
#if defined(LWC_DYNAMIC) || defined(LWC_TMPL_DYNAMIC) || defined(LWC_TMPL_HEAP)
#error "Storage helpers leaked from the dynamic heap template"
#endif

#define LWC_TEMPLATE LWC_HEAP(fixed_heap, struct job, node, LWC_KEY_INT(priority))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_QUEUE_DYNAMIC(int_queue, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_QUEUE(fixed_queue, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_STACK_DYNAMIC(int_stack, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_DEQUE_DYNAMIC(int_deque, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_ARRAYLIST_DYNAMIC(pointer_list, const int*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RINGBUFFER_DYNAMIC(int_buffer, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_MEMPOOL_DYNAMIC(sample_pool, long double)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_MEMPOOL_DYNAMIC(flag_pool, unsigned char)
#include <lwc/template.h>

static size_t requests;
static size_t last_size;
static size_t releases;
static bool fail_allocation;

static void* allocate(size_t size) {
	requests++;
	last_size = size;
	if(fail_allocation)
		return NULL;

	return malloc(size);
}

static void deallocate(void* ptr) {
	assert(ptr != NULL);
	releases++;
	free(ptr);
}

/* Generating fixed types after dynamic ones must keep the original layouts and initializers. */
static void test_fixed_types_keep_caller_storage(void) {
	fixed_queue queue;
	fixed_heap heap;
	int items[2];
	struct lwc_heap_node* nodes[1];
	size_t before = requests;
	bool initialized;

	initialized = fixed_queue_init(&queue, items, 2);
	assert(initialized);
	initialized = fixed_heap_init(&heap, nodes, 1);

	assert(initialized);
	assert(requests == before);
	assert(queue.items == items);
	assert(heap.heap.nodes == nodes);
	assert(sizeof(queue) == sizeof(int_queue));
	assert(sizeof(heap) == sizeof(job_heap));
}

/* Two usable slots require exactly one allocation for two integers. */
static void test_init_allocates_requested_slots(void) {
	int_queue queue;
	size_t before = requests;
	bool initialized;

	initialized = int_queue_init(&queue, 2);

	assert(initialized);
	assert(requests == before + 1);
	assert(last_size == 2 * sizeof(int));
	assert(queue.items != NULL);
	assert(int_queue_get_capacity(&queue) == 2);
	assert(int_queue_is_empty(&queue));
	assert(queue.head == 0);
	int_queue_fini(&queue);
}

/* Reject zero slots without consulting the allocator. */
static void test_init_rejects_zero_capacity(void) {
	int_queue queue = LWC_QUEUE_TMPL_INITIALIZER;
	size_t before = requests;
	bool initialized;

	initialized = int_queue_init(&queue, 0);

	assert(!initialized);
	assert(requests == before);
	assert(queue.items == NULL);
	assert(queue.capacity == 0);
}

/* Reject a byte count larger than SIZE_MAX before multiplying the slot count. */
static void test_init_rejects_size_overflow(void) {
	int_queue queue = LWC_QUEUE_TMPL_INITIALIZER;
	size_t before = requests;
	bool initialized;

	initialized = int_queue_init(&queue, SIZE_MAX / sizeof(int) + 1);

	assert(!initialized);
	assert(requests == before);
	assert(queue.items == NULL);
}

/* A failed allocation must preserve the zero initializer. */
static void test_init_preserves_state_on_allocation_failure(void) {
	int_queue queue = LWC_QUEUE_TMPL_INITIALIZER;
	bool initialized;

	fail_allocation = true;
	initialized = int_queue_init(&queue, 2);
	fail_allocation = false;

	assert(!initialized);
	assert(queue.items == NULL);
	assert(queue.capacity == 0);
	assert(queue.count == 0);
	assert(queue.head == 0);
}

/* Pushing 2 into [1] grows the queue to [1, 2]. */
static void test_push_doubles_a_full_queue(void) {
	int_queue queue;
	size_t before;
	bool success;

	success = int_queue_init(&queue, 1);
	assert(success);
	success = int_queue_push(&queue, 1);
	assert(success);
	before = requests;

	success = int_queue_push(&queue, 2);

	assert(success);
	assert(requests == before + 1);
	assert(queue.capacity == 2);
	assert(queue.items[0] == 1);
	assert(queue.items[1] == 2);
	int_queue_fini(&queue);
}

/* Clearing [1] leaves [] in the same array, ready to accept 2. */
static void test_clear_keeps_storage(void) {
	int_queue queue;
	int* items;
	size_t before = releases;
	bool success;

	success = int_queue_init(&queue, 1);
	assert(success);
	success = int_queue_push(&queue, 1);
	assert(success);
	items = queue.items;

	int_queue_clear(&queue);

	assert(releases == before);
	assert(queue.items == items);
	assert(int_queue_is_empty(&queue));
	success = int_queue_push(&queue, 2);
	assert(success);
	assert(items[0] == 2);
	int_queue_fini(&queue);
}

/* A zero-initialized collection has no owned array to resize. */
static void test_resize_requires_initialized_storage(void) {
	int_buffer buffer = LWC_RINGBUFFER_TMPL_INITIALIZER;
	size_t before = requests;
	bool resized;

	resized = int_buffer_resize(&buffer, 2);

	assert(!resized);
	assert(requests == before);
	assert(buffer.items == NULL);
}

/* Even an empty collection must keep at least one slot. */
static void test_resize_rejects_zero_capacity_when_empty(void) {
	int_buffer buffer;
	int* items;
	bool success;

	success = int_buffer_init(&buffer, 1);
	assert(success);
	items = buffer.items;

	success = int_buffer_resize(&buffer, 0);

	assert(!success);
	assert(buffer.items == items);
	assert(buffer.capacity == 1);
	int_buffer_fini(&buffer);
}

/* Shrinking [1, 2] to one slot would discard a live element. */
static void test_resize_rejects_capacity_below_count(void) {
	int_buffer buffer;
	size_t before;
	bool success;
	bool overwritten;

	success = int_buffer_init(&buffer, 2);
	assert(success);
	overwritten = int_buffer_push(&buffer, 1, NULL);
	assert(!overwritten);
	overwritten = int_buffer_push(&buffer, 2, NULL);
	assert(!overwritten);
	before = requests;

	success = int_buffer_resize(&buffer, 1);

	assert(!success);
	assert(requests == before);
	assert(buffer.capacity == 2);
	assert(buffer.count == 2);
	assert(buffer.items[0] == 1);
	assert(buffer.items[1] == 2);
	int_buffer_fini(&buffer);
}

/* Keeping the same capacity preserves the allocation and every slot address. */
static void test_resize_equal_capacity_skips_allocation(void) {
	int_buffer buffer;
	int* items;
	size_t before;
	bool success;

	success = int_buffer_init(&buffer, 2);
	assert(success);
	items = buffer.items;
	before = requests;

	success = int_buffer_resize(&buffer, 2);

	assert(success);
	assert(requests == before);
	assert(buffer.items == items);
	int_buffer_fini(&buffer);
}

/* Allocation failure leaves [2] in the second slot and keeps the original array. */
static void test_resize_failure_preserves_old_array_and_head(void) {
	int_buffer buffer;
	int* items;
	size_t before = releases;
	bool success;
	bool overwritten;

	success = int_buffer_init(&buffer, 2);
	assert(success);
	overwritten = int_buffer_push(&buffer, 1, NULL);
	assert(!overwritten);
	overwritten = int_buffer_push(&buffer, 2, NULL);
	assert(!overwritten);
	success = int_buffer_pop(&buffer, NULL);
	assert(success);
	items = buffer.items;

	fail_allocation = true;
	success = int_buffer_resize(&buffer, 3);
	fail_allocation = false;

	assert(!success);
	assert(releases == before);
	assert(buffer.items == items);
	assert(buffer.capacity == 2);
	assert(buffer.count == 1);
	assert(buffer.head == 1);
	assert(buffer.items[1] == 2);
	int_buffer_fini(&buffer);
}

/* Pushing 4 into the wrapped slots [3, 2] gives [2, 3, 4, _]. */
static void test_push_grows_wrapped_queue_in_fifo_order(void) {
	int_queue queue;
	size_t before = releases;
	int value;
	bool success;

	success = int_queue_init(&queue, 2);
	assert(success);
	success = int_queue_push(&queue, 1);
	assert(success);
	success = int_queue_push(&queue, 2);
	assert(success);
	success = int_queue_pop(&queue, NULL);
	assert(success);
	success = int_queue_push(&queue, 3);
	assert(success);

	success = int_queue_push(&queue, 4);

	assert(success);
	assert(last_size == 4 * sizeof(int));
	assert(releases == before + 1);
	assert(queue.capacity == 4);
	assert(queue.count == 3);
	assert(queue.head == 0);
	success = int_queue_pop(&queue, &value);
	assert(success);
	assert(value == 2);
	success = int_queue_pop(&queue, &value);
	assert(success);
	assert(value == 3);
	success = int_queue_pop(&queue, &value);
	assert(success);
	assert(value == 4);
	assert(queue.capacity == 4);
	int_queue_fini(&queue);
}

/* Finalizing [2] resets even the nonzero head and releases the array just once. */
static void test_fini_resets_state_and_allows_repeated_calls(void) {
	int_queue queue;
	size_t before = releases;
	bool success;

	success = int_queue_init(&queue, 2);
	assert(success);
	success = int_queue_push(&queue, 1);
	assert(success);
	success = int_queue_push(&queue, 2);
	assert(success);
	success = int_queue_pop(&queue, NULL);
	assert(success);

	int_queue_fini(&queue);
	int_queue_fini(&queue);

	assert(releases == before + 1);
	assert(queue.items == NULL);
	assert(queue.capacity == 0);
	assert(queue.count == 0);
	assert(queue.head == 0);
}

/* Failed growth keeps the wrapped queue [2, 3] available for a retry. */
static void test_failed_push_preserves_wrapped_queue(void) {
	int_queue queue;
	int* items;
	size_t before = releases;
	bool success;

	success = int_queue_init(&queue, 2);
	assert(success);
	success = int_queue_push(&queue, 1);
	assert(success);
	success = int_queue_push(&queue, 2);
	assert(success);
	success = int_queue_pop(&queue, NULL);
	assert(success);
	success = int_queue_push(&queue, 3);
	assert(success);
	items = queue.items;

	fail_allocation = true;
	success = int_queue_push(&queue, 4);
	fail_allocation = false;

	assert(!success);
	assert(releases == before);
	assert(queue.items == items);
	assert(queue.capacity == 2);
	assert(queue.count == 2);
	assert(queue.head == 1);
	assert(items[0] == 3);
	assert(items[1] == 2);
	int_queue_fini(&queue);
}

/* Simulate a full array whose slot count cannot double, without accessing storage. */
static void test_push_rejects_capacity_overflow_before_allocation(void) {
	int_stack stack = { .capacity = SIZE_MAX / 2 + 1, .count = SIZE_MAX / 2 + 1 };
	size_t before = requests;
	bool pushed;

	pushed = int_stack_push(&stack, 2);

	assert(!pushed);
	assert(requests == before);
	assert(stack.count == SIZE_MAX / 2 + 1);
	assert(stack.capacity == stack.count);
}

/* Grow [1] to [1, 2] and pop 2 before 1 without shrinking. */
static void test_stack_grows_in_lifo_order(void) {
	int_stack stack;
	int value;
	bool success;

	success = int_stack_init(&stack, 1);
	assert(success);
	success = int_stack_push(&stack, 1);
	assert(success);
	assert(int_stack_is_full(&stack));

	success = int_stack_push(&stack, 2);

	assert(success);
	assert(int_stack_get_capacity(&stack) == 2);
	success = int_stack_pop(&stack, &value);
	assert(success);
	assert(value == 2);
	success = int_stack_pop(&stack, &value);
	assert(success);
	assert(value == 1);
	assert(int_stack_get_capacity(&stack) == 2);
	int_stack_fini(&stack);
}

/* Prepend 0 to a full [1, 2] to obtain [0, 1, 2] in four slots. */
static void test_deque_grows_at_front(void) {
	int_deque deque;
	bool success;

	success = int_deque_init(&deque, 2);
	assert(success);
	success = int_deque_push_last(&deque, 2);
	assert(success);
	success = int_deque_push_first(&deque, 1);
	assert(success);

	success = int_deque_push_first(&deque, 0);

	assert(success);
	assert(deque.capacity == 4);
	assert(deque.count == 3);
	assert(deque.head == 3);
	assert(deque.items[3] == 0);
	assert(deque.items[0] == 1);
	assert(deque.items[1] == 2);
	int_deque_fini(&deque);
}

/* Append 3 to the wrapped slots [2, 1] to obtain [1, 2, 3, _]. */
static void test_deque_grows_at_back(void) {
	int_deque deque;
	bool success;

	success = int_deque_init(&deque, 2);
	assert(success);
	success = int_deque_push_last(&deque, 2);
	assert(success);
	success = int_deque_push_first(&deque, 1);
	assert(success);

	success = int_deque_push_last(&deque, 3);

	assert(success);
	assert(deque.capacity == 4);
	assert(deque.head == 0);
	assert(deque.items[0] == 1);
	assert(deque.items[1] == 2);
	assert(deque.items[2] == 3);
	int_deque_fini(&deque);
}

/* Failed prepending to [1] must not move the head or replace the first item. */
static void test_deque_front_growth_failure_preserves_head(void) {
	int_deque deque;
	bool success;

	success = int_deque_init(&deque, 1);
	assert(success);
	success = int_deque_push_last(&deque, 1);
	assert(success);

	fail_allocation = true;
	success = int_deque_push_first(&deque, 0);
	fail_allocation = false;

	assert(!success);
	assert(deque.head == 0);
	assert(deque.count == 1);
	assert(deque.capacity == 1);
	assert(deque.items[0] == 1);
	int_deque_fini(&deque);
}

/* Failed appending to [1] must leave its only slot unchanged. */
static void test_deque_back_growth_failure_preserves_entries(void) {
	int_deque deque;
	bool success;

	success = int_deque_init(&deque, 1);
	assert(success);
	success = int_deque_push_first(&deque, 1);
	assert(success);

	fail_allocation = true;
	success = int_deque_push_last(&deque, 2);
	fail_allocation = false;

	assert(!success);
	assert(deque.count == 1);
	assert(deque.capacity == 1);
	assert(deque.items[0] == 1);
	int_deque_fini(&deque);
}

/* Grow [1] to [1, NULL] and preserve the caller's pointer. */
static void test_arraylist_preserves_pointer_values(void) {
	pointer_list list;
	const int one = 1;
	bool success;

	success = pointer_list_init(&list, 1);
	assert(success);
	success = pointer_list_add_last(&list, &one);
	assert(success);

	success = pointer_list_add_last(&list, NULL);

	assert(success);
	assert(list.capacity == 2);
	assert(list.items[0] == &one);
	assert(list.items[1] == NULL);
	pointer_list_fini(&list);
}

/* Grow [1, 3] before shifting the last entry to obtain [1, 2, 3]. */
static void test_arraylist_grows_before_inserting_in_middle(void) {
	pointer_list list;
	const int one = 1;
	const int two = 2;
	const int three = 3;
	bool success;

	success = pointer_list_init(&list, 1);
	assert(success);
	success = pointer_list_add_first(&list, &three);
	assert(success);
	success = pointer_list_add_first(&list, &one);
	assert(success);

	success = pointer_list_insert_at(&list, 1, &two);

	assert(success);
	assert(list.capacity == 4);
	assert(list.count == 3);
	assert(list.items[0] == &one);
	assert(list.items[1] == &two);
	assert(list.items[2] == &three);
	pointer_list_fini(&list);
}

/* Index 2 is invalid for [NULL] and must not trigger growth. */
static void test_arraylist_invalid_insertion_does_not_grow(void) {
	pointer_list list;
	size_t before;
	bool success;

	success = pointer_list_init(&list, 1);
	assert(success);
	success = pointer_list_add_last(&list, NULL);
	assert(success);
	before = requests;

	success = pointer_list_insert_at(&list, 2, NULL);

	assert(!success);
	assert(requests == before);
	assert(list.capacity == 1);
	pointer_list_fini(&list);
}

/* Failure to grow [1, 3] must precede any shift for insertion of 2. */
static void test_arraylist_growth_failure_does_not_shift_entries(void) {
	pointer_list list;
	const int one = 1;
	const int two = 2;
	const int three = 3;
	bool success;

	success = pointer_list_init(&list, 2);
	assert(success);
	success = pointer_list_add_last(&list, &one);
	assert(success);
	success = pointer_list_add_last(&list, &three);
	assert(success);

	fail_allocation = true;
	success = pointer_list_insert_at(&list, 1, &two);
	fail_allocation = false;

	assert(!success);
	assert(list.count == 2);
	assert(list.capacity == 2);
	assert(list.items[0] == &one);
	assert(list.items[1] == &three);
	pointer_list_fini(&list);
}

/* Explicitly shrink [1, _, _] to [1] while the buffer is only partially occupied. */
static void test_ringbuffer_shrinks_to_live_count(void) {
	int_buffer buffer;
	bool success;
	bool overwritten;

	success = int_buffer_init(&buffer, 3);
	assert(success);
	overwritten = int_buffer_push(&buffer, 1, NULL);
	assert(!overwritten);

	success = int_buffer_resize(&buffer, 1);

	assert(success);
	assert(buffer.capacity == 1);
	assert(buffer.count == 1);
	assert(buffer.items[0] == 1);
	int_buffer_fini(&buffer);
}

/* Shrinking physical slots [2, _, _, 1] to [1, 2] moves the head from 3 to 0. */
static void test_ringbuffer_shrinks_past_the_old_head(void) {
	int_buffer buffer;
	bool success;

	success = int_buffer_init(&buffer, 4);
	assert(success);
	buffer.items[3] = 1;
	buffer.items[0] = 2;
	buffer.head = 3;
	buffer.count = 2;

	success = int_buffer_resize(&buffer, 2);

	assert(success);
	assert(buffer.head == 0);
	assert(int_buffer_is_full(&buffer));
	assert(buffer.items[0] == 1);
	assert(buffer.items[1] == 2);
	int_buffer_fini(&buffer);
}

/* Pushing 2 replaces [1] with [2] without allocating more space. */
static void test_ringbuffer_push_keeps_capacity(void) {
	int_buffer buffer;
	int evicted = 0;
	size_t before;
	bool success;
	bool overwritten;

	success = int_buffer_init(&buffer, 1);
	assert(success);
	overwritten = int_buffer_push(&buffer, 1, NULL);
	assert(!overwritten);
	before = requests;

	overwritten = int_buffer_push(&buffer, 2, &evicted);

	assert(overwritten);
	assert(evicted == 1);
	assert(requests == before);
	assert(buffer.capacity == 1);
	assert(buffer.count == 1);
	assert(buffer.items[0] == 2);
	int_buffer_fini(&buffer);
}

/* Push 3 into [1, 2] to get [2, 3], grow, then append 4 without overwriting 2. */
static void test_ringbuffer_resize_after_overwrite(void) {
	int_buffer buffer;
	bool success;
	bool overwritten;

	success = int_buffer_init(&buffer, 2);
	assert(success);
	overwritten = int_buffer_push(&buffer, 1, NULL);
	assert(!overwritten);
	overwritten = int_buffer_push(&buffer, 2, NULL);
	assert(!overwritten);
	overwritten = int_buffer_push(&buffer, 3, NULL);
	assert(overwritten);

	success = int_buffer_resize(&buffer, 3);

	assert(success);
	overwritten = int_buffer_push(&buffer, 4, NULL);
	assert(!overwritten);
	assert(buffer.items[0] == 2);
	assert(buffer.items[1] == 3);
	assert(buffer.items[2] == 4);
	int_buffer_fini(&buffer);
}

/* Grow the max-heap [2, 1] to [2, 1, 0, _] without moving jobs or changing their indices. */
static void test_heap_growth_preserves_node_indices_and_order(void) {
	job_heap heap = LWC_HEAP_TMPL_INITIALIZER;
	struct job lowest = { .priority = 0 };
	struct job low = { .priority = 1 };
	struct job high = { .priority = 2 };
	struct job* top;
	bool success;

	success = job_heap_init(&heap, 2);
	assert(success);
	assert(last_size == 2 * sizeof(struct lwc_heap_node*));
	success = job_heap_insert(&heap, &low);
	assert(success);
	success = job_heap_insert(&heap, &high);
	assert(success);

	success = job_heap_insert(&heap, &lowest);

	assert(success);
	assert(job_heap_get_count(&heap) == 3);
	assert(job_heap_get_capacity(&heap) == 4);
	assert(lowest.node.index == 2);
	assert(high.node.index == 0);
	assert(low.node.index == 1);
	top = job_heap_pop(&heap);
	assert(top == &high);
	assert(job_heap_get_top(&heap) == &low);
	assert(low.node.index == 0);
	job_heap_fini(&heap);
	assert(heap.heap.nodes == NULL);
	assert(heap.heap.capacity == 0);
	assert(heap.heap.count == 0);
}

/* Failed growth leaves the original root linked and the higher-priority job untouched. */
static void test_heap_growth_failure_preserves_indices(void) {
	job_heap heap;
	struct job low = { .priority = 1 };
	struct job high = { .priority = 2, .node = { SIZE_MAX } };
	bool success;

	success = job_heap_init(&heap, 1);
	assert(success);
	success = job_heap_insert(&heap, &low);
	assert(success);

	fail_allocation = true;
	success = job_heap_insert(&heap, &high);
	fail_allocation = false;

	assert(!success);
	assert(job_heap_get_top(&heap) == &low);
	assert(job_heap_get_capacity(&heap) == 1);
	assert(job_heap_get_count(&heap) == 1);
	assert(low.node.index == 0);
	assert(high.node.index == SIZE_MAX);
	job_heap_fini(&heap);
}

/* Two aligned blocks and the trailing chunk link share one allocation. */
static void test_pool_init_allocates_one_chunk(void) {
	sample_pool pool;
	size_t before = requests;
	bool initialized;

	initialized = sample_pool_init(&pool, 2);

	assert(initialized);
	assert(requests == before + 1);
	assert(last_size == 2 * sizeof(sample_pool_block) + sizeof(pool.chunks));
	assert(sample_pool_get_capacity(&pool) == 2);
	assert(!sample_pool_is_empty(&pool));
	sample_pool_fini(&pool);
}

/* A zero-sized chunk cannot supply a block, even on the first allocation. */
static void test_pool_init_rejects_zero_blocks(void) {
	sample_pool pool = LWC_MEMPOOL_TMPL_INITIALIZER;
	size_t before = requests;
	bool initialized;

	initialized = sample_pool_init(&pool, 0);

	assert(!initialized);
	assert(requests == before);
	assert(sample_pool_get_capacity(&pool) == 0);
}

/* The block array alone fits in size_t but adding the chunk link would overflow. */
static void test_pool_init_checks_chunk_link_size(void) {
	flag_pool pool = LWC_MEMPOOL_TMPL_INITIALIZER;
	size_t before = requests;
	bool initialized;

	initialized = flag_pool_init(&pool, SIZE_MAX / sizeof(flag_pool_block));

	assert(!initialized);
	assert(requests == before);
	assert(pool.chunks == NULL);
}

/* A failed first allocation must leave the zero-initialized pool untouched. */
static void test_pool_init_preserves_state_on_failure(void) {
	sample_pool pool = LWC_MEMPOOL_TMPL_INITIALIZER;
	bool initialized;

	fail_allocation = true;
	initialized = sample_pool_init(&pool, 2);
	fail_allocation = false;

	assert(!initialized);
	assert(pool.pool.head == NULL);
	assert(pool.chunks == NULL);
	assert(pool.blocks_per_chunk == 0);
	assert(sample_pool_get_capacity(&pool) == 0);
}

/* Growing from [A B] to [A B][C D][E _] keeps every earlier address and value live. */
static void test_pool_growth_adds_equal_chunks_without_moving_items(void) {
	sample_pool pool;
	long double* a;
	long double* b;
	long double* c;
	long double* d;
	long double* e;
	size_t before = requests;
	size_t freed = releases;
	bool initialized;

	initialized = sample_pool_init(&pool, 2);
	assert(initialized);
	a = sample_pool_alloc(&pool);
	b = sample_pool_alloc(&pool);
	assert(a != NULL && b != NULL);
	*a = 1.5L;
	*b = 2.5L;
	assert(sample_pool_is_empty(&pool));
	assert(requests == before + 1);

	c = sample_pool_alloc(&pool);
	d = sample_pool_alloc(&pool);
	assert(c != NULL && d != NULL);
	*c = 3.5L;
	*d = 4.5L;
	assert(sample_pool_get_capacity(&pool) == 4);
	assert(sample_pool_is_empty(&pool));

	e = sample_pool_alloc(&pool);

	assert(e != NULL);
	*e = 5.5L;
	assert(requests == before + 3);
	assert(releases == freed);
	assert(sample_pool_get_capacity(&pool) == 6);
	assert(!sample_pool_is_empty(&pool));
	assert(*a == 1.5L && *b == 2.5L);
	assert(*c == 3.5L && *d == 4.5L);
	sample_pool_fini(&pool);
}

/* Returning C then A from [A B][C _] makes the free list A -> C -> D. */
static void test_pool_free_reuses_blocks_across_chunks_before_growing(void) {
	flag_pool pool;
	unsigned char* a;
	unsigned char* b;
	unsigned char* c;
	unsigned char* item;
	size_t before;
	size_t freed = releases;
	bool initialized;

	initialized = flag_pool_init(&pool, 2);
	assert(initialized);
	a = flag_pool_alloc(&pool);
	b = flag_pool_alloc(&pool);
	c = flag_pool_alloc(&pool);
	assert(a != NULL && b != NULL && c != NULL);
	*b = 7;
	before = requests;

	flag_pool_free(&pool, c);
	flag_pool_free(&pool, a);
	flag_pool_free(&pool, NULL);

	item = flag_pool_alloc(&pool);
	assert(item == a);
	item = flag_pool_alloc(&pool);
	assert(item == c);
	item = flag_pool_alloc(&pool);
	assert(item != NULL && item != a && item != b && item != c);
	assert(*b == 7);
	assert(flag_pool_is_empty(&pool));
	assert(flag_pool_get_capacity(&pool) == 4);
	assert(requests == before);
	assert(releases == freed);
	flag_pool_fini(&pool);
}

/* A failed transition from [A] to [A][B] leaves A usable and allows a retry. */
static void test_pool_growth_failure_keeps_live_items_and_allows_retry(void) {
	sample_pool pool;
	long double* first;
	long double* second;
	bool initialized;

	initialized = sample_pool_init(&pool, 1);
	assert(initialized);
	first = sample_pool_alloc(&pool);
	assert(first != NULL);
	*first = 7.5L;

	fail_allocation = true;
	second = sample_pool_alloc(&pool);
	fail_allocation = false;

	assert(second == NULL);
	assert(sample_pool_is_empty(&pool));
	assert(sample_pool_get_capacity(&pool) == 1);
	assert(*first == 7.5L);
	second = sample_pool_alloc(&pool);
	assert(second != NULL && second != first);
	assert(sample_pool_get_capacity(&pool) == 2);
	assert(*first == 7.5L);
	sample_pool_free(&pool, first);
	sample_pool_fini(&pool);
}

/* Simulate an empty pool whose next two blocks would wrap the total capacity. */
static void test_pool_capacity_overflow_skips_allocation(void) {
	flag_pool pool = LWC_MEMPOOL_TMPL_INITIALIZER;
	size_t before = requests;
	unsigned char* item;

	pool.blocks_per_chunk = 2;
	pool.capacity = SIZE_MAX - 1;

	item = flag_pool_alloc(&pool);

	assert(item == NULL);
	assert(requests == before);
	assert(flag_pool_get_capacity(&pool) == SIZE_MAX - 1);
}

/* Release both [A] and [B] exactly once, even with A still live and B returned. */
static void test_pool_fini_releases_all_chunks_and_resets_the_pool(void) {
	flag_pool pool;
	unsigned char* a;
	unsigned char* b;
	size_t freed = releases;
	bool initialized;

	initialized = flag_pool_init(&pool, 1);
	assert(initialized);
	a = flag_pool_alloc(&pool);
	b = flag_pool_alloc(&pool);
	assert(a != NULL && b != NULL);
	flag_pool_free(&pool, b);
	assert(releases == freed);

	flag_pool_fini(&pool);
	flag_pool_fini(&pool);

	assert(releases == freed + 2);
	assert(pool.chunks == NULL);
	assert(pool.pool.head == NULL);
	assert(pool.blocks_per_chunk == 0);
	assert(flag_pool_get_capacity(&pool) == 0);
	a = flag_pool_alloc(&pool);
	assert(a == NULL);
}

int main(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_allocator custom = { allocate, deallocate };
	bool success;

	success = lwc_set_allocator(&custom);
	assert(success);

	test_fixed_types_keep_caller_storage();
	test_init_allocates_requested_slots();
	test_init_rejects_zero_capacity();
	test_init_rejects_size_overflow();
	test_init_preserves_state_on_allocation_failure();
	test_push_doubles_a_full_queue();
	test_clear_keeps_storage();
	test_resize_requires_initialized_storage();
	test_resize_rejects_zero_capacity_when_empty();
	test_resize_rejects_capacity_below_count();
	test_resize_equal_capacity_skips_allocation();
	test_resize_failure_preserves_old_array_and_head();
	test_push_grows_wrapped_queue_in_fifo_order();
	test_fini_resets_state_and_allows_repeated_calls();
	test_failed_push_preserves_wrapped_queue();
	test_push_rejects_capacity_overflow_before_allocation();
	test_stack_grows_in_lifo_order();
	test_deque_grows_at_front();
	test_deque_grows_at_back();
	test_deque_front_growth_failure_preserves_head();
	test_deque_back_growth_failure_preserves_entries();
	test_arraylist_preserves_pointer_values();
	test_arraylist_grows_before_inserting_in_middle();
	test_arraylist_invalid_insertion_does_not_grow();
	test_arraylist_growth_failure_does_not_shift_entries();
	test_ringbuffer_shrinks_to_live_count();
	test_ringbuffer_shrinks_past_the_old_head();
	test_ringbuffer_push_keeps_capacity();
	test_ringbuffer_resize_after_overwrite();
	test_heap_growth_preserves_node_indices_and_order();
	test_heap_growth_failure_preserves_indices();
	test_pool_init_allocates_one_chunk();
	test_pool_init_rejects_zero_blocks();
	test_pool_init_checks_chunk_link_size();
	test_pool_init_preserves_state_on_failure();
	test_pool_growth_adds_equal_chunks_without_moving_items();
	test_pool_free_reuses_blocks_across_chunks_before_growing();
	test_pool_growth_failure_keeps_live_items_and_allows_retry();
	test_pool_capacity_overflow_skips_allocation();
	test_pool_fini_releases_all_chunks_and_resets_the_pool();

	success = lwc_set_allocator(&original);
	assert(success);
	return 0;
}
