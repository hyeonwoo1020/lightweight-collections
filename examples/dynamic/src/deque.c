#include <lwc/deque.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_DEQUE_DYNAMIC(int_deque, int)
#include <lwc/template.h>

int main(void) {
	int_deque deque;
	size_t capacity;
	int value;
	int result = 1;

	if(!int_deque_init(&deque, 1))
		return 1;

	if(!int_deque_push_last(&deque, 10))
		goto cleanup;

	/* Grow at the front to form [0, 10]. */
	capacity = int_deque_get_capacity(&deque);
	if(!int_deque_push_first(&deque, 0))
		goto cleanup;

	printf("Capacity after push_first: %zu -> %zu\n", capacity, int_deque_get_capacity(&deque));

	/* The deque is full again. Grow at the back to form [0, 10, 20]. */
	capacity = int_deque_get_capacity(&deque);
	if(!int_deque_push_last(&deque, 20))
		goto cleanup;

	printf("Capacity after push_last: %zu -> %zu\n", capacity, int_deque_get_capacity(&deque));
	printf("Front to back:");
	while(int_deque_pop_first(&deque, &value)) {
		printf(" %d", value);
	}

	printf("\n");
	result = 0;

cleanup:
	int_deque_fini(&deque);
	return result;
}
