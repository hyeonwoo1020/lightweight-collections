# AVL 트리

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [노드 수명](../memory.md#노드-수명) · [`avltree.h`](../../../include/lwc/avltree.h) · [English](../../collections/avltree.md)

```c
#include <lwc/avltree.h>

struct item {
    unsigned int key;
    struct lwc_avltree_node node;
};

#define LWC_TEMPLATE LWC_AVLTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **API** — 생성되는 `item_tree_*` 함수와 키 정의, 순회 규칙은 [레드 블랙 트리](rbtree.md)와 같습니다. `LWC_FOREACH` 순회 중 현재 항목을 삭제할 수 있습니다. 기본 API의 접두사는 `lwc_avltree_*`입니다.
- **균형** — 각 노드는 부모·자식 포인터와 균형값을 저장합니다. 균형값은 오른쪽 서브트리 높이에서 왼쪽 서브트리 높이를 뺀 값입니다. 삽입이나 삭제를 마치면 모든 노드의 균형값은 −1, 0, 1 중 하나입니다.
- **복잡도** — 키 비교가 O(1)이면 삽입, 삭제, 검색은 최악의 경우에도 O(log n)입니다. 삽입과 삭제는 부모 포인터를 따라가며 O(1)의 추가 공간을 사용합니다. 전체 순회는 O(n)입니다.

**[점수별 등급 조회 예제](../../../examples/src/avltree.c)** — 브론즈, 실버, 골드의 최소 점수를 각각 0점, 100점, 200점으로 등록합니다. 150점에서 `find_less_equal`로 현재 등급인 실버를, `find_greater`로 50점을 더 얻으면 도달할 골드를 찾습니다. 내림차순에서는 `find_greater_equal(150)`로 실버를 찾고, 전체 순회 시 골드, 실버, 브론즈 순서로 방문합니다.
