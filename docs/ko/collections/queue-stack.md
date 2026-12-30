# 큐와 스택

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [동적 저장 공간](../templates.md#동적-저장-공간) · [`queue.h`](../../../include/lwc/queue.h) · [`stack.h`](../../../include/lwc/stack.h) · [English](../../collections/queue-stack.md)

```c
#include <lwc/queue.h>
#include <lwc/stack.h>

struct item {
    int value;
};

#define LWC_TEMPLATE LWC_QUEUE(item_queue, struct item*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_STACK(item_stack, struct item*)
#include <lwc/template.h>
```

큐는 원형 배열을 사용합니다. 스택은 배열의 첫 칸부터 항목을 연속으로 저장하며, 비어 있지 않을 때 맨 위 항목은 `items[count - 1]`에 있습니다. 예제에서는 큐에 `struct item* items[2]`를, 스택에 `struct item* items[3]`을 각각 준비합니다. 1 이상의 모든 용량을 지원하며 배열의 모든 칸을 사용할 수 있습니다.

| 연산 | FIFO 큐 | LIFO 스택 |
|---|---|---|
| `push` | 큐의 뒤에 추가 | 스택의 맨 위에 추가 |
| `pop` | 가장 먼저 넣은 항목 제거 | 가장 나중에 넣은 항목 제거 |
| 삭제 없이 조회 | `get_first`, `get_last` | `get_top` |
| `LWC_FOREACH` | 먼저 넣은 항목부터 순회 | 맨 위에서 아래로 순회 |

- **초기화** — `item_queue_init(&queue, items, 2)`로 용량이 2인 빈 큐를 초기화합니다. 큐와 스택 모두 배열이 `NULL`이거나 용량이 0이면 기존 상태를 유지하고 `false`를 반환합니다.
- **소유권** — 사용 중인 배열의 주소를 유지합니다. 포인터를 저장할 때는 해당 항목을 모두 제거할 때까지 객체를 유지합니다. 같은 포인터와 널 포인터도 여러 번 넣을 수 있습니다.
- **경계 조건** — 가득 차면 `push`가 `false`를 반환합니다. 비어 있으면 `pop`과 원소 조회 함수는 모두 `false`를 반환하고 출력값을 그대로 둡니다.
- **상태 관리** — 두 자료구조 모두 `get_count`, `get_capacity`, `is_empty`, `is_full`을 제공합니다. `clear`는 배열 내용을 그대로 두고 자료구조를 비웁니다.
- **순회** — 슬롯의 값을 바꿔도 순회를 계속할 수 있습니다. `push`나 `pop`이 성공하거나 `clear`를 호출하면 [반복자가 무효화됩니다](../templates.md#반복자-무효화). 전체 순회는 O(n), 개별 연산은 O(1)입니다.

**[큐 삽입 재시도](../../../examples/basic/src/queue.c)** — 용량이 2인 큐에 `1`과 `2`를 넣으면 `3`을 넣을 자리가 없습니다. `1`을 꺼낸 뒤 `3`을 다시 넣으면 `pop`으로 `2`, `3`을 순서대로 꺼낼 수 있습니다.

**[스택 맨 위 항목 조회](../../../examples/basic/src/stack.c)** — `1`, `2`, `3`을 차례로 넣습니다. `get_top`으로 맨 위의 `3`을 조회해도 스택은 그대로입니다. `pop`을 반복하면 `3`, `2`, `1` 순서로 꺼냅니다.
