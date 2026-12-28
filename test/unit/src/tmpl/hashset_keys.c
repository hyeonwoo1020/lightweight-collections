/**
 * @file
 * @brief Exercises the built-in key definitions through the typed set API.
 */
#include <lwc/hashset.h>

/* Keep assertions active even when the build defines NDEBUG. */
#undef NDEBUG
#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

struct int_item {
	int key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(int_set, struct int_item, node, LWC_KEY_INT(key))
#include <lwc/template.h>

/* A single bucket forces INT_MIN and 0 to be compared by value. */
static void test_find_int_minimum(void) {
	int_set set;
	struct lwc_hashset_node* buckets[1];
	struct int_item item = { .key = INT_MIN };
	bool initialized;
	bool inserted;

	initialized = int_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = int_set_insert(&set, &item);

	assert(inserted);
	assert(int_set_find(&set, INT_MIN) == &item);
	assert(int_set_find(&set, 0) == NULL);
}

struct uint_item {
	unsigned int key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(uint_set, struct uint_item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>

/* A single bucket forces UINT_MAX and 0 to be compared by value. */
static void test_find_uint_maximum(void) {
	uint_set set;
	struct lwc_hashset_node* buckets[1];
	struct uint_item item = { .key = UINT_MAX };
	bool initialized;
	bool inserted;

	initialized = uint_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = uint_set_insert(&set, &item);

	assert(inserted);
	assert(uint_set_find(&set, UINT_MAX) == &item);
	assert(uint_set_find(&set, 0) == NULL);
}

/* In a three-bucket set, insertion and lookup both select bucket 1 for key 4. */
static void test_uint_hash_selects_bucket_by_remainder(void) {
	uint_set set;
	struct lwc_hashset_node* buckets[3];
	struct uint_item item = { .key = 4 };
	bool initialized;
	bool inserted;

	initialized = uint_set_init(&set, buckets, 3);
	assert(initialized);

	inserted = uint_set_insert(&set, &item);

	assert(inserted);
	assert(buckets[0] == NULL);
	assert(buckets[1] == &item.node);
	assert(buckets[2] == NULL);
	assert(uint_set_find(&set, 4) == &item);
}

struct short_item {
	short key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(short_set, struct short_item, node, LWC_KEY_SHORT(key))
#include <lwc/template.h>

/* A single bucket forces SHRT_MIN and 0 to be compared by value. */
static void test_find_short_minimum(void) {
	short_set set;
	struct lwc_hashset_node* buckets[1];
	struct short_item item = { .key = SHRT_MIN };
	bool initialized;
	bool inserted;

	initialized = short_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = short_set_insert(&set, &item);

	assert(inserted);
	assert(short_set_find(&set, SHRT_MIN) == &item);
	assert(short_set_find(&set, 0) == NULL);
}

struct ushort_item {
	unsigned short key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(ushort_set, struct ushort_item, node, LWC_KEY_USHORT(key))
#include <lwc/template.h>

/* A single bucket forces USHRT_MAX and 0 to be compared by value. */
static void test_find_ushort_maximum(void) {
	ushort_set set;
	struct lwc_hashset_node* buckets[1];
	struct ushort_item item = { .key = USHRT_MAX };
	bool initialized;
	bool inserted;

	initialized = ushort_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = ushort_set_insert(&set, &item);

	assert(inserted);
	assert(ushort_set_find(&set, USHRT_MAX) == &item);
	assert(ushort_set_find(&set, 0) == NULL);
}

struct char_item {
	char key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(char_set, struct char_item, node, LWC_KEY_CHAR(key))
#include <lwc/template.h>

/* A single bucket forces CHAR_MAX and 0 to be compared by value. */
static void test_find_char_maximum(void) {
	char_set set;
	struct lwc_hashset_node* buckets[1];
	struct char_item item = { .key = CHAR_MAX };
	bool initialized;
	bool inserted;

	initialized = char_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = char_set_insert(&set, &item);

	assert(inserted);
	assert(char_set_find(&set, CHAR_MAX) == &item);
	assert(char_set_find(&set, 0) == NULL);
}

struct uchar_item {
	unsigned char key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(uchar_set, struct uchar_item, node, LWC_KEY_UCHAR(key))
#include <lwc/template.h>

/* A single bucket forces UCHAR_MAX and 0 to be compared by value. */
static void test_find_uchar_maximum(void) {
	uchar_set set;
	struct lwc_hashset_node* buckets[1];
	struct uchar_item item = { .key = UCHAR_MAX };
	bool initialized;
	bool inserted;

	initialized = uchar_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = uchar_set_insert(&set, &item);

	assert(inserted);
	assert(uchar_set_find(&set, UCHAR_MAX) == &item);
	assert(uchar_set_find(&set, 0) == NULL);
}

#ifdef INT8_MAX
struct int8_item {
	int8_t key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(int8_set, struct int8_item, node, LWC_KEY_INT8(key))
#include <lwc/template.h>

/* A single bucket forces INT8_MIN and 0 to be compared by value. */
static void test_find_int8_minimum(void) {
	int8_set set;
	struct lwc_hashset_node* buckets[1];
	struct int8_item item = { .key = INT8_MIN };
	bool initialized;
	bool inserted;

	initialized = int8_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = int8_set_insert(&set, &item);

	assert(inserted);
	assert(int8_set_find(&set, INT8_MIN) == &item);
	assert(int8_set_find(&set, 0) == NULL);
}
#endif

#ifdef UINT8_MAX
struct uint8_item {
	uint8_t key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(uint8_set, struct uint8_item, node, LWC_KEY_UINT8(key))
#include <lwc/template.h>

/* A single bucket forces UINT8_MAX and 0 to be compared by value. */
static void test_find_uint8_maximum(void) {
	uint8_set set;
	struct lwc_hashset_node* buckets[1];
	struct uint8_item item = { .key = UINT8_MAX };
	bool initialized;
	bool inserted;

	initialized = uint8_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = uint8_set_insert(&set, &item);

	assert(inserted);
	assert(uint8_set_find(&set, UINT8_MAX) == &item);
	assert(uint8_set_find(&set, 0) == NULL);
}
#endif

#ifdef INT16_MAX
struct int16_item {
	int16_t key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(int16_set, struct int16_item, node, LWC_KEY_INT16(key))
#include <lwc/template.h>

/* A single bucket forces INT16_MIN and 0 to be compared by value. */
static void test_find_int16_minimum(void) {
	int16_set set;
	struct lwc_hashset_node* buckets[1];
	struct int16_item item = { .key = INT16_MIN };
	bool initialized;
	bool inserted;

	initialized = int16_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = int16_set_insert(&set, &item);

	assert(inserted);
	assert(int16_set_find(&set, INT16_MIN) == &item);
	assert(int16_set_find(&set, 0) == NULL);
}
#endif

#ifdef UINT16_MAX
struct uint16_item {
	uint16_t key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(uint16_set, struct uint16_item, node, LWC_KEY_UINT16(key))
#include <lwc/template.h>

/* A single bucket forces UINT16_MAX and 255 to be compared by value. */
static void test_find_uint16_maximum(void) {
	uint16_set set;
	struct lwc_hashset_node* buckets[1];
	struct uint16_item item = { .key = UINT16_MAX };
	bool initialized;
	bool inserted;

	initialized = uint16_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = uint16_set_insert(&set, &item);

	assert(inserted);
	assert(uint16_set_find(&set, UINT16_MAX) == &item);
	assert(uint16_set_find(&set, 255) == NULL);
}
#endif

#ifdef INT32_MAX
struct int32_item {
	int32_t key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(int32_set, struct int32_item, node, LWC_KEY_INT32(key))
#include <lwc/template.h>

/* A single bucket forces INT32_MIN and 0 to be compared by value. */
static void test_find_int32_minimum(void) {
	int32_set set;
	struct lwc_hashset_node* buckets[1];
	struct int32_item item = { .key = INT32_MIN };
	bool initialized;
	bool inserted;

	initialized = int32_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = int32_set_insert(&set, &item);

	assert(inserted);
	assert(int32_set_find(&set, INT32_MIN) == &item);
	assert(int32_set_find(&set, 0) == NULL);
}
#endif

#ifdef UINT32_MAX
struct uint32_item {
	uint32_t key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(uint32_set, struct uint32_item, node, LWC_KEY_UINT32(key))
#include <lwc/template.h>

/* A single bucket forces UINT32_MAX and 65535 to be compared by value. */
static void test_find_uint32_maximum(void) {
	uint32_set set;
	struct lwc_hashset_node* buckets[1];
	struct uint32_item item = { .key = UINT32_MAX };
	bool initialized;
	bool inserted;

	initialized = uint32_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = uint32_set_insert(&set, &item);

	assert(inserted);
	assert(uint32_set_find(&set, UINT32_MAX) == &item);
	assert(uint32_set_find(&set, 65535) == NULL);
}
#endif

#ifdef INT64_MAX
struct int64_item {
	int64_t key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(int64_set, struct int64_item, node, LWC_KEY_INT64(key))
#include <lwc/template.h>

/* A single bucket forces INT64_MIN and 0 to be compared by value. */
static void test_find_int64_minimum(void) {
	int64_set set;
	struct lwc_hashset_node* buckets[1];
	struct int64_item item = { .key = INT64_MIN };
	bool initialized;
	bool inserted;

	initialized = int64_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = int64_set_insert(&set, &item);

	assert(inserted);
	assert(int64_set_find(&set, INT64_MIN) == &item);
	assert(int64_set_find(&set, 0) == NULL);
}
#endif

#ifdef UINT64_MAX
struct uint64_item {
	uint64_t key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(uint64_set, struct uint64_item, node, LWC_KEY_UINT64(key))
#include <lwc/template.h>

/* A single bucket forces UINT64_MAX and UINT64_C(4294967295) to be compared by value. */
static void test_find_uint64_maximum(void) {
	uint64_set set;
	struct lwc_hashset_node* buckets[1];
	struct uint64_item item = { .key = UINT64_MAX };
	bool initialized;
	bool inserted;

	initialized = uint64_set_init(&set, buckets, 1);
	assert(initialized);

	inserted = uint64_set_insert(&set, &item);

	assert(inserted);
	assert(uint64_set_find(&set, UINT64_MAX) == &item);
	assert(uint64_set_find(&set, UINT64_C(4294967295)) == NULL);
}
#endif

struct str_item {
	const char* name;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(str_set, struct str_item, node, LWC_KEY_STR(name))
#include <lwc/template.h>

/* Hash byte 255 as unsigned and stop at the first terminator (5381 * 33 + 255). */
static void test_hash_str_uses_unsigned_bytes_until_terminator(void) {
	assert(lwc_hash_str("\xFF\0x") == (size_t)177828u);
}

/* Equal text in separate buffers must resolve to the original item in [cat]. */
static void test_insert_rejects_duplicate_string_content(void) {
	str_set set;
	struct lwc_hashset_node* buckets[3];
	char first[] = "cat";
	char second[] = "cat";
	struct str_item original = { .name = first };
	struct str_item duplicate = { .name = second };
	bool initialized;
	bool inserted;

	initialized = str_set_init(&set, buckets, 3);
	assert(initialized);
	inserted = str_set_insert(&set, &original);
	assert(inserted);

	inserted = str_set_insert(&set, &duplicate);

	assert(!inserted);
	assert(str_set_get_count(&set) == 1);
	assert(str_set_find(&set, second) == &original);
}

/* In one bucket, inserting "Cat" after "cat" creates [Cat, cat]. */
static void test_string_keys_distinguish_case(void) {
	str_set set;
	struct lwc_hashset_node* buckets[1];
	struct str_item lower = { .name = "cat" };
	struct str_item upper = { .name = "Cat" };
	bool initialized;
	bool inserted;

	initialized = str_set_init(&set, buckets, 1);
	assert(initialized);
	inserted = str_set_insert(&set, &lower);
	assert(inserted);

	inserted = str_set_insert(&set, &upper);

	assert(inserted);
	assert(str_set_find(&set, "cat") == &lower);
	assert(str_set_find(&set, "Cat") == &upper);
	assert(str_set_find(&set, "CAT") == NULL);
}

/* An empty string is a valid key and differs from a single space. */
static void test_find_empty_string(void) {
	str_set set;
	struct lwc_hashset_node* buckets[2];
	struct str_item empty = { .name = "" };
	bool initialized;
	bool inserted;

	initialized = str_set_init(&set, buckets, 2);
	assert(initialized);

	inserted = str_set_insert(&set, &empty);

	assert(inserted);
	assert(str_set_find(&set, "") == &empty);
	assert(str_set_find(&set, " ") == NULL);
}

int main(void) {
	test_find_int_minimum();
	test_find_uint_maximum();
	test_uint_hash_selects_bucket_by_remainder();
	test_find_short_minimum();
	test_find_ushort_maximum();
	test_find_char_maximum();
	test_find_uchar_maximum();
#ifdef INT8_MAX
	test_find_int8_minimum();
#endif
#ifdef UINT8_MAX
	test_find_uint8_maximum();
#endif
#ifdef INT16_MAX
	test_find_int16_minimum();
#endif
#ifdef UINT16_MAX
	test_find_uint16_maximum();
#endif
#ifdef INT32_MAX
	test_find_int32_minimum();
#endif
#ifdef UINT32_MAX
	test_find_uint32_maximum();
#endif
#ifdef INT64_MAX
	test_find_int64_minimum();
#endif
#ifdef UINT64_MAX
	test_find_uint64_maximum();
#endif
	test_hash_str_uses_unsigned_bytes_until_terminator();
	test_insert_rejects_duplicate_string_content();
	test_string_keys_distinguish_case();
	test_find_empty_string();

	return 0;
}
