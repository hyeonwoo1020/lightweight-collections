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

struct job {
	const char* name;
};

#define LWC_TEMPLATE LWC_DEQUE(job_deque, struct job*)
#include <lwc/template.h>

static void examples_struct_pointer(void) {
	job_deque jobs;
	struct job* items[3];
	struct job sample = { .name = "sample" };
	struct job log = { .name = "log" };
	struct job alarm = { .name = "alarm" };
	struct job* job;

	job_deque_init(&jobs, items, 3);
	job_deque_push_last(&jobs, &sample);
	job_deque_push_last(&jobs, &log);
	job_deque_push_first(&jobs, &alarm);

	/* Cancel the last job, then run the urgent job first. */
	if(!job_deque_pop_last(&jobs, &job))
		return;

	printf("cancel %s\n", job->name);

	while(job_deque_pop_first(&jobs, &job)) {
		printf("run %s\n", job->name);
	}
}

int main(void) {
	examples_int();
	examples_struct_pointer();

	return 0;
}
