#ifndef LWC_BENCHMARK_H
#define LWC_BENCHMARK_H

#include <stddef.h>

enum { ITEM_COUNT = 4096, SAMPLE_COUNT = 7 };

struct benchmark {
	const char* name;
	void (*run)(void);
	void (*check)(void);
	double samples[SAMPLE_COUNT];
};

/* Each step performs ITEM_COUNT operations. The last step restores the initial state. */
void benchmark_run(struct benchmark* steps, size_t count);

/* A fixed permutation shared by the key-based collections. */
void benchmark_shuffle(unsigned int* keys);

#endif
