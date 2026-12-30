/* An AVL tree must reject a hash-only key and suggest an ordered key. */
#include <lwc/avltree.h>

#include <stdbool.h>
#include <string.h>

struct item {
	const char* name;
	struct lwc_avltree_node node;
};

static bool equal_names(const char* a, const char* b) {
	return strcmp(a, b) == 0;
}

#define LWC_TEMPLATE LWC_AVLTREE(item_tree, struct item, node, \
	LWC_KEY_HASHED(const char*, name, lwc_hash_str, equal_names))
#include <lwc/template.h>
