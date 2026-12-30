# 단일 연결 리스트

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [노드 수명](../memory.md#노드-수명) · [`forwardlist.h`](../../../include/lwc/forwardlist.h) · [English](../../collections/forwardlist.md)

```c
#include <lwc/forwardlist.h>

struct item {
    int value;
    struct lwc_forwardlist_node node;
};

#define LWC_TEMPLATE LWC_FORWARDLIST(item_list, struct item, node)
#include <lwc/template.h>
```

- **저장 방식** — 각 내장 노드에는 `next` 포인터 하나만 저장합니다. 리스트는 `head`, `tail`, `count`를 관리합니다.
- **기준 항목** — `insert_after`와 `remove_after`의 기준 항목은 대상 리스트에 속해야 합니다.
- **순회** — `LWC_FOREACH`는 맨 앞부터 차례로 항목을 방문합니다. 현재 항목은 삭제할 수 있습니다. 순회를 이어갈 때까지 다음 항목의 연결과 메모리를 유지합니다.

| 연산 | 동작 | 최악 시간 복잡도 |
|---|---|---|
| `init`, `clear` | 양 끝 포인터와 항목 수를 초기화하고 기존 노드의 링크는 그대로 유지 | O(1) |
| `add_first`, `add_last` | 맨 앞이나 뒤에 삽입 | O(1) |
| `insert_after` | 기준 항목 바로 뒤에 삽입 | O(1) |
| `remove_first` | 첫 항목을 삭제하고 반환. 빈 리스트이면 `NULL` 반환 | O(1) |
| `remove_after` | 기준 항목의 다음 항목을 삭제하고 반환. 기준 항목이 마지막이면 `NULL` 반환 | O(1) |
| `remove` | 지정한 항목을 찾아 삭제. 해당 항목이 없으면 리스트 유지 | O(n) |
| `get_first`, `get_last`, `get_next` | 첫 항목, 마지막 항목 또는 다음 항목을 반환. 해당 항목이 없으면 `NULL` 반환 | O(1) |
| `get_count`, `is_empty` | 항목 수 조회 또는 빈 리스트 확인 | O(1) |

**[다음 항목 삭제와 삽입](../../../examples/basic/src/forwardlist.c)** — `1 → 2 → 4`에서 `item_list_remove_after(&list, &one)`으로 `2`를 삭제합니다. `item_list_insert_after(&list, &one, &three)`로 `1` 뒤에 `3`을 삽입합니다. `item_list_remove_first`를 반복 호출하면 `1 → 3 → 4` 순서로 꺼냅니다.
