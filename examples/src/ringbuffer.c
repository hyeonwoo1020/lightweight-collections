#include <lwc/ringbuffer.h>

#include <stdio.h>

struct event {
	const char* name;
};

#define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event)
#include <lwc/template.h>

int main(void) {
	event_buffer buffer;
	struct event* items[2];
	struct event connect = { .name = "connect" };
	struct event send = { .name = "send" };
	struct event close = { .name = "close" };
	struct event* evicted;
	struct event* event;

	if(!event_buffer_init(&buffer, items, 2))
		return 1;

	event_buffer_push(&buffer, &connect);
	event_buffer_push(&buffer, &send);

	/* Keep the two latest events. [connect, send] becomes [send, close]. */
	evicted = event_buffer_push(&buffer, &close);
	if(evicted != NULL)
		printf("Evicted %s\n", evicted->name);

	LWC_FOREACH(event_buffer, &buffer, event) {
		printf("%s\n", event->name);
	}

	return 0;
}
