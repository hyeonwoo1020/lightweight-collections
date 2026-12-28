#include <lwc/stack.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_STACK(int_stack, int)
#include <lwc/template.h>

static void examples_int(void) {
	int_stack stack;
	int items[3];
	int* top;
	int value;

	int_stack_init(&stack, items, 3);
	int_stack_push(&stack, 0);
	int_stack_push(&stack, 10);
	int_stack_push(&stack, 20);

	/* Inspect the top slot, then pop the values in reverse order. */
	top = int_stack_get_top(&stack);
	if(top != NULL)
		printf("Top: %d\n", *top);

	while(int_stack_pop(&stack, &value)) {
		printf("%d\n", value);
	}
}

struct edit {
	const char* name;
};

#define LWC_TEMPLATE LWC_STACK(undo_stack, struct edit*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	undo_stack stack;
	struct edit* items[3];
	struct edit insert = { .name = "insert" };
	struct edit move = { .name = "move" };
	struct edit resize = { .name = "resize" };
	struct edit** slot;
	struct edit* edit;

	undo_stack_init(&stack, items, 3);
	undo_stack_push(&stack, &insert);
	undo_stack_push(&stack, &move);
	undo_stack_push(&stack, &resize);

	/* Preview the most recent edit before undoing it. */
	slot = undo_stack_get_top(&stack);
	if(slot != NULL)
		printf("Latest edit: %s\n", (*slot)->name);

	while(undo_stack_pop(&stack, &edit)) {
		printf("Undo %s\n", edit->name);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
