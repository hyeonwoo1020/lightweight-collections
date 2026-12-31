# 자료구조 템플릿

[자료구조 목록](../../README.ko.md#자료구조-목록) · [생성된 함수의 구현 찾기](#생성된-함수의-구현-찾기) · [반복자 무효화](#반복자-무효화) · [동적 저장 공간](#동적-저장-공간) · [할당자 설정](allocator.md) · [English](../templates.md)

1. 사용할 자료구조의 공개 헤더를 포함합니다.
2. 항목 타입을 정의합니다. 비트맵은 비트 수를 정합니다. 침투형 자료구조에만 연결용 노드를 내장합니다.
3. 파일 범위에서 아래 매크로 중 하나로 `LWC_TEMPLATE`을 정의합니다.
4. [`<lwc/template.h>`](../../include/lwc/template.h)를 포함하면 자료구조 타입과 함수가 생성됩니다. 비트맵과 메모리 풀을 제외한 템플릿은 반복자를, 메모리 풀은 블록 타입을 함께 생성합니다.

여러 소스 파일에서 같은 타입을 쓰려면 중복 포함 방지 매크로가 있는 공용 헤더에 템플릿 정의와 `#include <lwc/template.h>`를 함께 작성합니다. 타입을 쓰는 각 파일에서 이 헤더를 포함합니다.

키를 사용하는 자료구조에서는 [기본 키](collections/hashset.md#기본-키)를 선택하거나 [사용자 정의 키](collections/hashset.md#사용자-정의-키)를 지정합니다.

| 매크로 | 인자 순서 |
|---|---|
| [`LWC_LINKEDLIST`](collections/linkedlist.md) | 리스트 타입, 항목 타입, 노드 멤버 |
| [`LWC_FORWARDLIST`](collections/forwardlist.md) | 리스트 타입, 항목 타입, 노드 멤버 |
| [`LWC_TREE`](collections/tree.md) | 트리 타입, 항목 타입, 노드 멤버 |
| [`LWC_HASHSET`](collections/hashset.md) | 집합 타입, 항목 타입, 노드 멤버, 키 정의 |
| [`LWC_HASHMAP`](collections/hashmap.md) | 맵 타입, 값 타입, 키 정의 |
| [`LWC_RBTREE`](collections/rbtree.md) | 트리 타입, 항목 타입, 노드 멤버, 키 정의 |
| [`LWC_AVLTREE`](collections/avltree.md) | 트리 타입, 항목 타입, 노드 멤버, 키 정의 |
| [`LWC_HEAP`](collections/heap.md) | 힙 타입, 항목 타입, 노드 멤버, 키 정의 |
| [`LWC_QUEUE`](collections/queue-stack.md) | 큐 타입, 항목 타입 |
| [`LWC_STACK`](collections/queue-stack.md) | 스택 타입, 항목 타입 |
| [`LWC_DEQUE`](collections/deque-arraylist.md) | 덱 타입, 항목 타입 |
| [`LWC_ARRAYLIST`](collections/deque-arraylist.md) | 리스트 타입, 항목 타입 |
| [`LWC_BITMAP`](collections/bitmap.md) | 비트맵 타입, 비트 수 |
| [`LWC_MEMPOOL`](collections/mempool.md) | 풀 타입, 항목 타입 |

- **여러 타입 선언** — 타입마다 3단계와 4단계를 반복합니다. 헤더를 포함할 때마다 `LWC_TEMPLATE`이 자동으로 해제됩니다. 예제는 각각 독립된 프로그램이므로 `item_list` 같은 이름을 재사용합니다. 한 파일에서 여러 타입을 생성할 때는 서로 다른 이름을 지정합니다.
- **문법** — `#define`과 `#include` 끝에 세미콜론 생략
- **타입별 API** — 자료구조 타입 이름을 함수 접두사로 사용합니다. [빠른 시작](../../README.ko.md#빠른-시작)의 `int_queue_push`는 `int` 값을 받습니다.
- **배열형 자료구조** — 고정 용량 큐, 스택, 덱, 배열 리스트는 [헤더만으로 사용할 수 있습니다](#배열형-자료구조를-헤더에-구현한-이유). 템플릿의 두 번째 인자로 각 슬롯에 저장할 [원소 타입](#배열-원소-타입)을 지정합니다.
- **연결 리스트, 힙, 메모리 풀** — 단일·이중 연결 리스트와 고정 용량 힙·메모리 풀은 헤더만 사용합니다. 동적 힙과 동적 풀은 `src/lwc_allocator.c`도 필요합니다.
- **균형 트리** — AVL 트리와 레드 블랙 트리는 [타입별 API 구현](../../include/lwc/internal/binary_tree.h)을 공유합니다. 두 트리는 서로 다른 노드 타입을 사용하며, 균형 조정은 각각 [`lwc_avltree.c`](../../src/lwc_avltree.c)와 [`lwc_rbtree.c`](../../src/lwc_rbtree.c)에서 처리합니다.
- **기존 코드 전환** — 노드를 직접 넘기던 코드는 템플릿으로 자료구조를 선언하고 항목 포인터를 넘깁니다. 예를 들어 `LWC_LINKEDLIST(item_list, struct item, node)`로 선언한 뒤 `item_list_add_last(&list, &one)`을 호출합니다. 내부 헤더는 애플리케이션에서 직접 포함하지 않습니다.
- **선언 시 초기값** — `*_INITIALIZER`는 모든 포인터를 `NULL`로, 모든 정수를 `0`으로 설정합니다. 예를 들어 `item_list list = LWC_LINKEDLIST_INITIALIZER;`로 빈 리스트를 선언합니다.
- **사용 준비** — `*_init`은 자료구조를 사용할 수 있는 상태로 만듭니다. 연결 리스트, 트리, 비트맵은 선언 시 초기값만으로도 유효한 빈 상태입니다. 별도의 배열이나 버퍼가 필요한 자료구조는 `*_init`이 성공한 뒤 사용합니다. 예를 들어 `LWC_QUEUE_INITIALIZER`로 선언한 큐의 용량은 0이고, `item_queue_init(&queue, items, 2)`가 성공하면 두 칸을 사용할 수 있습니다.

## 생성된 함수의 구현 찾기

자료구조의 공개 헤더에서 **Generated API**를 찾으면 바로 위 예제로 생성되는 함수 목록을 볼 수 있습니다. 예를 들어 [`queue.h`](../../include/lwc/queue.h)에는 `bool int_queue_pop(int_queue* self, int* out)`이 나옵니다. 큐 이름을 `jobs`로 정하고 `struct job`을 저장하면 이 함수는 `bool jobs_pop(jobs* self, struct job* out)`이 됩니다. 동적 저장 공간을 지원하는 자료구조는 **Dynamic variant**에 변경되거나 추가되는 함수만 표시합니다.

구현을 읽으려면 같은 헤더에서 `LWC_TMPL_GENERATE`를 검색합니다. 그 아래에서 타입별 함수를 직접 정의하거나 [`internal/`](../../include/lwc/internal/)의 공통 코드를 포함합니다.

[큐 예제](../../examples/basic/src/queue.c)에서 `LWC_QUEUE(int_queue, int)`를 지정하면 [`template.h`](../../include/lwc/template.h)가 [`queue.h`](../../include/lwc/queue.h)를 다시 읽습니다. 이때 `queue.h`는 `LWC_TMPL_PUSH_BACK`을 `LWC_NAME(_push)`로 정의하며, 이 매크로는 `int_queue_push`로 확장됩니다. [`internal/circular.h`](../../include/lwc/internal/circular.h)에서 `LWC_TMPL_PUSH_BACK`을 검색하면 함수 본문을 찾을 수 있습니다.

## 배열 원소 타입

큐, 스택, 덱, 배열 리스트 예제는 정수를 저장하는 `examples_int()`와 구조체 포인터를 저장하는 `examples_struct_pointer()`를 차례로 실행합니다. 포인터 예제에서 `one`은 `struct item one = { .value = 1 };`로 선언한 항목입니다. 배열에는 `&one`을 저장하고 조회 결과는 `struct item* item`으로 받습니다.

고정 용량 템플릿에 대입할 수 있는 타입 `T`를 지정하면 `T items[N]` 배열을 준비하고 삽입할 때 `T` 값을 전달합니다. 정수, 구조체, `void*`를 포함한 포인터를 사용할 수 있습니다. 배열과 포인터가 가리키는 객체는 호출자가 관리합니다.

| 큐 템플릿 | 저장 공간 | 삽입 | 조회 | 삭제 |
|---|---|---|---|---|
| [`LWC_QUEUE(int_queue, int)`](../../examples/basic/src/queue.c) | `int items[2]` | `int_queue_push(&queue, 0)` | `int_queue_get_first(&queue, &value)` | `int_queue_pop(&queue, &value)` |
| [`LWC_QUEUE(item_queue, struct item*)`](../../examples/basic/src/queue.c) | `struct item* items[2]` | `item_queue_push(&queue, &one)` | `item_queue_get_first(&queue, &item)` | `item_queue_pop(&queue, &item)` |

조회와 삭제에 사용할 출력 변수는 저장 배열과 별도로 `T` 타입으로 선언합니다. 위 예에서는 각각 `int value`와 `struct item* item`을 사용합니다.

- **조회** — `get_first`, `get_last`, `get_top`, `get_at`은 원소를 삭제하지 않고 저장된 값을 출력 변수에 복사한 뒤 `true`를 반환합니다. 저장된 값이 `0`이나 `NULL`이어도 조회는 성공합니다. 원소가 없거나 출력 인자가 `NULL`이면 `false`를 반환하며, 전달한 출력 변수의 값은 바뀌지 않습니다.
- **삭제** — `pop`과 `remove` 계열 함수는 성공하면 삭제한 값을 출력 변수에 복사하고 `true`를 반환합니다. 값을 버리려면 `NULL`을 전달합니다. 실패하면 자료구조와 출력값을 그대로 두고 `false`를 반환합니다.
- **순회** — `LWC_FOREACH`는 `int*`나 `struct item**`와 같은 슬롯 주소(`T*`)를 제공합니다. 이 주소를 통해 저장된 값을 수정하고 계속 순회할 수 있습니다. 삽입이나 삭제 후에는 해당 슬롯이 비거나 다른 값이 들어갈 수 있습니다.

## 반복자 무효화

[`LWC_FOREACH`](../../include/lwc/foreach.h)와 `*_iter_next`를 직접 호출하는 순회에 같은 규칙이 적용됩니다.

- **값 변경** — 기존 슬롯에 값을 대입하거나 배열 리스트의 `set_at`, 해시 맵의 `update`를 호출해도 순회를 계속할 수 있습니다. 침투형 자료구조에서는 내장 노드와 키(힙의 우선순위 포함)를 제외한 필드를 수정할 수 있습니다.
- **구조 변경** — 삽입, 삭제, `clear`, 저장 공간 확장, 재해싱은 반복자를 무효화합니다. 힙의 `update`도 항목을 옮길 수 있어 반복자를 무효화합니다. 재초기화하거나 `fini`를 호출한 뒤에도 기존 반복자는 무효입니다.

| 자료구조 | 순회 중 허용되는 삭제와 분리 |
|---|---|
| [이중 연결 리스트](collections/linkedlist.md), [단일 연결 리스트](collections/forwardlist.md) | 현재 항목을 삭제하고 다음 항목의 연결과 메모리를 유지합니다. |
| [해시 집합](collections/hashset.md), [해시 맵](collections/hashmap.md), [AVL 트리](collections/avltree.md), [레드 블랙 트리](collections/rbtree.md) | 현재 항목만 삭제합니다. 해시 맵에서는 현재 엔트리의 키로 삭제합니다. |
| [일반 트리](collections/tree.md) | 후위 순회에서만 현재 항목을 분리할 수 있습니다. `LWC_FOREACH`는 전위 순회입니다. |

반복자가 무효화되면 `*_iter_next`를 다시 호출하지 마세요. `LWC_FOREACH`에서는 `break`로 빠져나오고, 필요하면 새 반복자로 처음부터 순회합니다.

## 배열형 자료구조를 헤더에 구현한 이유

큐, 스택, 덱, 배열 리스트의 템플릿은 원소 타입별로 `static inline` 함수를 생성합니다. 이렇게 하면 컴파일러가 호출 지점에서 연산 전체를 볼 수 있습니다. 예를 들어 [고정 용량 스택의 `push`](../../include/lwc/stack.h)는 용량을 확인하고 `items[count]`에 값을 저장한 뒤 `count`를 증가시킵니다. 컴파일러는 이 세 단계에서 `count`를 레지스터에 유지할 수 있습니다. 큐와 덱은 [원형 배열 구현](../../include/lwc/internal/circular.h)을 공유하며, 같은 함수 본문으로 큐의 `push`와 덱의 `push_last`를 생성합니다.

이처럼 짧은 연산에서는 공통 함수로 줄인 코드보다 함수를 호출하는 데 필요한 코드가 더 클 수 있습니다. 이를 확인하기 위해 용량 검사와 항목 수 갱신을 별도 `.c` 파일의 공통 함수로 옮겨 비교했습니다. 이 함수는 성공하면 슬롯 인덱스를, 실패하면 `SIZE_MAX`를 반환합니다. 호출하는 쪽에서는 함수 호출 전후로 스택 객체의 주소와 삽입할 값을 보존하고, 반환값을 검사한 뒤 원소를 저장해야 했습니다.

고정 용량 `int` 스택에서 `int_stack_push(stack, value)`의 결과를 그대로 반환하는 함수를 작성하고, x86-64에서 GCC 15.2로 컴파일해 기계어 크기를 측정했습니다. 인덱스 함수는 여러 호출 지점에서 공유하므로 크기를 따로 표시했습니다.

| 컴파일 옵션 | 호출부(헤더 구현) | 호출부(`.c` 분리) | 인덱스 함수(`.c` 분리) |
|---|---:|---:|---:|
| `-Os` | 34 B | 48 B | 28 B |
| `-Os -flto` | 34 B | 40 B | 인라인 처리 |

이 예에서는 링크 시 최적화(`-flto`)를 켜면 함수 호출이 사라졌지만 `SIZE_MAX` 검사는 남았습니다. 인라인 적용 여부는 컴파일러가 결정합니다. 코드 크기는 대상 환경, 컴파일 옵션, 사용하는 타입과 호출 지점의 수에 따라 달라집니다.

[동적 템플릿](#동적-저장-공간)의 [배열 확장 로직](../../include/lwc/internal/dynamic.h)도 헤더에 있습니다. 직접 빌드할 때는 `LWC_ENABLE_ALLOCATOR`를 정의하고 공용 할당자를 제공하는 [`src/lwc_allocator.c`](../../src/lwc_allocator.c)를 한 번만 컴파일합니다.

## 동적 저장 공간

CMake에서 `-DLWC_ENABLE_ALLOCATOR=ON`으로 빌드하고 `lwc::lwc`를 연결합니다. `_DYNAMIC` 템플릿은 기존 템플릿과 동일한 헤더, 매크로 인자, 초기화 매크로를 사용합니다. 타입 이름을 다르게 지정하면 같은 소스 파일에서 두 방식을 함께 사용할 수 있습니다.

`init(self, initial_capacity)`에 1 이상의 초기 크기를 전달합니다.

| 동적 예제 | 현재 공간이 가득 찬 상태에서 삽입할 때의 동작 |
|---|---|
| [`LWC_QUEUE_DYNAMIC`](../../examples/dynamic/src/queue.c), [`LWC_STACK_DYNAMIC`](../../examples/dynamic/src/stack.c) | `push`가 배열 용량을 두 배로 늘립니다. |
| [`LWC_DEQUE_DYNAMIC`](../../examples/dynamic/src/deque.c), [`LWC_ARRAYLIST_DYNAMIC`](../../examples/dynamic/src/arraylist.c) | 양 끝 또는 배열 리스트의 유효한 위치에 삽입하면 용량이 두 배로 늘어납니다. |
| [`LWC_HEAP_DYNAMIC`](../../examples/dynamic/src/heap.c) | `insert`가 노드 포인터 배열을 두 배로 늘립니다. 항목의 주소는 유지합니다. |
| [`LWC_HASHSET_DYNAMIC`](../../examples/dynamic/src/hashset.c) | 새 키를 삽입하면 부하율이 1을 초과하기 전에 버킷 수를 두 배로 늘립니다. |
| [`LWC_HASHMAP_DYNAMIC`](../../examples/dynamic/src/hashmap.c) | 새 키를 삽입하면 버킷 수와 엔트리 용량을 함께 두 배로 늘립니다. |
| [`LWC_MEMPOOL_DYNAMIC`](../../examples/dynamic/src/mempool.c) | `alloc`이 블록 `initial_capacity`개를 담은 [청크](collections/mempool.md)를 추가합니다. 사용 중인 항목의 주소는 유지합니다. |

- **실패** — 크기 계산 오버플로 또는 할당 실패가 발생하면 기존 상태를 유지합니다. 초기화와 삽입은 `false`를, 메모리 풀의 `alloc`은 `NULL`을 반환합니다. 중복 키와 잘못된 삽입 위치는 할당 전에 거부합니다.
- **배열 확장 비용** — 키 연산이 O(1)이면 항목 n개를 복사하거나 재해싱하는 데 O(n) 시간이 걸립니다. 확장 중에는 기존 배열과 새 배열이 모두 필요합니다. 확장되면 반복자, 기존 슬롯 주소, 맵 엔트리 포인터가 무효화됩니다. 삭제와 `clear`는 용량을 유지합니다.
- **용량** — `is_full`을 제공하는 타입에서는 현재 할당된 슬롯을 모두 사용 중인지 알려 줍니다. 자동 확장 타입은 이때도 새 항목을 삽입할 수 있습니다.
- **소유권** — 자료구조 본체, 호출자가 제공한 내장 노드가 있는 항목, 저장된 포인터가 가리키는 객체는 호출자가 관리합니다. 저장 공간을 사용하는 동안 [할당자](allocator.md)를 그대로 유지하고 자료구조의 얕은 복사를 피합니다. 재초기화하거나 사용을 끝내기 전에 `fini(self)`를 호출하면 배열이나 메모리 풀의 청크를 해제하고 선언 시 초기값으로 되돌립니다. 반복 호출해도 안전합니다.

동적 해시 집합과 맵은 `initial_capacity`를 초기 버킷 수로 사용합니다. 두 타입 모두 `get_bucket_count`로 현재 버킷 수를 확인합니다. 동적 맵의 엔트리 용량은 버킷 수와 같으며 여러 키가 같은 버킷에 연결될 수 있습니다.

## 동적 큐 예제

원형 배열의 앞쪽을 재사용한 뒤 확장하는 과정은 [실행 가능한 큐 예제](../../examples/dynamic/src/queue.c)에서 확인할 수 있습니다.

아래는 초기화와 해제에 초점을 맞춘 짧은 예제입니다. 저장소 루트에 `queue_demo.c`로 저장합니다. 한 칸으로 시작한 큐에 두 번째 값을 넣으면 배열이 두 칸으로 늘어납니다. 프로그램은 `10`과 `20`을 차례로 출력한 뒤 배열을 해제합니다. 어느 삽입 단계에서 실패해도 배열을 해제합니다.

```c
#include <lwc/queue.h>

#include <stdio.h>

#define LWC_TEMPLATE LWC_QUEUE_DYNAMIC(int_queue, int)
#include <lwc/template.h>

int main(void) {
	int_queue queue;
	int value;

	if(!int_queue_init(&queue, 1))
		return 1;

	if(!int_queue_push(&queue, 10)) {
		int_queue_fini(&queue);
		return 1;
	}

	if(!int_queue_push(&queue, 20)) {
		int_queue_fini(&queue);
		return 1;
	}

	while(int_queue_pop(&queue, &value)) {
		printf("%d\n", value);
	}

	int_queue_fini(&queue);
	return 0;
}
```

```sh
cc -std=c99 -Iinclude -DLWC_ENABLE_ALLOCATOR queue_demo.c src/lwc_allocator.c -o queue_demo
./queue_demo
```
