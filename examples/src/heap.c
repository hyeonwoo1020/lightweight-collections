#include <lwc/heap.h>

#include <stdio.h>

struct timer {
	unsigned int deadline;
	const char* name;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(timer_heap, struct timer, node, LWC_KEY_UINT_ASC(deadline))
#include <lwc/template.h>

static void example_ascending(void) {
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
}

#define LWC_TEMPLATE LWC_HEAP(max_timer_heap, struct timer, node, LWC_KEY_UINT_DESC(deadline))
#include <lwc/template.h>

static void example_descending(void) {
	max_timer_heap latest_first;
	struct lwc_heap_node* nodes[2];
	struct timer retry = { .deadline = 5, .name = "retry" };
	struct timer sample = { .deadline = 10, .name = "sample" };
	struct timer* timer;

	max_timer_heap_init(&latest_first, nodes, 2);
	max_timer_heap_insert(&latest_first, &retry);
	max_timer_heap_insert(&latest_first, &sample);

	printf("Deadlines in descending order\n");
	while((timer = max_timer_heap_pop(&latest_first)) != NULL) {
		printf("%u ms: %s\n", timer->deadline, timer->name);
	}
}

int main(void) {
	example_ascending();
	example_descending();

	return 0;
}
