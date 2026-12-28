/**
 * @file
 * @brief Checks storage ownership and explicit resizing of dynamic collections.
 */
#include <lwc/allocator.h>
#include <lwc/arraylist.h>
#include <lwc/deque.h>
#include <lwc/heap.h>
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

/* A full [1] rejects 2 without allocating a second slot. */
static void test_push_never_grows_a_full_queue(void) {
	int_queue queue;
	size_t before;
	bool success;

	success = int_queue_init(&queue, 1);
	assert(success);
	success = int_queue_push(&queue, 1);
	assert(success);
	before = requests;

	success = int_queue_push(&queue, 2);

	assert(!success);
	assert(requests == before);
	assert(queue.capacity == 1);
	assert(queue.items[0] == 1);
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
	int_queue queue = LWC_QUEUE_TMPL_INITIALIZER;
	size_t before = requests;
	bool resized;

	resized = int_queue_resize(&queue, 2);

	assert(!resized);
	assert(requests == before);
	assert(queue.items == NULL);
}

/* Even an empty collection must keep at least one slot. */
static void test_resize_rejects_zero_capacity_when_empty(void) {
	int_queue queue;
	int* items;
	bool success;

	success = int_queue_init(&queue, 1);
	assert(success);
	items = queue.items;

	success = int_queue_resize(&queue, 0);

	assert(!success);
	assert(queue.items == items);
	assert(queue.capacity == 1);
	int_queue_fini(&queue);
}

/* Shrinking [1, 2] to one slot would discard a live element. */
static void test_resize_rejects_capacity_below_count(void) {
	int_queue queue;
	size_t before;
	bool success;

	success = int_queue_init(&queue, 2);
	assert(success);
	success = int_queue_push(&queue, 1);
	assert(success);
	success = int_queue_push(&queue, 2);
	assert(success);
	before = requests;

	success = int_queue_resize(&queue, 1);

	assert(!success);
	assert(requests == before);
	assert(queue.capacity == 2);
	assert(queue.count == 2);
	assert(queue.items[0] == 1);
	assert(queue.items[1] == 2);
	int_queue_fini(&queue);
}

/* Keeping the same capacity preserves the allocation and every slot address. */
static void test_resize_equal_capacity_skips_allocation(void) {
	int_queue queue;
	int* items;
	size_t before;
	bool success;

	success = int_queue_init(&queue, 2);
	assert(success);
	items = queue.items;
	before = requests;

	success = int_queue_resize(&queue, 2);

	assert(success);
	assert(requests == before);
	assert(queue.items == items);
	int_queue_fini(&queue);
}

/* Allocation failure leaves [2] in the second slot and keeps the original array. */
static void test_resize_failure_preserves_old_array_and_head(void) {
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
	items = queue.items;

	fail_allocation = true;
	success = int_queue_resize(&queue, 3);
	fail_allocation = false;

	assert(!success);
	assert(releases == before);
	assert(queue.items == items);
	assert(queue.capacity == 2);
	assert(queue.count == 1);
	assert(queue.head == 1);
	assert(queue.items[1] == 2);
	int_queue_fini(&queue);
}

/* The wrapped slots [3, 2] represent [2, 3]. Growing gives [2, 3, _]. */
static void test_resize_grows_wrapped_queue_in_fifo_order(void) {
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

	success = int_queue_resize(&queue, 3);

	assert(success);
	assert(last_size == 3 * sizeof(int));
	assert(releases == before + 1);
	assert(queue.capacity == 3);
	assert(queue.count == 2);
	assert(queue.head == 0);
	success = int_queue_pop(&queue, &value);
	assert(success);
	assert(value == 2);
	success = int_queue_pop(&queue, &value);
	assert(success);
	assert(value == 3);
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

/* Shrink [1, 2, _] to [1, 2] and pop 2 before 1. */
static void test_stack_shrinks_to_count_in_lifo_order(void) {
	int_stack stack;
	int value;
	bool success;

	success = int_stack_init(&stack, 3);
	assert(success);
	success = int_stack_push(&stack, 1);
	assert(success);
	success = int_stack_push(&stack, 2);
	assert(success);

	success = int_stack_resize(&stack, 2);

	assert(success);
	assert(int_stack_is_full(&stack));
	success = int_stack_pop(&stack, &value);
	assert(success);
	assert(value == 2);
	success = int_stack_pop(&stack, &value);
	assert(success);
	assert(value == 1);
	int_stack_fini(&stack);
}

/* Grow [1, _] to [1, _, _], then use the newly available front slot for 0. */
static void test_deque_accepts_front_insertion_after_growth(void) {
	int_deque deque;
	bool success;

	success = int_deque_init(&deque, 2);
	assert(success);
	success = int_deque_push_last(&deque, 1);
	assert(success);

	success = int_deque_resize(&deque, 3);

	assert(success);
	assert(deque.count == 1);
	success = int_deque_push_first(&deque, 0);
	assert(success);
	assert(deque.items[2] == 0);
	assert(deque.items[0] == 1);
	int_deque_fini(&deque);
}

/* The front of [1, 2] is in slot 3. Shrinking [2, _, _, 1] to [1, 2] moves it to slot 0. */
static void test_deque_shrinks_past_the_old_head(void) {
	int_deque deque;
	int value;
	bool success;

	success = int_deque_init(&deque, 4);
	assert(success);
	success = int_deque_push_last(&deque, 2);
	assert(success);
	success = int_deque_push_first(&deque, 1);
	assert(success);
	assert(deque.head == 3);

	success = int_deque_resize(&deque, 2);

	assert(success);
	assert(deque.head == 0);
	assert(int_deque_is_full(&deque));
	success = int_deque_pop_first(&deque, &value);
	assert(success);
	assert(value == 1);
	success = int_deque_pop_last(&deque, &value);
	assert(success);
	assert(value == 2);
	int_deque_fini(&deque);
}

/* Growing [1] to [1, _] preserves the caller's address, then accepts a NULL value. */
static void test_arraylist_preserves_pointer_values(void) {
	pointer_list list;
	const int one = 1;
	bool success;

	success = pointer_list_init(&list, 1);
	assert(success);
	success = pointer_list_add_last(&list, &one);
	assert(success);

	success = pointer_list_resize(&list, 2);

	assert(success);
	success = pointer_list_add_last(&list, NULL);
	assert(success);
	assert(list.items[0] == &one);
	assert(list.items[1] == NULL);
	pointer_list_fini(&list);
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

/* Grow the max-heap [2, 1] to [2, 1, _] without moving jobs or changing their indices. */
static void test_heap_resize_preserves_node_indices_and_order(void) {
	job_heap heap = LWC_HEAP_TMPL_INITIALIZER;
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

	success = job_heap_resize(&heap, 3);

	assert(success);
	assert(job_heap_get_count(&heap) == 2);
	assert(job_heap_get_capacity(&heap) == 3);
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
	test_push_never_grows_a_full_queue();
	test_clear_keeps_storage();
	test_resize_requires_initialized_storage();
	test_resize_rejects_zero_capacity_when_empty();
	test_resize_rejects_capacity_below_count();
	test_resize_equal_capacity_skips_allocation();
	test_resize_failure_preserves_old_array_and_head();
	test_resize_grows_wrapped_queue_in_fifo_order();
	test_fini_resets_state_and_allows_repeated_calls();
	test_stack_shrinks_to_count_in_lifo_order();
	test_deque_accepts_front_insertion_after_growth();
	test_deque_shrinks_past_the_old_head();
	test_arraylist_preserves_pointer_values();
	test_ringbuffer_resize_after_overwrite();
	test_heap_resize_preserves_node_indices_and_order();

	success = lwc_set_allocator(&original);
	assert(success);
	return 0;
}
