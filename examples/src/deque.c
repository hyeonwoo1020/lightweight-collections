#include <lwc/deque.h>

#include <stdio.h>

struct job {
	const char* name;
};

#define LWC_TEMPLATE LWC_DEQUE(job_deque, struct job)
#include <lwc/template.h>

int main(void) {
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
	job = job_deque_pop_last(&jobs);
	printf("cancel %s\n", job->name);

	while((job = job_deque_pop_first(&jobs)) != NULL) {
		printf("run %s\n", job->name);
	}

	return 0;
}
