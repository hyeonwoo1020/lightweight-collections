/**
 * @file
 * @brief Checks embedded bitmap storage, bit updates and boundary indices.
 */
#include <lwc/bitmap.h>

#undef NDEBUG
#include <assert.h>
#include <stdint.h>

#define LWC_TEMPLATE LWC_BITMAP(flags, 34)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_BITMAP(word_flags, 32)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_BITMAP(single_flag, 1)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_BITMAP(flags_100, 100)
#include <lwc/template.h>

#ifdef LWC_TEMPLATE
#error "lwc/template.h must undefine LWC_TEMPLATE after generating a bitmap"
#endif

/* Initialization clears both words, keeping the declared capacity. */
static void test_init_clears_existing_bits(void) {
	flags bits = LWC_BITMAP_TMPL_INITIALIZER;

	flags_fill(&bits);

	flags_init(&bits);

	assert(sizeof(bits.words) == 2 * sizeof(uint32_t));
	assert(bits.words[0] == 0);
	assert(bits.words[1] == 0);
	assert(flags_get_capacity(&bits) == 34);
	assert(flags_get_count(&bits) == 0);
	assert(flags_is_empty(&bits));
	assert(!flags_is_full(&bits));
}

/* Setting the first bit of the second word preserves the last bit of the first. */
static void test_set_crosses_word_boundary(void) {
	flags bits = LWC_BITMAP_TMPL_INITIALIZER;
	bool success;

	success = flags_set(&bits, 31);
	assert(success);

	success = flags_set(&bits, 32);

	assert(success);
	assert(bits.words[0] == UINT32_C(0x80000000));
	assert(bits.words[1] == 1);
	assert(flags_test(&bits, 31));
	assert(flags_test(&bits, 32));
	assert(!flags_test(&bits, 33));
	assert(flags_get_count(&bits) == 2);
}

/* Setting the only bit twice succeeds both times and counts it once. */
static void test_set_preserves_count_when_already_set(void) {
	single_flag bit = LWC_BITMAP_TMPL_INITIALIZER;
	bool success;

	success = single_flag_set(&bit, 0);
	assert(success);
	assert(single_flag_is_full(&bit));

	success = single_flag_set(&bit, 0);

	assert(success);
	assert(bit.words[0] == 1);
	assert(single_flag_get_count(&bit) == 1);
}

/* Unsetting the last usable bit changes the final word from 11 to 01. */
static void test_unset_last_bit_preserves_neighbors(void) {
	flags bits;
	bool success;

	flags_fill(&bits);

	success = flags_unset(&bits, 33);

	assert(success);
	assert(bits.words[0] == UINT32_MAX);
	assert(bits.words[1] == 1);
	assert(flags_test(&bits, 32));
	assert(!flags_test(&bits, 33));
	assert(flags_get_count(&bits) == 33);
	assert(!flags_is_full(&bits));
}

/* Unsetting a clear bit succeeds and leaves the bitmap empty. */
static void test_unset_preserves_count_when_already_clear(void) {
	flags bits = LWC_BITMAP_TMPL_INITIALIZER;
	bool success;

	success = flags_unset(&bits, 0);

	assert(success);
	assert(bits.words[0] == 0);
	assert(flags_get_count(&bits) == 0);
}

/* Flipping bit 1 changes 001 to 011 and then back to 001. */
static void test_flip_updates_count_in_both_directions(void) {
	flags bits = LWC_BITMAP_TMPL_INITIALIZER;
	bool success;

	success = flags_set(&bits, 0);
	assert(success);

	success = flags_flip(&bits, 1);

	assert(success);
	assert(bits.words[0] == 3);
	assert(flags_get_count(&bits) == 2);

	success = flags_flip(&bits, 1);

	assert(success);
	assert(bits.words[0] == 1);
	assert(flags_get_count(&bits) == 1);
}

/* A full two-word bitmap has only the low two bits set in the final word. */
static void test_fill_keeps_unused_bits_clear(void) {
	flags bits;

	flags_fill(&bits);

	assert(bits.words[0] == UINT32_MAX);
	assert(bits.words[1] == 3);
	assert(flags_get_count(&bits) == 34);
	assert(flags_is_full(&bits));
	assert(!flags_is_empty(&bits));
}

/* A whole word has no trailing bits to mask out. */
static void test_fill_sets_every_bit_of_a_complete_word(void) {
	word_flags bits;

	word_flags_fill(&bits);

	assert(sizeof(bits.words) == sizeof(uint32_t));
	assert(bits.words[0] == UINT32_MAX);
	assert(word_flags_get_count(&bits) == 32);
	assert(word_flags_is_full(&bits));
}

/* The four words contribute 2, 16, 32 and 2 set bits after masking the last word. */
static void test_get_count_reads_words_written_directly(void) {
	flags_100 bits;

	bits.words[0] = UINT32_C(0x80000001);
	bits.words[1] = UINT32_C(0x55555555);
	bits.words[2] = UINT32_MAX;
	bits.words[3] = UINT32_C(0xfffffff5);

	assert(flags_100_get_count(&bits) == 52);
	assert(!flags_100_is_empty(&bits));
	assert(!flags_100_is_full(&bits));
}

/* Setting only the 30 unused high bits leaves all 34 usable bits clear. */
static void test_empty_ignores_unused_bits(void) {
	flags bits = LWC_BITMAP_TMPL_INITIALIZER;

	bits.words[1] = UINT32_C(0xfffffffc);

	assert(flags_is_empty(&bits));
	assert(flags_get_count(&bits) == 0);
	assert(!flags_test(&bits, 34));
}

/* Filling both words directly sets 34 usable bits even with the padding set. */
static void test_full_ignores_unused_bits(void) {
	flags bits;

	bits.words[0] = UINT32_MAX;
	bits.words[1] = UINT32_MAX;

	assert(flags_is_full(&bits));
	assert(flags_get_count(&bits) == 34);
}

/* Clearing a full bitmap restores an empty bitmap ready for reuse. */
static void test_clear_releases_all_bits_for_reuse(void) {
	flags bits;
	bool success;

	flags_fill(&bits);

	flags_clear(&bits);

	assert(bits.words[0] == 0);
	assert(bits.words[1] == 0);
	assert(flags_is_empty(&bits));
	assert(flags_get_count(&bits) == 0);

	success = flags_set(&bits, 33);
	assert(success);
	assert(flags_test(&bits, 33));
	assert(flags_get_count(&bits) == 1);
}

/* Setting the first unused bit must leave the entire last word unchanged. */
static void test_set_rejects_index_equal_to_capacity(void) {
	flags bits = LWC_BITMAP_TMPL_INITIALIZER;
	bool success;

	success = flags_set(&bits, 34);

	assert(!success);
	assert(bits.words[1] == 0);
	assert(flags_get_count(&bits) == 0);
}

/* Unset rejects the first unused bit even when all usable bits are set. */
static void test_unset_rejects_index_equal_to_capacity(void) {
	flags bits;
	bool success;

	flags_fill(&bits);

	success = flags_unset(&bits, 34);

	assert(!success);
	assert(bits.words[1] == 3);
	assert(flags_is_full(&bits));
}

/* Flipping the first unused bit must preserve the adjacent set bits. */
static void test_flip_rejects_index_equal_to_capacity(void) {
	flags bits;
	bool success;

	flags_fill(&bits);

	success = flags_flip(&bits, 34);

	assert(!success);
	assert(bits.words[1] == 3);
	assert(flags_get_count(&bits) == 34);
}

/* Neither the first unused bit nor the largest index can be set. */
static void test_out_of_range_indices_read_as_clear(void) {
	flags bits;

	flags_fill(&bits);

	assert(!flags_test(&bits, 34));
	assert(!flags_test(&bits, SIZE_MAX));
}

/* Copy {0, last}, then unset last in the copy. The original retains both bits. */
static void test_assignment_copies_words_independently(void) {
	flags original = LWC_BITMAP_TMPL_INITIALIZER;
	flags copy;
	bool success;

	success = flags_set(&original, 0);
	assert(success);
	success = flags_set(&original, 33);
	assert(success);

	copy = original;
	success = flags_unset(&copy, 33);

	assert(success);
	assert(flags_test(&copy, 0));
	assert(!flags_test(&copy, 33));
	assert(flags_get_count(&copy) == 1);
	assert(flags_test(&original, 0));
	assert(flags_test(&original, 33));
	assert(flags_get_count(&original) == 2);
}

int main(void) {
	test_init_clears_existing_bits();
	test_set_crosses_word_boundary();
	test_set_preserves_count_when_already_set();
	test_unset_last_bit_preserves_neighbors();
	test_unset_preserves_count_when_already_clear();
	test_flip_updates_count_in_both_directions();
	test_fill_keeps_unused_bits_clear();
	test_fill_sets_every_bit_of_a_complete_word();
	test_get_count_reads_words_written_directly();
	test_empty_ignores_unused_bits();
	test_full_ignores_unused_bits();
	test_clear_releases_all_bits_for_reuse();
	test_set_rejects_index_equal_to_capacity();
	test_unset_rejects_index_equal_to_capacity();
	test_flip_rejects_index_equal_to_capacity();
	test_out_of_range_indices_read_as_clear();
	test_assignment_copies_words_independently();
	return 0;
}
