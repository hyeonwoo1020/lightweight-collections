#include <lwc/queue.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_QUEUE_DYNAMIC(int_queue, int)
#include <lwc/template.h>

int main(void) {
	int_queue queue;
	int value;

	if(!int_queue_init(&queue, 2))
		return 1;

	int_queue_push(&queue, 10);
	int_queue_push(&queue, 20);

	/* A full queue keeps [10, 20] until we explicitly make room for 30. */
	if(!int_queue_resize(&queue, 3)) {
		int_queue_fini(&queue);
		return 1;
	}

	int_queue_push(&queue, 30);
	while(int_queue_pop(&queue, &value)) {
		printf("%d\n", value);
	}

	int_queue_fini(&queue);
	return 0;
}
