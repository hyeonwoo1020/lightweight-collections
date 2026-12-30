/* Fail one growth request, inspect the queue and retry the same push. */
#include <lwc/allocator.h>
#include <lwc/queue.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define LWC_TEMPLATE LWC_QUEUE_DYNAMIC(int_queue, int)
#include <lwc/template.h>

static size_t requests;
static size_t allocations;
static size_t releases;
static bool fail_next;

static void* allocate(size_t size) {
	void* ptr;

	requests++;
	if(fail_next) {
		fail_next = false;
		return NULL;
	}

	ptr = malloc(size);
	if(ptr != NULL)
		allocations++;

	return ptr;
}

static void deallocate(void* ptr) {
	if(ptr != NULL)
		releases++;

	free(ptr);
}

static void print_queue(const int_queue* queue) {
	int* slot;

	printf("Capacity %zu, FIFO:", int_queue_get_capacity(queue));
	LWC_FOREACH(int_queue, queue, slot) {
		printf(" %d", *slot);
	}

	printf("\n");
}

int main(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_allocator custom = { allocate, deallocate };
	int_queue queue = LWC_QUEUE_TMPL_INITIALIZER;
	int result = 1;

	/* Set the library-wide allocator before creating any dynamic collections. */
	if(!lwc_set_allocator(&custom))
		return 1;

	if(!int_queue_init(&queue, 2))
		goto cleanup;

	if(!int_queue_push(&queue, 10))
		goto cleanup;

	if(!int_queue_push(&queue, 20))
		goto cleanup;

	/* The full queue needs a new array. Reject just that allocation. */
	fail_next = true;
	if(int_queue_push(&queue, 30))
		goto cleanup;

	printf("Growth failed. ");
	print_queue(&queue);

	/* Retry without reinitializing the queue or losing the first two entries. */
	if(!int_queue_push(&queue, 30))
		goto cleanup;

	printf("Retry succeeded. ");
	print_queue(&queue);
	result = 0;

cleanup:
	/* Growth frees the old array. Finalization frees the current array. */
	int_queue_fini(&queue);
	printf("%zu requests, %zu allocations, %zu releases\n", requests, allocations, releases);
	if(allocations != releases)
		return 1;

	if(!lwc_set_allocator(&original))
		return 1;

	return result;
}
