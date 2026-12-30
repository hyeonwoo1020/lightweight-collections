# Red-black tree

[All collections](../../README.md#collections) · [Node lifetime](../memory.md#node-lifetime) · [`rbtree.h`](../../include/lwc/rbtree.h) · [한국어](../ko/collections/rbtree.md)

```c
#include <lwc/rbtree.h>

struct item {
    unsigned int key;
    struct lwc_rbtree_node node;
};

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **Storage** — Initialize an empty tree with `item_tree_init(&tree)`. The tree stores a root pointer and a count. Each embedded node stores its parent, children and color.
- **Keys** — All [built-in keys](hashset.md#built-in-keys) work with trees. Remove an item before changing its key, then reinsert it.
- **Custom order** — Use `LWC_KEY_ORDERED(type, member, compare_fn)` for a tree alone or [`LWC_KEY_CUSTOM`](hashset.md#custom-keys) to share a key definition with a hash set.
- **Search order** — The key comparator defines “less” and “greater”. In descending numeric order, `find_less` returns the nearest larger number.
- **Traversal** — `LWC_FOREACH` visits items in key order. You may remove the current item. Other structural changes [invalidate the iterator](../templates.md#iterator-invalidation).

| Call | Behavior |
|---|---|
| `item_tree_insert(&tree, &one)` | Returns `true` on insertion. Equal keys return `false` and leave the original item in place. |
| `item_tree_remove(&tree, &one)` | Unlinks the specified item and rebalances the tree. |
| `item_tree_find(&tree, key)` | Returns the matching item or `NULL`. |
| `item_tree_find_less(&tree, key)` | Returns the last item with a key < `key`, or `NULL`. |
| `item_tree_find_less_equal(&tree, key)` | Returns the last item with a key ≤ `key`, or `NULL`. |
| `item_tree_find_greater_equal(&tree, key)` | Returns the first item with a key ≥ `key`, or `NULL`. |
| `item_tree_find_greater(&tree, key)` | Returns the first item with a key > `key`, or `NULL`. |
| `item_tree_get_first(&tree)`, `item_tree_get_last(&tree)` | Return the first or last item, or `NULL` if empty. |
| `item_tree_get_prev(&one)`, `item_tree_get_next(&one)` | Return the previous or next item, or `NULL` at the boundary. |

**[Range search](../../examples/basic/src/rbtree.c)** — Insert `3, 1, 4, 2`. To visit keys in `[2, 3]`, start at `find_greater_equal(2)` and follow `get_next` until reaching `find_greater(3)`. This visits `2` and `3` and stops before `4`. In descending order, start at `find_greater_equal(3)` and stop before `find_greater(2)` to visit `3` then `2`.

**Base API** — Start with `parent = NULL` and `link = &tree.root`. While `*link` is non-NULL, set `parent = *link`, compare keys, reject duplicates and choose `&parent->left` or `&parent->right` as the next link. At the empty link, call `lwc_rbtree_insert(&tree, parent, link, node)`.

**Worst-case time** — With constant-time comparisons, insertion, removal, lookup, bounds and individual navigation steps take O(log n). Visiting k consecutive items starting at a bound takes O(log n + k). A full traversal takes O(n). Initialization, clearing, counting and checking for emptiness take O(1).
