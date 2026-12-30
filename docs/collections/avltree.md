# AVL tree

[All collections](../../README.md#collections) · [Node lifetime](../memory.md#node-lifetime) · [`avltree.h`](../../include/lwc/avltree.h) · [한국어](../ko/collections/avltree.md)

```c
#include <lwc/avltree.h>

struct item {
    unsigned int key;
    struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **API** — The generated `item_tree_*` functions, key definitions and traversal rules match the [red-black tree](rbtree.md). You may remove the current item during `LWC_FOREACH`. The base API uses the `lwc_avltree_*` prefix.
- **Balance** — Each node stores its parent, children and a signed balance factor (right subtree height minus left subtree height). After insertion or removal, the factor is −1, 0 or 1 at every node.
- **Cost** — With constant-time comparisons, insertion, removal and lookup take O(log n) worst-case time. Updates follow parent links and use O(1) extra space. A full traversal takes O(n) time.

**[Finding neighboring keys](../../examples/basic/src/avltree.c)** — Insert `1`, `2` and `4`. In ascending order, `find_less_equal(3)` finds `2` and `find_greater(3)` finds `4`. In descending order, traversal visits `4 → 2 → 1`, so `find_greater_equal(3)` finds `2`, the first key at or below `3`.
