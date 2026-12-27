#include <lwc/slinkedlist.h>

#include <stdio.h>

struct job {
	const char* name;
	struct lwc_slinkedlist_node node;
};

#define LWC_TEMPLATE LWC_SLINKEDLIST(job_queue, struct job, node)
#include <lwc/template.h>

int main(void) {
	job_queue queue;
	struct job sample = { .name = "sample" };
	struct job log = { .name = "log" };
	struct job encode = { .name = "encode" };
	struct job send = { .name = "send" };
	struct job* job;

	job_queue_init(&queue);
	job_queue_add_last(&queue, &sample);
	job_queue_add_last(&queue, &log);
	job_queue_add_last(&queue, &send);

	/* Replace log with encode while keeping send at the end of the queue. */
	job = job_queue_remove_after(&queue, &sample);
	if(job != NULL)
		printf("Cancelled %s\n", job->name);

	job_queue_insert_after(&queue, &sample, &encode);

	while((job = job_queue_remove_first(&queue)) != NULL) {
		printf("Running %s\n", job->name);
	}

	return 0;
}
