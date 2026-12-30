# 링 버퍼

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [동적 저장 공간](../templates.md#동적-저장-공간) · [`ringbuffer.h`](../../../include/lwc/ringbuffer.h) · [English](../../collections/ringbuffer.md)

링 버퍼는 원형 배열에 가장 최근 항목들을 유지합니다. [두 칸짜리 링 버퍼 예제](../../../examples/src/ringbuffer.c)에서 `[0, 10]`에 `20`을 넣으면 `[10, 20]`이 남습니다. `[connect, send]`에 `close`를 넣으면 `connect`를 덮어쓰고 `[send, close]`가 남습니다.

```c
#include <lwc/ringbuffer.h>

struct event {
    const char* name;
};

#define LWC_TEMPLATE LWC_RINGBUFFER(event_buffer, struct event*)
#include <lwc/template.h>
```

`struct event* items[2]`를 준비해 `event_buffer_init(&buffer, items, 2)`를 호출합니다. 1 이상의 모든 용량을 지원합니다. 배열이 `NULL`이거나 용량이 0이면 기존 상태를 유지하고 `false`를 반환합니다.

`push`는 항상 새 항목을 삽입하고 **가장 오래된 항목을 덮어썼는지**를 반환합니다. 덮어쓴 값이 필요 없으면 마지막 인자로 `NULL`을 전달합니다.

| 연산 | 동작 |
|---|---|
| `push(&buffer, item, &evicted)` | 가득 찼으면 가장 오래된 값을 `evicted`에 복사하고 새 값으로 덮어쓴 뒤 `true`를 반환합니다. 빈칸이 있으면 새 항목을 추가하고 `evicted`를 그대로 둔 채 `false`를 반환합니다. |
| `pop(&buffer, &item)` | 가장 오래된 값을 꺼내 `item`에 저장하고 `true`를 반환합니다. 비어 있으면 `item`을 그대로 두고 `false`를 반환합니다. 값이 필요 없으면 `NULL`을 전달합니다. |
| `get_first`, `get_last`, `get_at` | 가장 오래된 값, 최신 값, 지정한 인덱스의 값을 각각 출력 변수에 복사하고 `true` 반환. 가장 오래된 항목의 인덱스는 0이며 원소가 없거나 출력 인자가 `NULL`이면 `false` 반환 |
| `get_count`, `get_capacity`, `is_empty`, `is_full` | 항목 수, 용량, 빈 상태, 가득 찬 상태 확인 |
| `clear` | 배열 내용을 그대로 두고 버퍼를 비움 |
| `LWC_FOREACH` | 가장 오래된 항목부터 최신 항목까지 순회. 버퍼를 변경하면 반복자가 무효화됨 |

사용 중에는 배열의 주소를 유지합니다. 같은 포인터를 여러 번 넣을 수 있으므로 덮어쓴 포인터가 버퍼에 남아 있을 수 있습니다. 마지막으로 남은 포인터가 제거될 때까지 항목을 유지합니다. 개별 연산은 O(1), 전체 순회는 O(n)입니다.
