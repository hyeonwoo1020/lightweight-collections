#include <lwc/queue.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_QUEUE(int_queue, int)
#include <lwc/template.h>

static void examples_int(void) {
	int_queue queue;
	int items[2];
	int value;

	int_queue_init(&queue, items, 2);
	int_queue_push(&queue, 0);
	int_queue_push(&queue, 10);

	/* Pop 0 and reuse its slot for 20. The queue now holds [10, 20]. */
	if(!int_queue_pop(&queue, &value))
		return;

	int_queue_push(&queue, 20);
	printf("%d\n", value);

	while(int_queue_pop(&queue, &value)) {
		printf("%d\n", value);
	}
}

struct event {
	const char* name;
};

#define LWC_TEMPLATE LWC_QUEUE(event_queue, struct event*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	event_queue queue;
	struct event* items[2];
	struct event connect = { .name = "connect" };
	struct event send = { .name = "send" };
	struct event close = { .name = "close" };
	struct event* event;

	event_queue_init(&queue, items, 2);
	event_queue_push(&queue, &connect);
	event_queue_push(&queue, &send);

	/* Process the oldest event to free a slot, then retry the new event. */
	if(!event_queue_push(&queue, &close)) {
		if(!event_queue_pop(&queue, &event))
			return;

		printf("%s\n", event->name);
		event_queue_push(&queue, &close);
	}

	while(event_queue_pop(&queue, &event)) {
		printf("%s\n", event->name);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
