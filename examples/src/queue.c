#include <lwc/queue.h>

#include <stdio.h>

struct event {
	const char* name;
};

#define LWC_TEMPLATE LWC_QUEUE(event_queue, struct event)
#include <lwc/template.h>

int main(void) {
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
		event = event_queue_pop(&queue);
		printf("%s\n", event->name);
		event_queue_push(&queue, &close);
	}

	while((event = event_queue_pop(&queue)) != NULL) {
		printf("%s\n", event->name);
	}

	return 0;
}
