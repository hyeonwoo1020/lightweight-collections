# 메모리 풀

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [`mempool.h`](../../../include/lwc/mempool.h) · [English](../../collections/mempool.md)

고정 용량 풀은 호출자가 준비한 버퍼를 같은 크기의 블록으로 나누어 할당합니다. 풀에는 첫 번째 빈 블록을 가리키는 포인터 하나만 저장합니다. 블록이 n개이면 `init`은 O(n), `alloc`, `free`, `is_empty`는 각각 O(1)입니다.

```c
#include <lwc/mempool.h>

struct item {
    int value;
};

#define LWC_TEMPLATE LWC_MEMPOOL(item_pool, struct item)
#include <lwc/template.h>

int main(void) {
    item_pool pool;
    item_pool_block blocks[2];
    struct item* item;

    if(!item_pool_init(&pool, blocks, 2))
        return 1;

    item = item_pool_alloc(&pool);
    if(item == NULL)
        return 1;

    item->value = 1;
    item_pool_free(&pool, item);
    return 0;
}
```

- **타입별 저장 공간** — 템플릿이 생성하는 `item_pool_block` 공용체는 항목과 연결 포인터에 필요한 크기와 정렬을 보장합니다. 포인터보다 작은 항목도 사용할 수 있습니다. `item_pool`은 `struct lwc_mempool`을 내장하고 `sizeof(item_pool_block)`을 블록 크기로 사용합니다.
- **바이트 버퍼** — 기본 API에서는 `struct lwc_mempool`과 최소 `block_size * capacity`바이트의 쓰기 가능한 버퍼를 준비하고 `lwc_mempool_init(&pool, buf, block_size, capacity)`를 호출합니다. 블록 크기는 최소 `sizeof(void*)`여야 합니다. 버퍼를 포인터 경계에 맞춰 정렬할 필요는 없습니다.
- **링크** — 두 API 모두 같은 구현을 사용합니다. `lwc` 라이브러리를 링크하거나 [`src/lwc_mempool.c`](../../../src/lwc_mempool.c)를 프로그램과 함께 컴파일합니다.
- **초기화** — `init`은 각 블록의 첫 `sizeof(void*)`바이트에 다음 블록의 주소를 기록해 배열 순서대로 연결합니다. 두 API 모두 버퍼가 `NULL`이거나 용량이 0이거나 전체 크기가 `SIZE_MAX`를 초과하면 풀과 버퍼를 변경하지 않고 `false`를 반환합니다.
- **할당** — `alloc`은 처음에는 배열 순서대로 블록을 할당하며 반환된 블록이 있으면 가장 최근에 반환한 블록부터 재사용합니다. 블록 내용은 초기화하지 않으며 빈 블록이 없으면 `NULL`을 반환합니다.
- **수명** — 사용 중에는 저장 공간의 주소를 유지합니다. 항목을 모든 자료구조에서 제거한 뒤 할당한 풀에 `free`로 한 번만 반환합니다. 반환 시 블록의 앞부분을 덮어씁니다. `free`에 `NULL`을 전달하면 아무 동작도 하지 않습니다.
- **재초기화** — 모든 항목을 다른 자료구조에서 제거한 뒤 같은 인자로 `init`을 다시 호출합니다. 기존 할당은 모두 무효화되며 다음 할당은 첫 블록부터 시작합니다. 무효화된 포인터는 `free`에 전달하면 안 됩니다.
- **상태 조회** — 가용 블록이 하나도 남지 않으면 `is_empty`가 참입니다. 할당 개수가 필요하면 호출자가 직접 관리합니다.

**[블록 재사용 예제](../../../examples/basic/src/mempool.c)** — `one`과 `two`에 두 블록을 모두 할당하면 세 번째 할당은 `NULL`을 반환합니다. 첫 번째 블록을 반환하고 다시 할당하면 `three`가 `one`과 같은 주소를 받습니다. `two`와 `three`의 블록을 반환하면 두 블록을 다시 사용할 수 있습니다.

## 동적 메모리 풀

[`LWC_MEMPOOL_DYNAMIC`](../templates.md#동적-저장-공간)은 저장 공간을 직접 관리합니다. `init(self, blocks_per_chunk)`은 첫 청크를 할당하고 이후에 추가할 청크의 블록 수도 같은 값으로 설정합니다. `get_capacity`는 모든 청크의 블록 수를 합한 값을 반환합니다.

- **할당** — `alloc`은 청크에 관계없이 가장 최근에 반환한 블록부터 재사용합니다. `is_empty`가 참이면 다음 `alloc`이 청크를 추가합니다. 사용 중인 항목의 주소는 유지됩니다. 확장에 실패하면 기존 상태를 유지하고 `NULL`을 반환합니다.
- **수명** — `free`는 모든 청크를 유지합니다. 사용 중인 항목을 다른 자료구조에서 제거한 뒤 `fini`를 호출하면 모든 청크가 해제되고 항목 포인터가 무효화됩니다. 재초기화하기 전에도 `fini`를 호출합니다.
- **비용** — 블록 n개를 담은 청크 하나를 초기화하는 데 O(n) 시간이 걸립니다. `alloc`의 분할 상환 시간은 O(1)이고 `free`는 O(1)입니다. `fini`는 각 청크를 한 번씩 방문합니다.
