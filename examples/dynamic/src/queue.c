#include <lwc/queue.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_QUEUE_DYNAMIC(int_queue, int)
#include <lwc/template.h>

int main(void) {
	int_queue queue;
	size_t capacity;
	int value;
	int result = 1;

	if(!int_queue_init(&queue, 2))
		return 1;

	if(!int_queue_push(&queue, 0))
		goto cleanup;

	if(!int_queue_push(&queue, 10))
		goto cleanup;

	/* Reuse the first slot for 20. The FIFO order is now [10, 20]. */
	if(!int_queue_pop(&queue, &value))
		goto cleanup;

	printf("Popped %d\n", value);
	if(!int_queue_push(&queue, 20))
		goto cleanup;

	/* Growing the wrapped queue preserves that order. */
	capacity = int_queue_get_capacity(&queue);
	if(!int_queue_push(&queue, 30))
		goto cleanup;

	printf("Capacity: %zu -> %zu\n", capacity, int_queue_get_capacity(&queue));
	printf("FIFO:");
	while(int_queue_pop(&queue, &value)) {
		printf(" %d", value);
	}

	printf("\n");
	result = 0;

cleanup:
	int_queue_fini(&queue);
	return result;
}
