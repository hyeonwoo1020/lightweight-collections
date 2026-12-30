# 덱과 배열 리스트

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [동적 저장 공간](../templates.md#동적-저장-공간) · [`deque.h`](../../../include/lwc/deque.h) · [`arraylist.h`](../../../include/lwc/arraylist.h) · [English](../../collections/deque-arraylist.md)

```c
#include <lwc/arraylist.h>
#include <lwc/deque.h>

struct job {
    int id;
};

#define LWC_TEMPLATE LWC_DEQUE(job_deque, struct job*)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_ARRAYLIST(job_list, struct job*)
#include <lwc/template.h>
```

덱은 원형 배열에 항목을 저장합니다. 배열 리스트는 배열의 첫 칸부터 `count`개를 연속으로 사용합니다. 두 자료구조 모두 인덱스는 0부터 시작하며 용량은 고정됩니다.

- **저장 공간** — 자료구조마다 별도의 배열을 준비합니다. 예를 들어 작업 포인터 3개를 저장하려면 `struct job* items[3]`을 사용합니다. 사용 중에는 배열의 주소를 유지합니다. 같은 포인터를 여러 번 넣을 수 있으며, 마지막으로 남은 포인터를 제거할 때까지 항목을 유지합니다.
- **초기화** — `job_deque_init(&jobs, deque_items, 3)`과 `job_list_init(&list, list_items, 3)`은 각각 세 칸을 모두 사용할 수 있는 빈 자료구조를 만듭니다. 배열이 `NULL`이거나 용량이 0이면 기존 상태를 유지하고 `false`를 반환합니다.
- **삽입과 교체** — 성공하면 `true`를 반환합니다. 인덱스가 범위를 벗어나거나 가득 찬 상태에서 삽입하면 기존 상태를 유지하고 `false`를 반환합니다.
- **조회와 삭제** — `struct job* job`을 선언하고 `job_list_get_at(&list, 1, &job)`이나 `job_list_remove_at(&list, 1, &job)`을 호출하면 인덱스 1의 포인터를 `job`에 복사하고 `true`를 반환합니다. `remove_at`만 해당 원소를 삭제합니다. 인덱스가 범위를 벗어나면 두 함수 모두 `false`를 반환합니다.
- **상태 관리** — 두 자료구조 모두 `get_count`, `get_capacity`, `is_empty`, `is_full`을 제공합니다. `clear`는 배열 내용을 그대로 두고 자료구조를 비웁니다.
- **순회** — `LWC_FOREACH`는 첫 항목부터 마지막 항목까지 O(n)에 순회합니다. 자료구조를 변경하면 반복자가 무효화됩니다.

| 연산 | 덱 | 배열 리스트 | 최악 시간 복잡도 |
|---|---|---|---|
| 맨 앞에 삽입 | `push_first` | `add_first` | 덱 O(1), 배열 리스트 O(n) |
| 맨 뒤에 삽입 | `push_last` | `add_last` | O(1) |
| 첫 항목 삭제 | `pop_first` | `remove_first` | 덱 O(1), 배열 리스트 O(n) |
| 마지막 항목 삭제 | `pop_last` | `remove_last` | O(1) |
| 항목 조회 | `get_first`, `get_last`, `get_at` | `get_first`, `get_last`, `get_at` | O(1) |
| 0 이상 `count` 이하의 위치에 삽입 | — | `insert_at(&list, index, item)` | O(n), 맨 뒤는 O(1) |
| 기존 항목 교체, 가득 찬 경우에도 가능 | — | `set_at(&list, index, item)` | O(1) |
| 순서를 유지하며 삭제 | — | `remove_at(&list, index, &item)` | O(n) |
| 삭제한 자리에 마지막 항목 이동 | — | `swap_remove_at(&list, index, &item)` | O(1) |

**[작업 덱](../../../examples/src/deque.c)** — `sample`과 `log`를 맨 뒤에 추가한 뒤 `alarm`을 맨 앞에 추가합니다. `pop_last`로 `log`를 취소하고 `pop_first`를 두 번 호출하면 `alarm`, `sample` 순서로 작업을 꺼냅니다.

**[장치 배열 리스트](../../../examples/src/arraylist.c)** — `[led, fan, sensor, motor]`에서 인덱스 1을 삭제합니다. 첫 삭제에서는 `fan`을 받아 다시 넣고, 두 번째 삭제에서는 출력 인자에 `NULL`을 전달합니다. `remove_at`은 `[led, sensor, motor]`를, `swap_remove_at`은 `[led, motor, sensor]`를 남깁니다.
