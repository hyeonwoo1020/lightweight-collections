#include <lwc/mempool.h>

#include <stdio.h>

struct job {
	const char* name;
};

#define LWC_TEMPLATE LWC_MEMPOOL(job_pool, struct job)
#include <lwc/template.h>

int main(void) {
	job_pool pool;
	job_pool_block blocks[2];
	struct job* sample;
	struct job* log;
	struct job* send;

	if(!job_pool_init(&pool, blocks, 2))
		return 1;

	sample = job_pool_alloc(&pool);
	log = job_pool_alloc(&pool);
	if(sample == NULL)
		return 1;

	if(log == NULL)
		return 1;

	sample->name = "sample";
	log->name = "log";
	printf("allocated: %s, %s\n", sample->name, log->name);

	send = job_pool_alloc(&pool);
	if(send != NULL)
		return 1;

	printf("third allocation: NULL (pool empty)\n");
	job_pool_free(&pool, sample);
	send = job_pool_alloc(&pool);
	if(send == NULL)
		return 1;

	send->name = "send";
	printf("%s reused the sample block: %s\n", send->name, send == sample ? "yes" : "no");

	job_pool_free(&pool, log);
	job_pool_free(&pool, send);
	printf("pool empty after returning both blocks: %s\n", job_pool_is_empty(&pool) ? "yes" : "no");
	return 0;
}
