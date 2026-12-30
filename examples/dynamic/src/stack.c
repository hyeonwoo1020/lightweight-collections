#include <lwc/stack.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_STACK_DYNAMIC(int_stack, int)
#include <lwc/template.h>

int main(void) {
	int_stack stack;
	size_t capacity;
	int value;
	int result = 1;

	if(!int_stack_init(&stack, 2))
		return 1;

	if(!int_stack_push(&stack, 0))
		goto cleanup;

	if(!int_stack_push(&stack, 10))
		goto cleanup;

	/* Pushing 20 grows the stack and puts 20 above 10 and 0. */
	capacity = int_stack_get_capacity(&stack);
	if(!int_stack_push(&stack, 20))
		goto cleanup;

	printf("Capacity: %zu -> %zu\n", capacity, int_stack_get_capacity(&stack));
	printf("LIFO:");
	while(int_stack_pop(&stack, &value)) {
		printf(" %d", value);
	}

	printf("\n");
	result = 0;

cleanup:
	int_stack_fini(&stack);
	return result;
}
