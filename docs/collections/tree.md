# N-ary tree

[All collections](../../README.md#collections) · [Node lifetime](../memory.md#node-lifetime) · [`tree.h`](../../include/lwc/tree.h) · [한국어](../ko/collections/tree.md)

```c
#include <lwc/tree.h>

struct device {
    const char* name;
    struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(device_tree, struct device, node)
#include <lwc/template.h>
```

The tree stores one root pointer. Each node stores its parent, first and last children, and previous and next siblings. A parent may have any number of children in caller-defined order.

1. Initialize the tree with `device_tree_init(&tree)`. Initialize each new node with `{0}` or `device_tree_init_node(&item)`.
2. Set the root with `device_tree_set_root(&tree, &board)`. Append a child with `device_tree_add_last_child(&tree, &board, &bus)`.
3. To move the bus and all its devices, call `device_tree_detach(&tree, &bus)`, then attach `bus` to a parent in the destination tree or set it as the root of an empty tree. Reinitializing `bus` would discard its child links.

| Operation | Behavior | Time |
|---|---|---|
| `set_root` | Accept a detached node or subtree in an empty tree. | O(1) |
| `add_first_child`, `add_last_child` | Prepend or append a child to the specified parent. | O(1) |
| `insert_before`, `insert_after` | Insert a sibling next to the specified child. | O(1) |
| `detach` | Unlink the whole subtree. Detaching the root empties the tree. | O(1) |
| `get_root`, `get_parent`, `get_first_child`, `get_last_child`, `get_prev_sibling`, `get_next_sibling` | Return the requested item or `NULL` if absent. | O(1) |
| `is_empty`, `is_leaf` | Check for an empty tree or a node without children. | O(1) |
| `get_depth` | Count parent links to the root. The root has depth zero. | O(h) |
| `get_count` | Visit all n items, including the root. | O(n) |
| `clear` | Drop the root pointer and leave all links untouched. Reinitialize nodes before individual reuse. | O(1) |

- **Membership** — The parent, reference sibling or node to detach must belong to the specified tree. The caller must detach another tree's root before inserting it here. The library does not walk ancestors to verify membership.
- **Insertion** — Returns `false` without changes for an occupied root slot, a sibling of the root, or an incoming node that has a parent or is already this tree's root.
- **Traversal** — `LWC_FOREACH` visits parents before children. For postorder, call `device_tree_get_postorder_iter(&tree, &iter)` and advance with `device_tree_iter_next(&iter)`. Only postorder permits detaching the current item. Other structural changes invalidate iterators.
- **Subtrees** — `device_tree_get_subtree_iter(&bus, LWC_TREE_PREORDER, &iter)` visits only the bus and its descendants. Use `LWC_TREE_POSTORDER` to visit the bus last. Both orders visit children from first to last in O(n) time and O(1) extra space for n visited items, without recursion.

**[Device hierarchy example](../../examples/src/tree.c)** — Start devices in the order `board → i2c → sensor → spi → flash`. Stop and detach them in the order `sensor → i2c → flash → spi → board`.
