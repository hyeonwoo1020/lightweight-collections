/* Store previous brightness settings on two bounded stacks. */
#include <lwc/stack.h>

#include <stdbool.h>
#include <stdio.h>

#define LWC_TEMPLATE LWC_STACK(history, int)
#include <lwc/template.h>

static bool set_brightness(history* undo, history* redo, int* current, int value) {
	/* If the history is full, leave the setting and both stacks unchanged. */
	if(!history_push(undo, *current))
		return false;

	*current = value;
	history_clear(redo);
	printf("Set brightness to %d\n", *current);
	return true;
}

/* Undo and redo transfer the current setting in opposite directions. */
static bool restore(history* from, history* to, int* current) {
	if(history_is_empty(from))
		return false;

	/* Save the current setting before consuming the previous one. */
	if(!history_push(to, *current))
		return false;

	return history_pop(from, current);
}

int main(void) {
	history undo;
	history redo;
	int undo_items[3];
	int redo_items[3];
	int brightness = 50;

	if(!history_init(&undo, undo_items, 3))
		return 1;

	if(!history_init(&redo, redo_items, 3))
		return 1;

	printf("Initial brightness is %d\n", brightness);
	if(!set_brightness(&undo, &redo, &brightness, 60))
		return 1;

	if(!set_brightness(&undo, &redo, &brightness, 80))
		return 1;

	if(!restore(&undo, &redo, &brightness))
		return 1;

	printf("Undo restored %d\n", brightness);
	if(!restore(&redo, &undo, &brightness))
		return 1;

	printf("Redo restored %d\n", brightness);
	if(!restore(&undo, &redo, &brightness))
		return 1;

	printf("Undo restored %d\n", brightness);

	/* Choosing 70 after undo discards the option to redo 80. */
	if(!set_brightness(&undo, &redo, &brightness, 70))
		return 1;

	if(restore(&redo, &undo, &brightness))
		return 1;

	printf("No redo available. Brightness stays at %d\n", brightness);
	return 0;
}
