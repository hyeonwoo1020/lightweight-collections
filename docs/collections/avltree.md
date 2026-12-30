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

**[Score thresholds](../../examples/src/avltree.c)** — Insert Bronze at 0, Silver at 100 and Gold at 200. For a score of 150, `find_less_equal` returns Silver and `find_greater` returns Gold, 50 points away. In descending order, `find_greater_equal(150)` finds Silver and traversal visits Gold, Silver and Bronze.
