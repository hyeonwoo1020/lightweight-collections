/**
 * @file
 * @brief Triggers one precondition failure per process for CTest to verify.
 */
#include "../../../include/lwc/internal/avltree.h"
#include "../../../include/lwc/internal/hashtable.h"
#include "../../../include/lwc/internal/rbtree.h"

#include <lwc/forwardlist.h>
#include <lwc/hashmap.h>
#include <lwc/heap.h>
#include <lwc/linkedlist.h>
#include <lwc/mempool.h>
#include <lwc/queue.h>
#include <lwc/strintern.h>
#include <lwc/tree.h>

#undef NDEBUG
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#define LWC_TEMPLATE LWC_QUEUE(int_queue, int)
#include <lwc/template.h>

/* Popping 1 from [1, 2] must stop before the output overwrites 2. */
static void test_queue_output_in_array(void) {
	int items[2];
	int_queue queue;
	bool initialized;
	bool pushed;

	initialized = int_queue_init(&queue, items, 2);
	assert(initialized);
	pushed = int_queue_push(&queue, 1);
	assert(pushed);
	pushed = int_queue_push(&queue, 2);
	assert(pushed);

	int_queue_pop(&queue, &items[1]);
}

#define LWC_TEMPLATE LWC_HASHMAP(int_map, int, LWC_KEY_INT(key))
#include <lwc/template.h>

/* A lookup on a zero-initialized map must stop before division by zero. */
static void test_hashmap_missing_buckets(void) {
	int_map map = LWC_HASHMAP_TMPL_INITIALIZER;

	int_map_contains(&map, 1);
}

/* Reading key 1 into the stored key field would replace it with 2. */
static void test_hashmap_output_in_entry(void) {
	int_map map;
	int_map_bucket buckets[1];
	int_map_entry entries[1];
	bool initialized;
	bool inserted;

	initialized = int_map_init(&map, buckets, 1, entries, 1);
	assert(initialized);
	inserted = int_map_insert(&map, 1, 2);
	assert(inserted);

	int_map_find(&map, 1, &entries[0].key);
}

struct record {
	struct lwc_linkedlist_node link;
	struct lwc_forwardlist_node forward;
	struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct record, link)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_FORWARDLIST(forward_list, struct record, forward)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_TREE(item_tree, struct record, node)
#include <lwc/template.h>

/* Appending A to [A] must stop before A becomes its own successor. */
static void test_linkedlist_duplicate(void) {
	item_list list = {0};
	struct record a;

	item_list_add_last(&list, &a);

	item_list_add_last(&list, &a);
}

/* Removing B from [A] must fail even though B is the only node in [B]. */
static void test_linkedlist_foreign_remove(void) {
	item_list first = {0};
	item_list second = {0};
	struct record a;
	struct record b;

	item_list_add_last(&first, &a);
	item_list_add_last(&second, &b);

	item_list_remove(&first, &b);
}

/* A former tail is no longer a valid predecessor after [A] becomes []. */
static void test_forwardlist_foreign_position(void) {
	forward_list list = {0};
	struct record a;

	forward_list_add_first(&list, &a);
	forward_list_clear(&list);

	forward_list_remove_after(&list, &a);
}

/* Reinserting A into a different bucket must not link it twice. */
static void test_hashset_duplicate(void) {
	struct lwc_hashtable set;
	struct lwc_hashset_node* buckets[2];
	struct lwc_hashset_node a;
	bool initialized;

	initialized = lwc_hashtable_init(&set, buckets, 2);
	assert(initialized);
	lwc_hashtable_link(&set, 0, &a);

	lwc_hashtable_link(&set, 1, &a);
}

/* Adding a child to a detached root would change a subtree outside the tree. */
static void test_tree_detached_parent(void) {
	item_tree tree = {0};
	struct record root = {0};
	struct record child = {0};
	bool inserted;

	inserted = item_tree_set_root(&tree, &root);
	assert(inserted);
	item_tree_detach(&tree, &root);

	item_tree_add_first_child(&tree, &root, &child);
}

/* Index 1 cannot be linked into a table with just bucket 0. */
static void test_hashtable_invalid_index(void) {
	struct lwc_hashtable table;
	struct lwc_hashset_node* buckets[1];
	struct lwc_hashset_node node;
	bool initialized;

	initialized = lwc_hashtable_init(&table, buckets, 1);
	assert(initialized);

	lwc_hashtable_link(&table, 1, &node);
}

/* The occupied root link in [A] must not be overwritten with B. */
static void test_avltree_occupied_link(void) {
	struct lwc_avltree tree = {0};
	struct lwc_avltree_node a;
	struct lwc_avltree_node b;

	lwc_avltree_insert(&tree, NULL, &tree.root, &a);

	lwc_avltree_insert(&tree, NULL, &tree.root, &b);
}

/* A valid empty child link still requires a parent in the destination tree. */
static void test_rbtree_foreign_parent(void) {
	struct lwc_rbtree first = {0};
	struct lwc_rbtree second = {0};
	struct lwc_rbtree_node a;
	struct lwc_rbtree_node b;

	lwc_rbtree_insert(&first, NULL, &first.root, &a);

	lwc_rbtree_insert(&second, &a, &a.left, &b);
}

struct item {
	int key;
	struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(item_heap, struct item, node, LWC_KEY_INT_ASC(key))
#include <lwc/template.h>

/* A typed update must reject index 1 in a heap with only slot 0 occupied. */
static void test_heap_stale_index(void) {
	item_heap heap;
	struct lwc_heap_node* nodes[2];
	struct item a = { .key = 1 };
	bool initialized;
	bool inserted;

	initialized = item_heap_init(&heap, nodes, 2);
	assert(initialized);
	inserted = item_heap_insert(&heap, &a);
	assert(inserted);
	a.node.index = 1;

	item_heap_update(&heap, &a);
}

#define LWC_TEMPLATE LWC_MEMPOOL(int_pool, int)
#include <lwc/template.h>

/* Freeing B twice must fail even when A precedes B in the free list. */
static void test_mempool_double_free(void) {
	int_pool pool;
	int_pool_block blocks[2];
	int* a;
	int* b;
	bool initialized;

	initialized = int_pool_init(&pool, blocks, 2);
	assert(initialized);
	a = int_pool_alloc(&pool);
	b = int_pool_alloc(&pool);
	assert(a == &blocks[0].item);
	assert(b == &blocks[1].item);
	int_pool_free(&pool, b);
	int_pool_free(&pool, a);

	int_pool_free(&pool, b);
}

#ifdef LWC_ENABLE_ALLOCATOR
/* Equal text at a different address must not release the table's string. */
static void test_strintern_foreign_release(void) {
	struct lwc_strintern table;
	struct lwc_avltree buckets[1];
	const char* value;
	bool initialized;

	initialized = lwc_strintern_init(&table, buckets, 1);
	assert(initialized);
	value = lwc_strintern_acquire(&table, "a");
	assert(value != NULL);

	lwc_strintern_release(&table, "a");
}
#endif

int main(int argc, char** argv) {
	if(argc != 2)
		return 1;

	if(strcmp(argv[1], "queue_output_in_array") == 0) {
		test_queue_output_in_array();
	} else if(strcmp(argv[1], "hashmap_missing_buckets") == 0) {
		test_hashmap_missing_buckets();
	} else if(strcmp(argv[1], "hashmap_output_in_entry") == 0) {
		test_hashmap_output_in_entry();
	} else if(strcmp(argv[1], "linkedlist_duplicate") == 0) {
		test_linkedlist_duplicate();
	} else if(strcmp(argv[1], "linkedlist_foreign_remove") == 0) {
		test_linkedlist_foreign_remove();
	} else if(strcmp(argv[1], "forwardlist_foreign_position") == 0) {
		test_forwardlist_foreign_position();
	} else if(strcmp(argv[1], "hashset_duplicate") == 0) {
		test_hashset_duplicate();
	} else if(strcmp(argv[1], "hashtable_invalid_index") == 0) {
		test_hashtable_invalid_index();
	} else if(strcmp(argv[1], "tree_detached_parent") == 0) {
		test_tree_detached_parent();
	} else if(strcmp(argv[1], "avltree_occupied_link") == 0) {
		test_avltree_occupied_link();
	} else if(strcmp(argv[1], "rbtree_foreign_parent") == 0) {
		test_rbtree_foreign_parent();
	} else if(strcmp(argv[1], "heap_stale_index") == 0) {
		test_heap_stale_index();
	} else if(strcmp(argv[1], "mempool_double_free") == 0) {
		test_mempool_double_free();
#ifdef LWC_ENABLE_ALLOCATOR
	} else if(strcmp(argv[1], "strintern_foreign_release") == 0) {
		test_strintern_foreign_release();
#endif
	} else {
		return 1;
	}

	return 0;
}
