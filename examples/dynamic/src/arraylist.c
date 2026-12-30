#include <lwc/arraylist.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_ARRAYLIST_DYNAMIC(int_list, int)
#include <lwc/template.h>

int main(void) {
	int_list list;
	size_t capacity;
	int* slot;
	int result = 1;

	if(!int_list_init(&list, 2))
		return 1;

	if(!int_list_add_last(&list, 10))
		goto cleanup;

	if(!int_list_add_last(&list, 30))
		goto cleanup;

	/* Grow [10, 30] and shift 30 to make room for 20 at index 1. */
	capacity = int_list_get_capacity(&list);
	if(!int_list_insert_at(&list, 1, 20))
		goto cleanup;

	printf("Capacity: %zu -> %zu\n", capacity, int_list_get_capacity(&list));

	/* Obtain slot addresses after growth because the array has moved. */
	printf("Index order:");
	LWC_FOREACH(int_list, &list, slot) {
		printf(" %d", *slot);
	}

	printf("\n");
	result = 0;

cleanup:
	int_list_fini(&list);
	return result;
}
