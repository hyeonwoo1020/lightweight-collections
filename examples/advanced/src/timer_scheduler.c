/* Schedule one-shot timers by deadline and look them up by ID. */
#include <lwc/hashset.h>
#include <lwc/heap.h>
#include <lwc/mempool.h>

#include <stdbool.h>
#include <stdio.h>

struct timer {
	unsigned int id;
	unsigned int deadline;
	const char* name;
	struct lwc_heap_node heap_node;
	struct lwc_hashset_node hash_node;
};

#define LWC_TEMPLATE LWC_HEAP(timer_heap, struct timer, heap_node, LWC_KEY_UINT_ASC(deadline))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_HASHSET(timer_set, struct timer, hash_node, LWC_KEY_UINT(id))
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_MEMPOOL(timer_pool, struct timer)
#include <lwc/template.h>

enum { TIMER_CAPACITY = 3 };

struct scheduler {
	timer_heap deadlines;
	timer_set by_id;
	timer_pool pool;
	struct lwc_heap_node* nodes[TIMER_CAPACITY];
	struct lwc_hashset_node* buckets[TIMER_CAPACITY];
	timer_pool_block blocks[TIMER_CAPACITY];
};

static bool scheduler_init(struct scheduler* scheduler) {
	if(!timer_heap_init(&scheduler->deadlines, scheduler->nodes, TIMER_CAPACITY))
		return false;

	if(!timer_set_init(&scheduler->by_id, scheduler->buckets, TIMER_CAPACITY))
		return false;

	return timer_pool_init(&scheduler->pool, scheduler->blocks, TIMER_CAPACITY);
}

/* The name must outlive the timer. The example uses string literals. */
static bool schedule(struct scheduler* scheduler, unsigned int id, unsigned int deadline,
		const char* name) {
	struct timer* timer = timer_pool_alloc(&scheduler->pool);

	if(timer == NULL)
		return false;

	timer->id = id;
	timer->deadline = deadline;
	timer->name = name;

	/* A duplicate ID must not consume a block or enter the heap. */
	if(!timer_set_insert(&scheduler->by_id, timer)) {
		timer_pool_free(&scheduler->pool, timer);
		return false;
	}

	if(!timer_heap_insert(&scheduler->deadlines, timer)) {
		timer_set_remove(&scheduler->by_id, timer);
		timer_pool_free(&scheduler->pool, timer);
		return false;
	}

	return true;
}

static bool reschedule(struct scheduler* scheduler, unsigned int id, unsigned int deadline) {
	struct timer* timer = timer_set_find(&scheduler->by_id, id);

	if(timer == NULL)
		return false;

	/* The deadline changes heap order. The ID stays in the same bucket. */
	timer->deadline = deadline;
	timer_heap_update(&scheduler->deadlines, timer);
	printf("Rescheduled %s for %u ms\n", timer->name, timer->deadline);
	return true;
}

/* Both indices must release their links before the pool can reuse the block. */
static void release_timer(struct scheduler* scheduler, struct timer* timer) {
	timer_heap_remove(&scheduler->deadlines, timer);
	timer_set_remove(&scheduler->by_id, timer);
	timer_pool_free(&scheduler->pool, timer);
}

static bool cancel(struct scheduler* scheduler, unsigned int id) {
	struct timer* timer = timer_set_find(&scheduler->by_id, id);

	if(timer == NULL)
		return false;

	printf("Cancelled %s\n", timer->name);
	release_timer(scheduler, timer);
	return true;
}

/* The caller supplies elapsed milliseconds on a single, non-wrapping timeline. */
static void run_due(struct scheduler* scheduler, unsigned int now) {
	struct timer* timer;

	while((timer = timer_heap_get_top(&scheduler->deadlines)) != NULL) {
		if(timer->deadline > now)
			break;

		printf("At %u ms run %s (due at %u ms)\n", now, timer->name, timer->deadline);
		release_timer(scheduler, timer);
	}
}

int main(void) {
	struct scheduler scheduler;

	if(!scheduler_init(&scheduler))
		return 1;

	if(!schedule(&scheduler, 1, 10, "sample"))
		return 1;

	if(!schedule(&scheduler, 2, 30, "send"))
		return 1;

	if(!schedule(&scheduler, 3, 20, "retry"))
		return 1;

	if(!reschedule(&scheduler, 3, 5))
		return 1;

	if(!cancel(&scheduler, 2))
		return 1;

	/* The cancelled timer freed the only block available for flush. */
	if(!schedule(&scheduler, 4, 15, "flush"))
		return 1;

	run_due(&scheduler, 5);
	run_due(&scheduler, 15);
	return 0;
}
