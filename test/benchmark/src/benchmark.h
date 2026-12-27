#ifndef LWC_BENCHMARK_H
#define LWC_BENCHMARK_H

#include <stddef.h>

enum { MAX_ITEM_COUNT = 65536, SAMPLE_COUNT = 7 };

struct benchmark {
	const char* name;
	void (*run)(size_t item_count);
	void (*check)(size_t item_count);
	double samples[SAMPLE_COUNT];
};

/* Each executable supplies its workload for the requested number of items. */
void benchmark_suite(size_t item_count);

/* The last step restores the initial state for the next batch. */
void benchmark_run(struct benchmark* steps, size_t count, size_t item_count, const char* scenario);

/* A fixed permutation shared by the key-based collections. */
void benchmark_shuffle(unsigned int* keys, size_t item_count);

#endif
