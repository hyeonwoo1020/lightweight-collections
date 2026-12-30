# 비트맵

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [`bitmap.h`](../../../include/lwc/bitmap.h) · [English](../../collections/bitmap.md)

`LWC_BITMAP`은 헤더만으로 사용할 수 있습니다. 비트 수는 컴파일 시점에 결정되는 양의 정수 상수식으로 지정합니다. 각 객체는 `uint32_t` 배열인 `words`만 내장합니다. 구조체를 대입하면 배열 전체가 복사되어 두 객체를 독립적으로 사용할 수 있습니다.

```c
#include <lwc/bitmap.h>

#define LWC_TEMPLATE LWC_BITMAP(channel_flags, 10)
#include <lwc/template.h>

int main(void) {
    channel_flags active = LWC_BITMAP_TMPL_INITIALIZER;

    if(!channel_flags_set(&active, 9))
        return 1;

    return channel_flags_test(&active, 9) ? 0 : 1;
}
```

- **초기화** — `LWC_BITMAP_TMPL_INITIALIZER`로 선언하거나 `channel_flags_init(&active)`를 호출하면 모든 비트가 0이 됩니다. [채널 상태 저장 예제](../../../examples/basic/src/bitmap.c)에서는 9번 채널을 끄기 전에 비트맵을 복사해 이전 상태를 보관합니다.
- **개별 비트** — `set`은 비트를 1로, `unset`은 0으로 만들고 `flip`은 값을 반전합니다. 위 예제에서는 인덱스가 0부터 9 사이이면 이미 원하는 값인 경우에도 `true`를 반환합니다. 범위를 벗어나면 상태를 유지하고 `false`를 반환합니다. `test`는 유효한 인덱스의 비트가 1일 때만 `true`를 반환합니다.
- **저장 방식** — 0번 비트는 `words[0]`의 최하위 비트입니다. 배열을 직접 수정해도 마지막 워드의 미사용 상위 비트는 조회에서 제외됩니다. `clear`는 모든 비트를 0으로, `fill`은 유효한 비트를 1로, 미사용 비트를 0으로 만듭니다.
- **상태 조회** — `get_capacity`는 선언한 비트 수를, `get_count`는 1인 비트 수를 반환합니다. `is_empty`는 1인 비트를, `is_full`은 0인 비트를 발견하는 즉시 `false`를 반환합니다.
- **비트 수 계산** — GCC와 Clang은 비트 수 계산용 내장 함수를 사용합니다. x86과 x64에서는 컴파일 대상이 `POPCNT`를 지원할 때만 사용합니다. MSVC의 x86과 x64 빌드에서는 스레드별로 첫 호출 시 CPU의 `POPCNT` 지원 여부를 확인해 저장합니다. 내장 함수를 사용하지 않는 경우에는 SWAR 방식으로 계산합니다.
- **시간 복잡도** — 개별 비트 연산과 `get_capacity`는 O(1)입니다. 워드가 w개일 때 나머지 연산은 최악의 경우 O(w)입니다.
