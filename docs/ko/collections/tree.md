# 일반 트리

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [노드 수명](../memory.md#노드-수명) · [`tree.h`](../../../include/lwc/tree.h) · [English](../../collections/tree.md)

```c
#include <lwc/tree.h>

struct item {
    int value;
    struct lwc_tree_node node;
};

#define LWC_TEMPLATE LWC_TREE(item_tree, struct item, node)
#include <lwc/template.h>
```

트리는 루트 포인터 하나만 저장합니다. 각 노드는 부모, 첫 자식과 마지막 자식, 이전 형제와 다음 형제를 가리키는 포인터를 저장합니다. 자식 수에는 제한이 없으며 호출자가 순서를 정합니다.

1. `item_tree_init(&tree)`로 트리를 초기화합니다. 새 노드는 `{0}` 또는 `item_tree_init_node(&one)`으로 초기화합니다.
2. `item_tree_set_root(&tree, &one)`으로 `one`을 루트로 지정하고 `item_tree_add_last_child(&tree, &one, &two)`로 `two`를 자식으로 추가합니다.
3. `two`와 그 자손을 함께 옮길 때는 `item_tree_detach(&tree, &two)`로 분리한 뒤 대상 트리의 부모에 붙이거나 빈 트리의 루트로 지정합니다. 이때 `two`의 노드를 다시 초기화하면 자식 링크가 사라집니다.

| 연산 | 동작 | 시간 복잡도 |
|---|---|---|
| `set_root` | 빈 트리에 분리된 노드나 서브트리를 루트로 지정 | O(1) |
| `add_first_child`, `add_last_child` | 지정한 부모의 첫 자식 또는 마지막 자식으로 삽입 | O(1) |
| `insert_before`, `insert_after` | 기준 자식의 바로 앞이나 뒤에 형제로 삽입 | O(1) |
| `detach` | 자손을 포함한 서브트리 분리. 루트를 분리하면 빈 트리가 됨 | O(1) |
| `get_root`, `get_parent`, `get_first_child`, `get_last_child`, `get_prev_sibling`, `get_next_sibling` | 해당 항목을 반환하고 없으면 `NULL` 반환 | O(1) |
| `is_empty`, `is_leaf` | 빈 트리인지 또는 자식이 없는 노드인지 확인 | O(1) |
| `get_depth` | 부모 링크를 따라 루트까지의 깊이 계산. 루트의 깊이는 0 | O(h) |
| `get_count` | 루트를 포함한 전체 항목 n개를 순회해 개수 계산 | O(n) |
| `clear` | 루트 포인터만 초기화하고 노드 링크는 그대로 유지. 노드를 개별 재사용할 때는 다시 초기화 | O(1) |

- **소속** — 부모, 기준 형제, 분리할 항목은 지정한 트리에 속해야 합니다. 다른 트리의 루트를 삽입하려면 먼저 원래 트리에서 분리합니다. 소속 확인을 위해 조상 노드를 순회하지 않으므로 호출자가 이 조건을 지켜야 합니다.
- **삽입** — 빈 트리가 아닌 곳에 루트를 지정하거나 루트에 형제를 추가하면 변경 없이 `false`를 반환합니다. 삽입할 항목에 이미 부모가 있거나 해당 트리의 루트인 경우도 같습니다.
- **순회** — `LWC_FOREACH`는 부모를 먼저 방문하는 전위 순회입니다. 후위 순회는 `item_tree_get_postorder_iter(&tree, &iter)`로 시작해 `item_tree_iter_next(&iter)`로 진행합니다. 후위 순회에서만 현재 항목을 분리할 수 있습니다. 그 외의 구조 변경은 반복자를 무효화합니다.
- **서브트리** — `item_tree_get_subtree_iter(&two, LWC_TREE_PREORDER, &iter)`로 `two`와 그 자손만 방문합니다. `LWC_TREE_POSTORDER`를 지정하면 `two`를 마지막에 방문합니다. 두 방식 모두 자식을 첫 번째부터 차례로 방문하며 재귀 호출 없이 항목 n개에 O(n) 시간과 O(1) 추가 공간을 사용합니다.

**[순회 순서](../../../examples/basic/src/tree.c)** — 루트 `1`의 자식은 `2`와 `3`입니다. `2`의 자식은 `4`이고 `3`의 자식은 `5`입니다. 전위 순회에서는 `1 → 2 → 4 → 3 → 5` 순서로 방문합니다. 후위 순회에서는 `4 → 2 → 5 → 3 → 1` 순서로 방문하면서 각 노드를 분리합니다.
