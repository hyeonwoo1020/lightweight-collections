/**
 * @file
 * @brief Checks storage ownership and growth of dynamic collections.
 */
#include <lwc/allocator.h>
#include <lwc/arraylist.h>
#include <lwc/deque.h>
#include <lwc/heap.h>
#include <lwc/queue.h>
#include <lwc/rangeset.h>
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

#define LWC_TEMPLATE LWC_RANGESET_DYNAMIC(int_set, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_BITMAP_DYNAMIC(bit_set, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_RBTREE_DYNAMIC(rb_set, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RANGESET_AVLTREE_DYNAMIC(avl_set, int)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RINGBUFFER_DYNAMIC(int_buffer, int)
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

	success = int_buffer_init(&buffer, 2);
	assert(success);
	success = int_buffer_push(&buffer, 1);
	assert(success);
	success = int_buffer_push(&buffer, 2);
	assert(success);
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

	success = int_buffer_init(&buffer, 2);
	assert(success);
	success = int_buffer_push(&buffer, 1);
	assert(success);
	success = int_buffer_push(&buffer, 2);
	assert(success);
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

	success = int_buffer_init(&buffer, 3);
	assert(success);
	success = int_buffer_push(&buffer, 1);
	assert(success);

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

/* A full ring buffer [1] rejects 2 without allocating more space. */
static void test_ringbuffer_push_keeps_capacity(void) {
	int_buffer buffer;
	size_t before;
	bool success;

	success = int_buffer_init(&buffer, 1);
	assert(success);
	success = int_buffer_push(&buffer, 1);
	assert(success);
	before = requests;

	success = int_buffer_push(&buffer, 2);

	assert(!success);
	assert(requests == before);
	assert(buffer.capacity == 1);
	assert(buffer.items[0] == 1);
	int_buffer_fini(&buffer);
}

/* Force [1, 2] to [2, 3], grow, then append 4 without overwriting 2. */
static void test_ringbuffer_resize_after_overwrite(void) {
	int_buffer buffer;
	bool success;

	success = int_buffer_init(&buffer, 2);
	assert(success);
	success = int_buffer_push(&buffer, 1);
	assert(success);
	success = int_buffer_push(&buffer, 2);
	assert(success);
	success = int_buffer_push_force(&buffer, 3, NULL);
	assert(!success);

	success = int_buffer_resize(&buffer, 3);

	assert(success);
	success = int_buffer_push(&buffer, 4);
	assert(success);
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

/* Reversed bounds must fail before allocating an array. */
static void test_rangeset_rejects_reversed_bounds_before_allocation(void) {
	int_set set = LWC_RANGESET_TMPL_INITIALIZER;
	size_t before = requests;
	bool success;

	success = int_set_init(&set, 1, 2, 1);

	assert(!success);
	assert(requests == before);
	assert(set.items == NULL);
	assert(set.first == 0 && set.last == 0);
}

/* Size validation must use two endpoints per slot. */
static void test_rangeset_rejects_range_array_size_overflow(void) {
	int_set set = LWC_RANGESET_TMPL_INITIALIZER;
	size_t before = requests;
	bool success;

	success = int_set_init(&set, SIZE_MAX / sizeof(int_set_range) + 1, 1, 2);

	assert(!success);
	assert(requests == before);
	assert(set.items == NULL);
}

/* Adding [1, 2] before [4, 5] grows one slot to two and preserves the bounds. */
static void test_rangeset_grows_for_separate_range(void) {
	int_set set;
	bool success;

	success = int_set_init(&set, 1, 1, 5);
	assert(success);
	assert(last_size == sizeof(int_set_range));
	success = int_set_insert_range(&set, 4, 5);
	assert(success);

	success = int_set_insert_range(&set, 1, 2);

	assert(success);
	assert(last_size == 2 * sizeof(int_set_range));
	assert(set.capacity == 2);
	assert(set.first == 1 && set.last == 5);
	assert(set.items[0].first == 1 && set.items[0].last == 2);
	assert(set.items[1].first == 4 && set.items[1].last == 5);
	int_set_fini(&set);
}

/* Splitting [-2, 2] into [-2, -1] [1, 2] grows once. Rejoining needs no new slot. */
static void test_rangeset_grows_only_for_split(void) {
	int_set set;
	size_t before;
	bool success;

	success = int_set_init(&set, 1, -2, 2);
	assert(success);
	success = int_set_insert_range(&set, -2, 2);
	assert(success);
	before = requests;

	success = int_set_remove(&set, 0);

	assert(success);
	assert(requests == before + 1);
	assert(set.capacity == 2);
	assert(set.items[0].first == -2 && set.items[0].last == -1);
	assert(set.items[1].first == 1 && set.items[1].last == 2);

	success = int_set_insert(&set, 0);

	assert(success);
	assert(requests == before + 1);
	assert(int_set_is_complete(&set));
	int_set_fini(&set);
}

/* A failed split at 2 must leave the entire [1, 3] interval and its array intact. */
static void test_rangeset_failed_split_preserves_storage_and_bounds(void) {
	int_set set;
	int_set_range* items;
	bool success;

	success = int_set_init(&set, 1, 1, 3);
	assert(success);
	success = int_set_insert_range(&set, 1, 3);
	assert(success);
	items = set.items;

	fail_allocation = true;
	success = int_set_remove(&set, 2);
	fail_allocation = false;

	assert(!success);
	assert(set.items == items);
	assert(set.capacity == 1);
	assert(int_set_is_complete(&set));
	int_set_fini(&set);
}

/* Adding 1, 3 and 5 before [7] grows one slot to four in one allocation. */
static void test_rangeset_bitmap_grows_beyond_double_in_one_allocation(void) {
	int_set set;
	const uint32_t bitmap[] = { 0x15 };
	size_t before;
	bool success;

	success = int_set_init(&set, 1, 1, 7);
	assert(success);
	success = int_set_insert(&set, 7);
	assert(success);
	before = requests;

	success = int_set_insert_bitmap(&set, 1, bitmap, 5);

	assert(success);
	assert(requests == before + 1);
	assert(set.capacity == 4);
	assert(set.first == 1 && set.last == 7);
	assert(set.count == 4);
	assert(set.items[0].first == 1 && set.items[0].last == 1);
	assert(set.items[1].first == 3 && set.items[1].last == 3);
	assert(set.items[2].first == 5 && set.items[2].last == 5);
	assert(set.items[3].first == 7 && set.items[3].last == 7);
	int_set_fini(&set);
}

/* Adding 8 and 13 turns [10, 12] [14, 16] into [8] [10, 16] without growing. */
static void test_rangeset_bitmap_reuses_merged_slots_without_allocation(void) {
	int_set set;
	const uint32_t bitmap[] = { 0x21 };
	size_t before;
	bool success;

	success = int_set_init(&set, 2, 8, 16);
	assert(success);
	success = int_set_insert_range(&set, 10, 12);
	assert(success);
	success = int_set_insert_range(&set, 14, 16);
	assert(success);
	before = requests;

	success = int_set_insert_bitmap(&set, 8, bitmap, 6);

	assert(success);
	assert(requests == before);
	assert(set.count == 2);
	assert(set.items[0].first == 8 && set.items[0].last == 8);
	assert(set.items[1].first == 10 && set.items[1].last == 16);
	int_set_fini(&set);
}

/* Growth fails after [1] [3] merge into [1, 3]. The freed slot holds 5, leaving 7 out. */
static void test_rangeset_bitmap_failed_growth_uses_freed_slot(void) {
	int_set set;
	int_set_range* items;
	const uint32_t bitmap[] = { 0x29 };
	size_t before;
	bool success;

	success = int_set_init(&set, 2, 1, 7);
	assert(success);
	success = int_set_insert(&set, 1);
	assert(success);
	success = int_set_insert(&set, 3);
	assert(success);
	items = set.items;
	before = requests;

	fail_allocation = true;
	success = int_set_insert_bitmap(&set, 2, bitmap, 6);
	fail_allocation = false;

	assert(!success);
	assert(requests == before + 1);
	assert(last_size == 4 * sizeof(int_set_range));
	assert(set.items == items);
	assert(set.capacity == 2 && set.count == 2);
	assert(set.first == 1 && set.last == 7);
	assert(items[0].first == 1 && items[0].last == 3);
	assert(items[1].first == 5 && items[1].last == 5);
	assert(!int_set_contains(&set, 7));
	int_set_fini(&set);
}

/* Retry [1] [3] [5] after a partial insertion. Only the missing [5] needs a new slot. */
static void test_rangeset_bitmap_retry_completes_partial_insert(void) {
	int_set set;
	const uint32_t bitmap[] = { 0x15 };
	bool success;

	success = int_set_init(&set, 2, 1, 5);
	assert(success);
	fail_allocation = true;
	success = int_set_insert_bitmap(&set, 1, bitmap, 5);
	fail_allocation = false;
	assert(!success);
	assert(set.count == 2);
	assert(set.items[0].first == 1 && set.items[0].last == 1);
	assert(set.items[1].first == 3 && set.items[1].last == 3);

	success = int_set_insert_bitmap(&set, 1, bitmap, 5);

	assert(success);
	assert(set.count == 3);
	assert(set.items[0].first == 1 && set.items[0].last == 1);
	assert(set.items[1].first == 3 && set.items[1].last == 3);
	assert(set.items[2].first == 5 && set.items[2].last == 5);
	int_set_fini(&set);
}

/* Finalizing twice releases the range array once and resets both bounds. */
static void test_rangeset_fini_resets_bounds(void) {
	int_set set;
	size_t before = releases;
	bool success;

	success = int_set_init(&set, 1, 1, 3);
	assert(success);
	success = int_set_insert(&set, 1);
	assert(success);

	int_set_fini(&set);
	int_set_fini(&set);

	assert(releases == before + 1);
	assert(set.items == NULL);
	assert(set.capacity == 0 && set.count == 0);
	assert(set.first == 0 && set.last == 0);
}

/* The 33-bit domain needs one allocation for two words, even after clear. */
static void test_bitmap_rangeset_allocates_once(void) {
	bit_set set = LWC_RANGESET_TMPL_INITIALIZER;
	size_t before = requests;
	size_t freed = releases;
	bool success;

	success = bit_set_init(&set, -16, 16);
	assert(success);
	assert(last_size == 2 * sizeof(uint32_t));

	success = bit_set_insert_range(&set, -16, 16);
	assert(success);
	assert(bit_set_is_complete(&set));
	success = bit_set_remove(&set, 0);
	assert(success);
	assert(!bit_set_is_complete(&set));
	bit_set_clear(&set);
	assert(requests == before + 1);
	assert(releases == freed);

	bit_set_fini(&set);
	bit_set_fini(&set);
	assert(releases == freed + 1);
	assert(set.words == NULL && set.word_count == 0);
	assert(set.first == 0 && set.last == 0);
}

/* Reversed bounds and allocation failure must leave the bitmap uninitialized. */
static void test_bitmap_rangeset_rejects_invalid_bounds_and_failed_allocation(void) {
	bit_set set = LWC_RANGESET_TMPL_INITIALIZER;
	size_t before = requests;
	bool success;

	success = bit_set_init(&set, 2, 1);
	assert(!success);
	assert(requests == before);

	fail_allocation = true;
	success = bit_set_init(&set, 1, 2);
	fail_allocation = false;

	assert(!success);
	assert(requests == before + 1);
	assert(set.words == NULL);
	assert(set.first == 0 && set.last == 0);
}

/* [1, 1] [3, 3] -> [1, 3] frees one node. Trimming [1, 3] reuses the other. */
static void test_rb_rangeset_allocates_only_for_separate_nodes(void) {
	rb_set set = LWC_RANGESET_TMPL_INITIALIZER;
	size_t before = requests;
	size_t freed = releases;
	bool success;

	success = rb_set_init(&set, 3, 1);
	assert(!success);
	success = rb_set_init(&set, 1, 3);
	assert(success);
	assert(requests == before);
	success = rb_set_insert(&set, 1);
	assert(success);
	assert(last_size == sizeof(rb_set_node));
	success = rb_set_insert(&set, 3);
	assert(success);

	success = rb_set_insert(&set, 2);
	assert(success);
	assert(rb_set_is_complete(&set));
	assert(requests == before + 2);
	assert(releases == freed + 1);

	success = rb_set_remove(&set, 1);
	assert(success);
	assert(rb_set_contains_range(&set, 2, 3));
	assert(requests == before + 2);
	assert(releases == freed + 1);
	success = rb_set_remove_range(&set, 2, 3);
	assert(success);
	assert(releases == freed + 2);
	rb_set_fini(&set);
	assert(releases == freed + 2);
}

/* A failed split preserves [1, 5]. Retrying creates [1, 2] [4, 5] and 3 joins them again. */
static void test_avl_rangeset_split_failure_preserves_range(void) {
	avl_set set;
	size_t before = requests;
	size_t freed = releases;
	bool success;

	success = avl_set_init(&set, 1, 5);
	assert(success);
	success = avl_set_insert_range(&set, 1, 5);
	assert(success);

	fail_allocation = true;
	success = avl_set_remove(&set, 3);
	fail_allocation = false;

	assert(!success);
	assert(avl_set_is_complete(&set));
	assert(releases == freed);

	success = avl_set_remove(&set, 3);
	assert(success);
	assert(requests == before + 3);
	assert(last_size == sizeof(avl_set_node));
	assert(avl_set_contains_range(&set, 1, 2));
	assert(!avl_set_contains(&set, 3));
	assert(avl_set_contains_range(&set, 4, 5));

	success = avl_set_insert(&set, 3);
	assert(success);
	assert(avl_set_is_complete(&set));
	assert(releases == freed + 1);
	avl_set_fini(&set);
	avl_set_fini(&set);
	assert(releases == freed + 2);
	assert(set.tree.root == NULL && set.tree.count == 0);
	assert(set.first == 0 && set.last == 0);
}

/* A failed allocation at 1 still leaves [4, 6] merged. A retry adds [1, 1]. */
static void test_rb_rangeset_bitmap_keeps_merges_on_allocation_failure(void) {
	rb_set set;
	const uint32_t bits[] = { 0x11 };
	size_t freed = releases;
	bool success;

	success = rb_set_init(&set, 1, 6);
	assert(success);
	success = rb_set_insert(&set, 4);
	assert(success);
	success = rb_set_insert(&set, 6);
	assert(success);

	fail_allocation = true;
	success = rb_set_insert_bitmap(&set, 1, bits, 6);
	fail_allocation = false;

	assert(!success);
	assert(releases == freed + 1);
	assert(!rb_set_contains(&set, 1));
	assert(rb_set_contains_range(&set, 4, 6));

	success = rb_set_insert_bitmap(&set, 1, bits, 6);
	assert(success);
	assert(rb_set_contains(&set, 1));
	rb_set_fini(&set);
	assert(releases == freed + 3);
}

/* Clear [1, 1] [3, 3] [5, 5], then reuse the original bounds for [1, 5]. */
static void test_avl_rangeset_clear_releases_all_nodes_and_preserves_bounds(void) {
	avl_set set;
	const uint32_t bits[] = { 0x15 };
	size_t freed = releases;
	bool success;

	success = avl_set_init(&set, 1, 5);
	assert(success);
	success = avl_set_insert_bitmap(&set, 1, bits, 5);
	assert(success);

	avl_set_clear(&set);

	assert(releases == freed + 3);
	assert(!avl_set_intersects(&set, 1, 5));
	success = avl_set_insert_range(&set, 1, 5);
	assert(success);
	assert(avl_set_is_complete(&set));
	avl_set_fini(&set);
	assert(releases == freed + 4);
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
	test_rangeset_rejects_reversed_bounds_before_allocation();
	test_rangeset_rejects_range_array_size_overflow();
	test_rangeset_grows_for_separate_range();
	test_rangeset_grows_only_for_split();
	test_rangeset_failed_split_preserves_storage_and_bounds();
	test_rangeset_bitmap_grows_beyond_double_in_one_allocation();
	test_rangeset_bitmap_reuses_merged_slots_without_allocation();
	test_rangeset_bitmap_failed_growth_uses_freed_slot();
	test_rangeset_bitmap_retry_completes_partial_insert();
	test_rangeset_fini_resets_bounds();
	test_bitmap_rangeset_allocates_once();
	test_bitmap_rangeset_rejects_invalid_bounds_and_failed_allocation();
	test_rb_rangeset_allocates_only_for_separate_nodes();
	test_avl_rangeset_split_failure_preserves_range();
	test_rb_rangeset_bitmap_keeps_merges_on_allocation_failure();
	test_avl_rangeset_clear_releases_all_nodes_and_preserves_bounds();
	test_ringbuffer_shrinks_to_live_count();
	test_ringbuffer_shrinks_past_the_old_head();
	test_ringbuffer_push_keeps_capacity();
	test_ringbuffer_resize_after_overwrite();
	test_heap_growth_preserves_node_indices_and_order();
	test_heap_growth_failure_preserves_indices();

	success = lwc_set_allocator(&original);
	assert(success);
	return 0;
}
