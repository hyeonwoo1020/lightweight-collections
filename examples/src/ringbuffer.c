#include <lwc/ringbuffer.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_RINGBUFFER(int_buffer, int)
#include <lwc/template.h>

static void examples_int(void) {
	int_buffer buffer;
	int items[2];
	int* slot;

	int_buffer_init(&buffer, items, 2);
	int_buffer_push(&buffer, 0);
	int_buffer_push(&buffer, 10);

	/* The full buffer rejects 20 and keeps [0, 10]. */
	if(!int_buffer_push(&buffer, 20))
		printf("Buffer full, rejected 20\n");

	LWC_FOREACH(int_buffer, &buffer, slot) {
		printf("%d\n", *slot);
	}
}

struct event {
	const char* name;
};

#define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	event_buffer buffer;
	struct event* items[2];
	struct event connect = { .name = "connect" };
	struct event send = { .name = "send" };
	struct event close = { .name = "close" };
	struct event* evicted;
	struct event** slot;

	if(!event_buffer_init(&buffer, items, 2))
		return;

	event_buffer_push_force(&buffer, &connect, NULL);
	event_buffer_push_force(&buffer, &send, NULL);

	/* A false return means close replaced connect, leaving [send, close]. */
	if(!event_buffer_push_force(&buffer, &close, &evicted))
		printf("Evicted %s\n", evicted->name);

	LWC_FOREACH(event_buffer, &buffer, slot) {
		printf("%s\n", (*slot)->name);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
