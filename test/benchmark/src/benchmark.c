#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif

#include "benchmark.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif

static double now(void) {
#ifdef _WIN32
	static LARGE_INTEGER frequency;
	LARGE_INTEGER ticks;

	if(frequency.QuadPart == 0 && QueryPerformanceFrequency(&frequency) == 0) {
		fputs("QueryPerformanceFrequency failed\n", stderr);
		exit(EXIT_FAILURE);
	}

	if(QueryPerformanceCounter(&ticks) == 0) {
		fputs("QueryPerformanceCounter failed\n", stderr);
		exit(EXIT_FAILURE);
	}

	return (double)ticks.QuadPart / (double)frequency.QuadPart;
#elif defined(CLOCK_MONOTONIC)
	struct timespec timestamp;

	if(clock_gettime(CLOCK_MONOTONIC, &timestamp) != 0) {
		perror("clock_gettime");
		exit(EXIT_FAILURE);
	}

	return (double)timestamp.tv_sec + (double)timestamp.tv_nsec * 1e-9;
#else
	clock_t ticks = clock();

	if(ticks == (clock_t)-1) {
		fputs("clock failed\n", stderr);
		exit(EXIT_FAILURE);
	}

	return (double)ticks / (double)CLOCKS_PER_SEC;
#endif
}

static int compare_samples(const void* left, const void* right) {
	double a = *(const double*)left;
	double b = *(const double*)right;

	return (a > b) - (a < b);
}

void benchmark_run(struct benchmark* steps, size_t count, size_t item_count, const char* scenario) {
	enum { OPS_PER_SAMPLE = 262144 };
	size_t batches = OPS_PER_SAMPLE / item_count;
	size_t i;
	size_t sample;
	size_t batch;
	double start;
	double elapsed;
	double median;

	/* Warm up the collection and verify the workload before taking samples. */
	for(i = 0; i < count; i++) {
		steps[i].run(item_count);
		if(steps[i].check != NULL)
			steps[i].check(item_count);
	}

	for(sample = 0; sample < SAMPLE_COUNT; sample++) {
		for(i = 0; i < count; i++) {
			steps[i].samples[sample] = 0.0;
		}

		for(batch = 0; batch < batches; batch++) {
			for(i = 0; i < count; i++) {
				start = now();
				steps[i].run(item_count);
				elapsed = now() - start;
				steps[i].samples[sample] += elapsed;
				if(steps[i].check != NULL)
					steps[i].check(item_count);
			}
		}
	}

	for(i = 0; i < count; i++) {
		qsort(steps[i].samples, SAMPLE_COUNT, sizeof(double), compare_samples);
		median = steps[i].samples[SAMPLE_COUNT / 2];
		if(median <= 0.0) {
			fprintf(stderr, "Timer resolution too coarse for %s\n", steps[i].name);
			exit(EXIT_FAILURE);
		}

		printf("%-28s %8.2f ns/op  (n=%zu, %s, %d ops/sample, median of %d)\n",
				steps[i].name, median * 1e9 / (double)OPS_PER_SAMPLE, item_count, scenario,
				OPS_PER_SAMPLE, SAMPLE_COUNT);
	}
}

void benchmark_shuffle(unsigned int* keys, size_t item_count) {
	uint32_t state = 42;
	unsigned int tmp;
	size_t i;
	size_t j;

	for(i = 0; i < item_count; i++) {
		keys[i] = (unsigned int)i;
	}

	/* Fisher-Yates with the same sequence on every C library. */
	for(i = item_count - 1; i > 0; i--) {
		state = state * 1664525u + 1013904223u;
		j = state % (i + 1);
		tmp = keys[i];
		keys[i] = keys[j];
		keys[j] = tmp;
	}
}

int main(void) {
	benchmark_suite(64);
	benchmark_suite(1024);
	benchmark_suite(4096);
	benchmark_suite(MAX_ITEM_COUNT);
	return 0;
}
