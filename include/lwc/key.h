/**
 * @file
 * @brief Built-in and custom key definitions for typed hash tables.
 *
 * @note Each key definition groups the key type, member, hash operation and
 *       equality operation into one argument for LWC_HASHTABLE.
 *       The member must have the specified type. Fixed-width definitions
 *       are available when <stdint.h> provides the corresponding type.
 */
#ifndef LWC_KEY_H
#define LWC_KEY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/**
 * @brief Defines a key with custom hash and equality operations.
 * @param type Key type passed by value.
 * @param member Name of the item member of this type.
 * @param hash_fn Function that takes one key and returns a size_t hash.
 * @param equal_fn Function that takes two keys and returns true if equal.
 * @pre Declare both functions before including lwc/template.h.
 *      Equal keys must have the same hash.
 * @note Wrap array keys in a struct so they can be passed by value.
 */
#define LWC_KEY_CUSTOM(type, member, hash_fn, equal_fn) (type, member, hash_fn, equal_fn)

/* Only the hash is converted to size_t. Compare the full keys on collision. */
#define LWC_KEY_HASH_INTEGER(key) ((size_t)(key))
#define LWC_KEY_EQUAL_INTEGER(a, b) ((a) == (b))

/**
 * @brief Defines an int key.
 * @param member Key member name.
 */
#define LWC_KEY_INT(member) LWC_KEY_CUSTOM(int, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)

/**
 * @brief Defines an unsigned int key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT(member) LWC_KEY_CUSTOM(unsigned int, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)

/**
 * @brief Defines a short key.
 * @param member Key member name.
 */
#define LWC_KEY_SHORT(member) LWC_KEY_CUSTOM(short, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)

/**
 * @brief Defines an unsigned short key.
 * @param member Key member name.
 */
#define LWC_KEY_USHORT(member) LWC_KEY_CUSTOM(unsigned short, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)

/**
 * @brief Defines a plain char key.
 * @param member Key member name.
 */
#define LWC_KEY_CHAR(member) LWC_KEY_CUSTOM(char, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)

/**
 * @brief Defines an unsigned char key.
 * @param member Key member name.
 */
#define LWC_KEY_UCHAR(member) LWC_KEY_CUSTOM(unsigned char, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)

#ifdef INT8_MAX
/**
 * @brief Defines an int8_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT8(member) LWC_KEY_CUSTOM(int8_t, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)
#endif

#ifdef UINT8_MAX
/**
 * @brief Defines a uint8_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT8(member) LWC_KEY_CUSTOM(uint8_t, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)
#endif

#ifdef INT16_MAX
/**
 * @brief Defines an int16_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT16(member) LWC_KEY_CUSTOM(int16_t, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)
#endif

#ifdef UINT16_MAX
/**
 * @brief Defines a uint16_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT16(member) LWC_KEY_CUSTOM(uint16_t, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)
#endif

#ifdef INT32_MAX
/**
 * @brief Defines an int32_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT32(member) LWC_KEY_CUSTOM(int32_t, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)
#endif

#ifdef UINT32_MAX
/**
 * @brief Defines a uint32_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT32(member) LWC_KEY_CUSTOM(uint32_t, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)
#endif

#ifdef INT64_MAX
/**
 * @brief Defines an int64_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT64(member) LWC_KEY_CUSTOM(int64_t, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)
#endif

#ifdef UINT64_MAX
/**
 * @brief Defines a uint64_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT64(member) LWC_KEY_CUSTOM(uint64_t, member, LWC_KEY_HASH_INTEGER, LWC_KEY_EQUAL_INTEGER)
#endif

/**
 * @brief Hashes a string using djb2.
 * @param[in] key Non-NULL, null-terminated string.
 * @return The hash of the bytes preceding the terminator.
 */
static inline size_t lwc_hash_str(const char* key) {
	size_t hash = 5381;

	while(*key != '\0') {
		hash = (size_t)(hash * 33u + (unsigned char)*key);
		key++;
	}

	return hash;
}

/**
 * @brief Compares two strings by content.
 * @param[in] a First non-NULL, null-terminated string.
 * @param[in] b Second non-NULL, null-terminated string.
 * @return true if both strings contain the same bytes, false otherwise.
 */
static inline bool lwc_equal_str(const char* a, const char* b) {
	return strcmp(a, b) == 0;
}

/**
 * @brief Defines a case-sensitive string key.
 * @param member Name of a const char* member.
 * @pre The string must be non-NULL and null-terminated. Keep it alive and
 *      unchanged while the item is in the table.
 */
#define LWC_KEY_STR(member) LWC_KEY_CUSTOM(const char*, member, lwc_hash_str, lwc_equal_str)

#endif /* LWC_KEY_H */
