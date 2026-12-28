/**
 * @file
 * @brief Checks allocator defaults, replacement and validation.
 */
#include <lwc/allocator.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>

static int block;
static void* released;

static void* allocate_block(size_t size) {
	if(size != sizeof(block))
		return NULL;

	return &block;
}

static void release_block(void* ptr) {
	released = ptr;
}

/* The first lookup returns the standard C allocation functions. */
static void test_get_allocator_defaults_to_malloc_and_free(void) {
	struct lwc_allocator allocator;

	allocator = lwc_get_allocator();

	assert(allocator.allocate == malloc);
	assert(allocator.deallocate == free);
}

/* Editing the caller's struct after a successful set must leave both callbacks intact. */
static void test_set_allocator_copies_both_functions(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_allocator custom = { allocate_block, release_block };
	struct lwc_allocator current;
	bool success;

	success = lwc_set_allocator(&custom);
	assert(success);
	custom = original;

	current = lwc_get_allocator();

	assert(current.allocate == allocate_block);
	assert(current.deallocate == release_block);
	success = lwc_set_allocator(&original);
	assert(success);
}

/* A saved pair can release its own block after restoring the original allocator. */
static void test_get_allocator_preserves_pair_across_replacement(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_allocator custom = { allocate_block, release_block };
	struct lwc_allocator saved;
	struct lwc_allocator current;
	void* ptr;
	bool success;

	released = NULL;
	success = lwc_set_allocator(&custom);
	assert(success);
	saved = lwc_get_allocator();
	ptr = saved.allocate(sizeof(block));
	assert(ptr == &block);

	success = lwc_set_allocator(&original);
	assert(success);
	saved.deallocate(ptr);

	assert(released == &block);
	current = lwc_get_allocator();
	assert(current.allocate == original.allocate);
	assert(current.deallocate == original.deallocate);
}

/* A NULL allocator must leave the custom pair installed. */
static void test_set_allocator_rejects_null_pointer(void) {
	struct lwc_allocator original = lwc_get_allocator();
	struct lwc_allocator custom = { allocate_block, release_block };
	struct lwc_allocator current;
	bool success;

	success = lwc_set_allocator(&custom);
	assert(success);

	success = lwc_set_allocator(NULL);

	assert(!success);
	current = lwc_get_allocator();
	assert(current.allocate == allocate_block);
	assert(current.deallocate == release_block);
	success = lwc_set_allocator(&original);
	assert(success);
}

/* A missing allocate function must prevent either callback from changing. */
static void test_set_allocator_rejects_missing_allocate(void) {
	struct lwc_allocator invalid = { NULL, release_block };
	struct lwc_allocator current;
	bool success;

	success = lwc_set_allocator(&invalid);

	assert(!success);
	current = lwc_get_allocator();
	assert(current.allocate == malloc);
	assert(current.deallocate == free);
}

/* A missing deallocate function must prevent either callback from changing. */
static void test_set_allocator_rejects_missing_deallocate(void) {
	struct lwc_allocator invalid = { allocate_block, NULL };
	struct lwc_allocator current;
	bool success;

	success = lwc_set_allocator(&invalid);

	assert(!success);
	current = lwc_get_allocator();
	assert(current.allocate == malloc);
	assert(current.deallocate == free);
}

int main(void) {
	test_get_allocator_defaults_to_malloc_and_free();
	test_set_allocator_copies_both_functions();
	test_get_allocator_preserves_pair_across_replacement();
	test_set_allocator_rejects_null_pointer();
	test_set_allocator_rejects_missing_allocate();
	test_set_allocator_rejects_missing_deallocate();
	return 0;
}
