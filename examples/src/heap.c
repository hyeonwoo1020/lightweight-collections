#include <lwc/heap.h>

#include <stdio.h>

struct timer {
	unsigned int deadline;
	const char* name;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(timer_heap, struct timer, node, LWC_KEY_UINT(deadline))
#include <lwc/template.h>

int main(void) {
	timer_heap timers;
	struct lwc_heap_node* nodes[3];
	struct timer sample = { .deadline = 10, .name = "sample" };
	struct timer send = { .deadline = 30, .name = "send" };
	struct timer retry = { .deadline = 20, .name = "retry" };
	struct timer* timer;

	timer_heap_init(&timers, nodes, 3);
	timer_heap_insert(&timers, &sample);
	timer_heap_insert(&timers, &send);
	timer_heap_insert(&timers, &retry);

	/* Reschedule the retry and cancel the pending send. */
	retry.deadline = 5;
	timer_heap_update(&timers, &retry);
	timer_heap_remove(&timers, &send);

	while((timer = timer_heap_pop(&timers)) != NULL) {
		printf("%u ms: %s\n", timer->deadline, timer->name);
	}

	return 0;
}
