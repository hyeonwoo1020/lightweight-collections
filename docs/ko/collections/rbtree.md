# 레드 블랙 트리

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [노드 수명](../memory.md#노드-수명) · [`rbtree.h`](../../../include/lwc/rbtree.h) · [English](../../collections/rbtree.md)

```c
#include <lwc/rbtree.h>

struct item {
    unsigned int key;
    struct lwc_rbtree_node node;
};

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, node, LWC_KEY_UINT_ASC(key))
#include <lwc/template.h>
```

- **저장 방식** — `item_tree_init(&tree)`로 빈 트리를 초기화합니다. 트리는 루트 포인터와 항목 수를 저장하고, 각 내장 노드는 부모·자식 포인터와 색상을 저장합니다.
- **키** — 모든 [기본 키](hashset.md#기본-키)를 지원합니다. 키를 변경하려면 항목을 먼저 제거하고 변경 후 다시 삽입합니다.
- **사용자 정의 순서** — 트리만 사용하면 `LWC_KEY_ORDERED(type, member, compare_fn)`을, 해시 집합과 키 정의를 공유하면 [`LWC_KEY_CUSTOM`](hashset.md#사용자-정의-키)을 사용합니다.
- **검색 순서** — 키의 대소 관계는 비교 함수가 정합니다. 숫자를 내림차순으로 정렬하면 `find_less`는 검색 키보다 큰 수 중 가장 작은 수를 가진 항목을 반환합니다.
- **순회** — `LWC_FOREACH`는 키 순서대로 항목을 방문합니다. 현재 항목은 삭제할 수 있습니다. 그 외의 구조 변경은 [반복자를 무효화합니다](../templates.md#반복자-무효화).

| 호출 | 동작 |
|---|---|
| `item_tree_insert(&tree, &one)` | 삽입 성공 시 `true` 반환. 키가 중복되면 기존 항목을 유지하고 `false` 반환 |
| `item_tree_remove(&tree, &one)` | 지정한 항목의 연결을 해제하고 트리 균형 조정 |
| `item_tree_find(&tree, key)` | 키가 일치하는 항목 또는 `NULL` 반환 |
| `item_tree_find_less(&tree, key)` | 키가 `key`보다 작은 마지막 항목 또는 `NULL` 반환 |
| `item_tree_find_less_equal(&tree, key)` | 키가 `key` 이하인 마지막 항목 또는 `NULL` 반환 |
| `item_tree_find_greater_equal(&tree, key)` | 키가 `key` 이상인 첫 항목 또는 `NULL` 반환 |
| `item_tree_find_greater(&tree, key)` | 키가 `key`보다 큰 첫 항목 또는 `NULL` 반환 |
| `item_tree_get_first(&tree)`, `item_tree_get_last(&tree)` | 첫 항목 또는 마지막 항목 반환. 빈 트리이면 `NULL` 반환 |
| `item_tree_get_prev(&one)`, `item_tree_get_next(&one)` | 이전 또는 다음 항목 반환. 해당 항목이 없으면 `NULL` 반환 |

**[범위 검색 예제](../../../examples/basic/src/rbtree.c)** — `3, 1, 4, 2`를 삽입합니다. `[2, 3]` 범위를 조회하려면 `find_greater_equal(2)`부터 `get_next`로 이동하면서 `find_greater(3)` 직전까지 방문합니다. 결과는 `2`, `3`이고 `4`에서 멈춥니다. 내림차순에서는 `find_greater_equal(3)`부터 `find_greater(2)` 직전까지 방문하면 `3`, `2` 순서로 조회됩니다.

**기본 API** — `parent = NULL`, `link = &tree.root`로 시작합니다. `*link`가 `NULL`이 아닌 동안 `parent = *link`로 갱신하고 키를 비교합니다. 중복 키는 거부하고, 비교 결과에 따라 `&parent->left` 또는 `&parent->right`로 이동합니다. 빈 위치에서 `lwc_rbtree_insert(&tree, parent, link, node)`를 호출합니다.

**최악 시간 복잡도** — 키 비교가 O(1)이면 삽입, 삭제, 검색, 경계 조회, 개별 항목 이동은 O(log n)입니다. 경계를 찾아 연속된 항목 k개를 방문하는 데 O(log n + k), 전체 순회에 O(n)이 걸립니다. 초기화, 비우기, 항목 수 조회, 빈 트리 확인은 O(1)입니다.
