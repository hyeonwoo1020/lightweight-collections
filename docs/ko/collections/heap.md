# 이진 힙

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [노드 수명](../memory.md#노드-수명) · [동적 저장 공간](../templates.md#동적-저장-공간) · [`heap.h`](../../../include/lwc/heap.h) · [English](../../collections/heap.md)

```c
#include <lwc/heap.h>

struct timer {
    unsigned int deadline;
    struct lwc_heap_node node;
};

#define LWC_TEMPLATE LWC_HEAP(timer_heap, struct timer, node, LWC_KEY_UINT_ASC(deadline))
#include <lwc/template.h>
```

- **저장 방식** — 호출자가 `struct lwc_heap_node* nodes[3]`처럼 노드 포인터 배열을 준비합니다. 배열 길이가 힙의 최대 항목 수이며, 사용 중에는 배열의 주소를 유지합니다. 각 내장 노드는 자신의 배열 인덱스를 저장합니다.
- **우선순위** — `LWC_KEY_UINT_ASC(deadline)`은 만료 시각이 가장 이른 타이머부터 꺼내는 최소 힙을, `LWC_KEY_UINT_DESC(deadline)`은 가장 늦은 타이머부터 꺼내는 최대 힙을 만듭니다. 우선순위가 같은 항목을 여러 개 넣을 수 있으며, 꺼낼 때 삽입 순서는 보장하지 않습니다.
- **순회** — `LWC_FOREACH`는 사용 중인 배열 칸을 인덱스 순서로 방문합니다. 힙을 변경하면 반복자가 무효화됩니다. 우선순위 순으로 처리하려면 `pop`을 반복 호출합니다.

| 호출 | 동작 |
|---|---|
| `timer_heap_init(&heap, nodes, 3)` | 배열이 `NULL`이거나 용량이 0이면 `false` 반환. 성공하면 빈 힙으로 초기화하고 `true` 반환 |
| `timer_heap_insert(&heap, &timer)` | 삽입 성공 시 `true` 반환. 힙이 가득 차면 힙과 타이머를 그대로 두고 `false` 반환 |
| `timer_heap_get_top(&heap)`, `timer_heap_pop(&heap)` | 가장 일찍 만료되는 타이머를 반환하며 `pop`은 해당 타이머를 힙에서 제거. 빈 힙이면 둘 다 `NULL` 반환 |
| `timer_heap_remove(&heap, &timer)` | 힙에 등록된 특정 타이머 취소 |
| `timer_heap_update(&heap, &timer)` | 힙에 등록된 타이머 하나의 만료 시각을 변경한 직후 호출해 힙 순서 복원 |
| `timer_heap_clear(&heap)` | 항목 수만 0으로 초기화. 배열에 남은 포인터와 노드의 이전 인덱스는 재삽입 전까지 사용 금지 |

**[타이머 예제](../../../examples/src/heap.c)** — `sample`, `send`, `retry`의 만료 시각을 각각 10ms, 30ms, 20ms로 등록합니다. `retry`를 5ms로 앞당기고 `send`를 취소하면 `retry`, `sample` 순서로 꺼낼 수 있습니다. 같은 두 타이머를 최대 힙에 넣으면 `sample`, `retry` 순서로 꺼낼 수 있습니다.

**기본 API** — `lwc_heap_insert`, `lwc_heap_remove`, `lwc_heap_update`, `lwc_heap_pop`의 마지막 인자로 노드 비교 함수를 전달합니다. 첫 번째 노드의 우선순위가 더 높으면 음수, 같으면 0, 더 낮으면 양수를 반환합니다. 같은 힙에는 항상 동일한 비교 순서를 사용합니다.

**시간 복잡도** — 키 비교가 O(1)이면 삽입, 삭제, 최상위 항목 꺼내기, 우선순위 변경은 최악의 경우에도 O(log n)입니다. 초기화, 비우기, 최상위 항목 조회, 항목 수와 용량 조회, 빈 힙과 가득 찬 힙 확인은 O(1)입니다. 전체 순회는 O(n)입니다.
