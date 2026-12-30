#include <lwc/deque.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_DEQUE(int_deque, int)
#include <lwc/template.h>

static void examples_int(void) {
	int_deque deque;
	int items[3];
	int value;

	int_deque_init(&deque, items, 3);
	int_deque_push_last(&deque, 10);
	int_deque_push_last(&deque, 20);
	int_deque_push_first(&deque, 0);

	/* Discard 20 from [0, 10, 20], then read the rest from the front. */
	int_deque_pop_last(&deque, NULL);
	while(int_deque_pop_first(&deque, &value)) {
		printf("%d\n", value);
	}
}

struct item {
	int value;
};

#define LWC_TEMPLATE LWC_DEQUE(item_deque, struct item*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	item_deque deque;
	struct item* items[3];
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item three = { .value = 3 };
	struct item* item;

	item_deque_init(&deque, items, 3);
	item_deque_push_last(&deque, &two);
	item_deque_push_last(&deque, &three);
	item_deque_push_first(&deque, &one);

	/* Pop 3 from the back of [1, 2, 3], then 1 and 2 from the front. */
	if(!item_deque_pop_last(&deque, &item))
		return;

	printf("pop_last returned %d\n", item->value);

	while(item_deque_pop_first(&deque, &item)) {
		printf("pop_first returned %d\n", item->value);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
