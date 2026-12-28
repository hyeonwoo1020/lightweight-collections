/**
 * @file
 * @brief Built-in and custom key definitions for typed hash sets, hash maps, trees and heaps.
 *
 * @note Built-in keys and LWC_KEY_CUSTOM support LWC_HASHSET, LWC_HASHMAP,
 *       LWC_RBTREE, LWC_AVLTREE and LWC_HEAP. Use LWC_KEY_HASHED for a hash set
 *       or map alone or LWC_KEY_ORDERED for a tree or heap.
 *       A map generates the named member in its entry. Other collections
 *       require an item member of the specified type. Fixed-width definitions
 *       are available when <stdint.h> provides the corresponding type.
 * @note Built-in keys default to ascending order. Append _ASC or _DESC to
 *       select ascending or descending order in trees and heaps. Both
 *       orders use the same hash and equality rules in hash sets and maps.
 */
#ifndef LWC_KEY_H
#define LWC_KEY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* A hash set or map tests the match function's result against the supplied value
 * (zero for a comparator, true for a predicate). Trees and heaps use the last field.
 * A missing operation is 0 so calling it fails at compile time. */

/**
 * @brief Defines a key for hash sets, hash maps, ordered trees and heaps.
 * @param type Key type passed by value.
 * @param member Key member name in the item or generated map entry.
 * @param compare_fn Function taking two keys and returning a negative int,
 *        zero or a positive int when the first precedes, equals or follows the second.
 * @param hash_fn Function that takes one key and returns a size_t hash.
 * @pre Declare both functions before including lwc/template.h. The ordering
 *      must remain consistent and keys that compare equal must hash alike.
 * @note Hash sets, hash maps and trees reject equal keys. Heaps accept ties.
 */
#define LWC_KEY_CUSTOM(type, member, compare_fn, hash_fn) \
	(type, member, hash_fn, compare_fn, 0, compare_fn)

/**
 * @brief Defines a hash set or map key with a custom equality predicate.
 * @param type Key type passed by value.
 * @param member Key member name in the item or generated map entry.
 * @param hash_fn Function that takes one key and returns a size_t hash.
 * @param equal_fn Function that takes two keys and returns true if equal.
 * @pre Declare both functions before including lwc/template.h.
 *      Equal keys must have the same hash.
 * @note Wrap array keys in a struct so they can be passed by value.
 */
#define LWC_KEY_HASHED(type, member, hash_fn, equal_fn) \
	(type, member, hash_fn, equal_fn, true, 0)

/**
 * @brief Defines a tree or heap key with a custom ordering.
 * @param type Key type passed by value.
 * @param member Name of the item member of this type.
 * @param compare_fn Function taking two keys and returning a negative int,
 *        zero or a positive int when the first precedes, equals or follows the second.
 * @pre Declare the function before including lwc/template.h. It must define
 *      a consistent ordering while the items are linked.
 * @note Trees reject equal keys. Heaps accept ties.
 */
#define LWC_KEY_ORDERED(type, member, compare_fn) LWC_KEY_CUSTOM(type, member, compare_fn, 0)

/* Only the hash is converted to size_t. Compare the full keys on collision. */
#define LWC_KEY_HASH_INTEGER(key) ((size_t)(key))
#define LWC_KEY_COMPARE_INTEGER(a, b) ((a) == (b) ? 0 : ((a) < (b) ? -1 : 1))
#define LWC_KEY_COMPARE_INTEGER_DESC(a, b) LWC_KEY_COMPARE_INTEGER(b, a)
#define LWC_KEY_INTEGER(type, member) LWC_KEY_INTEGER_ASC(type, member)
#define LWC_KEY_INTEGER_ASC(type, member) \
	LWC_KEY_CUSTOM(type, member, LWC_KEY_COMPARE_INTEGER, LWC_KEY_HASH_INTEGER)
#define LWC_KEY_INTEGER_DESC(type, member) \
	LWC_KEY_CUSTOM(type, member, LWC_KEY_COMPARE_INTEGER_DESC, LWC_KEY_HASH_INTEGER)

/**
 * @brief Defines an int key.
 * @param member Key member name.
 */
#define LWC_KEY_INT(member) LWC_KEY_INT_ASC(member)

/**
 * @brief Defines an ascending int key.
 * @param member Key member name.
 */
#define LWC_KEY_INT_ASC(member) LWC_KEY_INTEGER_ASC(int, member)

/**
 * @brief Defines a descending int key.
 * @param member Key member name.
 */
#define LWC_KEY_INT_DESC(member) LWC_KEY_INTEGER_DESC(int, member)

/**
 * @brief Defines an unsigned int key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT(member) LWC_KEY_UINT_ASC(member)

/**
 * @brief Defines an ascending unsigned int key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT_ASC(member) LWC_KEY_INTEGER_ASC(unsigned int, member)

/**
 * @brief Defines a descending unsigned int key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT_DESC(member) LWC_KEY_INTEGER_DESC(unsigned int, member)

/**
 * @brief Defines a short key.
 * @param member Key member name.
 */
#define LWC_KEY_SHORT(member) LWC_KEY_SHORT_ASC(member)

/**
 * @brief Defines an ascending short key.
 * @param member Key member name.
 */
#define LWC_KEY_SHORT_ASC(member) LWC_KEY_INTEGER_ASC(short, member)

/**
 * @brief Defines a descending short key.
 * @param member Key member name.
 */
#define LWC_KEY_SHORT_DESC(member) LWC_KEY_INTEGER_DESC(short, member)

/**
 * @brief Defines an unsigned short key.
 * @param member Key member name.
 */
#define LWC_KEY_USHORT(member) LWC_KEY_USHORT_ASC(member)

/**
 * @brief Defines an ascending unsigned short key.
 * @param member Key member name.
 */
#define LWC_KEY_USHORT_ASC(member) LWC_KEY_INTEGER_ASC(unsigned short, member)

/**
 * @brief Defines a descending unsigned short key.
 * @param member Key member name.
 */
#define LWC_KEY_USHORT_DESC(member) LWC_KEY_INTEGER_DESC(unsigned short, member)

/**
 * @brief Defines a plain char key.
 * @param member Key member name.
 */
#define LWC_KEY_CHAR(member) LWC_KEY_CHAR_ASC(member)

/**
 * @brief Defines an ascending plain char key.
 * @param member Key member name.
 */
#define LWC_KEY_CHAR_ASC(member) LWC_KEY_INTEGER_ASC(char, member)

/**
 * @brief Defines a descending plain char key.
 * @param member Key member name.
 */
#define LWC_KEY_CHAR_DESC(member) LWC_KEY_INTEGER_DESC(char, member)

/**
 * @brief Defines an unsigned char key.
 * @param member Key member name.
 */
#define LWC_KEY_UCHAR(member) LWC_KEY_UCHAR_ASC(member)

/**
 * @brief Defines an ascending unsigned char key.
 * @param member Key member name.
 */
#define LWC_KEY_UCHAR_ASC(member) LWC_KEY_INTEGER_ASC(unsigned char, member)

/**
 * @brief Defines a descending unsigned char key.
 * @param member Key member name.
 */
#define LWC_KEY_UCHAR_DESC(member) LWC_KEY_INTEGER_DESC(unsigned char, member)

#ifdef INT8_MAX
/**
 * @brief Defines an int8_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT8(member) LWC_KEY_INT8_ASC(member)

/**
 * @brief Defines an ascending int8_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT8_ASC(member) LWC_KEY_INTEGER_ASC(int8_t, member)

/**
 * @brief Defines a descending int8_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT8_DESC(member) LWC_KEY_INTEGER_DESC(int8_t, member)
#endif

#ifdef UINT8_MAX
/**
 * @brief Defines a uint8_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT8(member) LWC_KEY_UINT8_ASC(member)

/**
 * @brief Defines an ascending uint8_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT8_ASC(member) LWC_KEY_INTEGER_ASC(uint8_t, member)

/**
 * @brief Defines a descending uint8_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT8_DESC(member) LWC_KEY_INTEGER_DESC(uint8_t, member)
#endif

#ifdef INT16_MAX
/**
 * @brief Defines an int16_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT16(member) LWC_KEY_INT16_ASC(member)

/**
 * @brief Defines an ascending int16_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT16_ASC(member) LWC_KEY_INTEGER_ASC(int16_t, member)

/**
 * @brief Defines a descending int16_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT16_DESC(member) LWC_KEY_INTEGER_DESC(int16_t, member)
#endif

#ifdef UINT16_MAX
/**
 * @brief Defines a uint16_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT16(member) LWC_KEY_UINT16_ASC(member)

/**
 * @brief Defines an ascending uint16_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT16_ASC(member) LWC_KEY_INTEGER_ASC(uint16_t, member)

/**
 * @brief Defines a descending uint16_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT16_DESC(member) LWC_KEY_INTEGER_DESC(uint16_t, member)
#endif

#ifdef INT32_MAX
/**
 * @brief Defines an int32_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT32(member) LWC_KEY_INT32_ASC(member)

/**
 * @brief Defines an ascending int32_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT32_ASC(member) LWC_KEY_INTEGER_ASC(int32_t, member)

/**
 * @brief Defines a descending int32_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT32_DESC(member) LWC_KEY_INTEGER_DESC(int32_t, member)
#endif

#ifdef UINT32_MAX
/**
 * @brief Defines a uint32_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT32(member) LWC_KEY_UINT32_ASC(member)

/**
 * @brief Defines an ascending uint32_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT32_ASC(member) LWC_KEY_INTEGER_ASC(uint32_t, member)

/**
 * @brief Defines a descending uint32_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT32_DESC(member) LWC_KEY_INTEGER_DESC(uint32_t, member)
#endif

#ifdef INT64_MAX
/**
 * @brief Defines an int64_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT64(member) LWC_KEY_INT64_ASC(member)

/**
 * @brief Defines an ascending int64_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT64_ASC(member) LWC_KEY_INTEGER_ASC(int64_t, member)

/**
 * @brief Defines a descending int64_t key.
 * @param member Key member name.
 */
#define LWC_KEY_INT64_DESC(member) LWC_KEY_INTEGER_DESC(int64_t, member)
#endif

#ifdef UINT64_MAX
/**
 * @brief Defines a uint64_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT64(member) LWC_KEY_UINT64_ASC(member)

/**
 * @brief Defines an ascending uint64_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT64_ASC(member) LWC_KEY_INTEGER_ASC(uint64_t, member)

/**
 * @brief Defines a descending uint64_t key.
 * @param member Key member name.
 */
#define LWC_KEY_UINT64_DESC(member) LWC_KEY_INTEGER_DESC(uint64_t, member)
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

#define LWC_KEY_COMPARE_STR_DESC(a, b) strcmp((b), (a))

/**
 * @brief Defines a case-sensitive string key.
 * @param member Name of a const char* member.
 * @pre The string must be non-NULL and null-terminated. Keep it alive and
 *      unchanged while the item is linked.
 */
#define LWC_KEY_STR(member) LWC_KEY_STR_ASC(member)

/**
 * @brief Defines an ascending case-sensitive string key.
 * @param member Name of a const char* member.
 * @pre The string must be non-NULL and null-terminated. Keep it alive and
 *      unchanged while the item is linked.
 */
#define LWC_KEY_STR_ASC(member) LWC_KEY_CUSTOM(const char*, member, strcmp, lwc_hash_str)

/**
 * @brief Defines a descending case-sensitive string key.
 * @param member Name of a const char* member.
 * @pre The string must be non-NULL and null-terminated. Keep it alive and
 *      unchanged while the item is linked.
 */
#define LWC_KEY_STR_DESC(member) LWC_KEY_CUSTOM(const char*, member, LWC_KEY_COMPARE_STR_DESC, lwc_hash_str)

#endif /* LWC_KEY_H */
