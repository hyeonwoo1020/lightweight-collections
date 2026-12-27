/**
 * @file
 * @brief Checks hash table collisions, lookups and traversal against insertion order.
 */
#include <lwc/hashtable.h>

#undef NDEBUG
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

enum { BUCKET_COUNT = 5, KEY_COUNT = 32 };

struct item {
	int key;
	struct lwc_hashtable_node node;
};

#define LWC_TEMPLATE LWC_HASHTABLE(item_table, struct item, node, LWC_KEY_INT(key))
#include <lwc/template.h>

/* Read the active keys newest first for each bucket. Inserting [1, 2, 6] gives [6, 1] then [2]. */
static void check_table(const item_table* table, struct item* items, const int* order, size_t count) {
	struct item* expected[KEY_COUNT] = {0};
	struct lwc_hashtable_node** link;
	item_table_iter iter;
	struct item* item;
	size_t i;
	int bucket;
	int key;

	assert(item_table_get_count(table) == count);
	assert(item_table_is_empty(table) == (count == 0));
	item_table_get_iter(table, &iter);
	for(bucket = 0; bucket < BUCKET_COUNT; bucket++) {
		link = &table->table.buckets[bucket];
		for(i = count; i > 0; i--) {
			key = order[i - 1];
			if(key % BUCKET_COUNT != bucket)
				continue;

			expected[key] = &items[key];
			assert(items[key].key == key);
			assert(*link == &items[key].node);
			assert(items[key].node.prev_next == link);
			link = &items[key].node.next;

			item = item_table_iter_next(&iter);
			assert(item == expected[key]);
		}

		assert(*link == NULL);
	}

	item = item_table_iter_next(&iter);
	assert(item == NULL);
	for(key = 0; key < KEY_COUNT; key++) {
		assert(item_table_find(table, key) == expected[key]);
	}
}

/* Reuse detached items and try duplicate keys with a separate, unlinked node. */
int main(void) {
	item_table table;
	struct lwc_hashtable_node* buckets[BUCKET_COUNT];
	struct item items[KEY_COUNT] = {0};
	struct item duplicate = {0};
	int order[KEY_COUNT] = {0};
	size_t count = 0;
	size_t index;
	size_t i;
	int step;
	int key;
	int action;
	bool initialized;
	bool inserted;

	initialized = item_table_init(&table, buckets, BUCKET_COUNT);
	assert(initialized);
	check_table(&table, items, order, count);

	srand(42);
	for(step = 0; step < 10000; step++) {
		key = rand() % KEY_COUNT;
		action = rand() % 64;
		for(index = 0; index < count; index++) {
			if(order[index] == key)
				break;
		}

		if(action == 0) {
			item_table_clear(&table);
			count = 0;
		} else if(index == count) {
			items[key].key = key;
			inserted = item_table_insert(&table, &items[key]);
			assert(inserted);
			order[count++] = key;
		} else if(action < 32) {
			duplicate.key = key;
			inserted = item_table_insert(&table, &duplicate);
			assert(!inserted);
			assert(duplicate.key == key);
			assert(duplicate.node.next == NULL);
			assert(duplicate.node.prev_next == NULL);
		} else {
			item_table_remove(&table, &items[key]);
			assert(items[key].node.next == NULL);
			assert(items[key].node.prev_next == NULL);
			for(i = index + 1; i < count; i++) {
				order[i - 1] = order[i];
			}

			count--;
		}

		check_table(&table, items, order, count);
	}

	return 0;
}
