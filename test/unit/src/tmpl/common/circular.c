/**
 * @file
 * @brief Checks circular index arithmetic without allocating an array.
 */
#include "../../../../../include/lwc/tmpl/common/circular.h"

#undef NDEBUG
#include <assert.h>
#include <stdint.h>

/* From slot 2 of 5, two steps reach the last slot and three wrap to zero. */
static void test_slot_wraps_at_capacity(void) {
	assert(lwc_circular_slot(2, 5, 2) == 4);
	assert(lwc_circular_slot(2, 5, 3) == 0);
}

/* Two steps reach zero, so a third reaches 1 even though head + 3 exceeds SIZE_MAX. */
static void test_slot_wraps_without_overflowing_size_t(void) {
	assert(lwc_circular_slot(SIZE_MAX - 2, SIZE_MAX, 3) == 1);
}

/* A one-slot array stays at zero when moving in either direction. */
static void test_single_slot_wraps_to_itself(void) {
	assert(lwc_circular_slot(0, 1, 1) == 0);
	assert(lwc_circular_prev(0, 1) == 0);
}

/* Moving backward in three slots gives 1 -> 0 -> 2. */
static void test_previous_slot_wraps_only_at_zero(void) {
	assert(lwc_circular_prev(1, 3) == 0);
	assert(lwc_circular_prev(0, 3) == 2);
}

int main(void) {
	test_slot_wraps_at_capacity();
	test_slot_wraps_without_overflowing_size_t();
	test_single_slot_wraps_to_itself();
	test_previous_slot_wraps_only_at_zero();

	return 0;
}
