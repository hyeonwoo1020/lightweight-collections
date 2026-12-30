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

struct item {
	int value;
};

#define LWC_TEMPLATE LWC_QUEUE(item_queue, struct item*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	item_queue queue;
	struct item* items[2];
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;

	item_queue_init(&queue, items, 2);
	item_queue_push(&queue, &one);
	item_queue_push(&queue, &two);

	/* The queue is full. Pop 1 and retry pushing 3 to get [2, 3]. */
	if(!item_queue_push(&queue, &three)) {
		if(!item_queue_pop(&queue, &item))
			return;

		printf("%d\n", item->value);
		item_queue_push(&queue, &three);
	}

	while(item_queue_pop(&queue, &item)) {
		printf("%d\n", item->value);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
