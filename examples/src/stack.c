#include <lwc/stack.h>

#include <stdio.h>

struct edit {
	const char* name;
};

#define LWC_TEMPLATE LWC_STACK(undo_stack, struct edit)
#include <lwc/template.h>

int main(void) {
	undo_stack stack;
	struct edit* items[3];
	struct edit insert = { .name = "insert" };
	struct edit move = { .name = "move" };
	struct edit resize = { .name = "resize" };
	struct edit* edit;

	undo_stack_init(&stack, items, 3);
	undo_stack_push(&stack, &insert);
	undo_stack_push(&stack, &move);
	undo_stack_push(&stack, &resize);

	/* Preview the most recent edit before undoing it. */
	edit = undo_stack_get_top(&stack);
	printf("Latest edit: %s\n", edit->name);
	while((edit = undo_stack_pop(&stack)) != NULL) {
		printf("Undo %s\n", edit->name);
	}

	return 0;
}
