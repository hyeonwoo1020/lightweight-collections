/* A hash map must reject an ordering-only key and suggest a hashable key. */
#include <lwc/hashmap.h>

#include <string.h>

#define LWC_TEMPLATE LWC_HASHMAP(name_map, int, LWC_KEY_ORDERED(const char*, name, strcmp))
#include <lwc/template.h>
