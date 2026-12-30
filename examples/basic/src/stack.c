#include <lwc/stack.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_STACK(int_stack, int)
#include <lwc/template.h>

static void examples_int(void) {
	int_stack stack;
	int items[3];
	int value;

	int_stack_init(&stack, items, 3);
	int_stack_push(&stack, 0);
	int_stack_push(&stack, 10);
	int_stack_push(&stack, 20);

	/* Inspect the top value, then pop the values in reverse order. */
	if(int_stack_get_top(&stack, &value))
		printf("Top: %d\n", value);

	while(int_stack_pop(&stack, &value)) {
		printf("%d\n", value);
	}
}

struct item {
	int value;
};

#define LWC_TEMPLATE LWC_STACK(item_stack, struct item*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	item_stack stack;
	struct item* items[3];
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;

	item_stack_init(&stack, items, 3);
	item_stack_push(&stack, &one);
	item_stack_push(&stack, &two);
	item_stack_push(&stack, &three);

	/* Inspect 3 without removing it, then pop 3, 2 and 1. */
	if(item_stack_get_top(&stack, &item) && item != NULL)
		printf("Top: %d\n", item->value);

	while(item_stack_pop(&stack, &item)) {
		printf("%d\n", item->value);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
