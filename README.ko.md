# lightweight-collections

[English](README.md) · [빠른 시작](#빠른-시작) · [자료구조 목록](#자료구조-목록) · [템플릿](docs/ko/templates.md) · [내부 구조](docs/ko/architecture.md) · [저장 공간](#저장-공간) · [CMake](#cmake)

`lwc`는 임베디드 시스템, Linux, Windows에서 사용할 수 있는 **C99** 자료구조 라이브러리입니다.
기본 설정에서는 호출자가 저장 공간을 준비하며 라이브러리가 동적으로 메모리를 할당하지 않습니다.
[할당자](docs/ko/allocator.md)를 활성화하면 일부 자료구조는 용량을 자동으로 늘릴 수 있습니다.

> [!IMPORTANT]
> 아직 정식 릴리스 전입니다. 개발 과정에서 공개 API가 변경될 수 있으며, 하위 호환성을 보장하지 않습니다.

## 빠른 시작

저장소 루트에 다음 코드를 `main.c`로 저장합니다. 각 항목에 노드를 내장해 리스트가 두 항목을 직접 연결합니다. 프로그램은 리스트를 순회하면서 값을 출력하고 [현재 항목을 삭제합니다](docs/ko/templates.md#반복자-무효화).

```c
#include <lwc/linkedlist.h>

#include <stdio.h>

struct item {
	int value;
	struct lwc_linkedlist_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>

int main(void) {
	item_list list;
	struct item one = { .value = 1 };
	struct item two = { .value = 2 };
	struct item* item;

	item_list_init(&list);
	item_list_add_last(&list, &one);
	item_list_add_last(&list, &two);

	LWC_FOREACH(item_list, &list, item) {
		printf("%d\n", item->value);
		item_list_remove(&list, item);
	}

	return 0;
}
```

C99 컴파일러와 `<stdint.h>`를 포함한 C 표준 헤더가 필요합니다. 다음 명령을 실행하면 `1`과 `2`가 한 줄씩 출력됩니다.

```sh
cc -std=c99 -Iinclude main.c src/lwc_linkedlist.c -o demo
./demo
```

`LWC_LINKEDLIST`에 리스트 타입 이름, 항목 타입, 노드 멤버 이름을 차례로 지정합니다. [`<lwc/template.h>`](include/lwc/template.h)를 포함하면 `item_list` 타입과 `item_list_*` 함수가 생성됩니다. [다른 타입을 선언할 때](docs/ko/templates.md)도 `#define`과 `#include`를 한 쌍으로 작성합니다.

## 자료구조 목록

자료구조 이름을 누르면 API 설명을, 기본 예제를 누르면 실행 가능한 전체 코드를 볼 수 있습니다.
[예제 안내](examples/README.md)에서 같은 자료구조의 기본 예제와 동적 예제를 비교할 수 있습니다.
[심화 예제](examples/README.md#advanced-examples)에서는 고정 크기 메모리 풀을 활용한 타이머 스케줄러와 LRU 캐시 등을 살펴볼 수 있습니다.
[직접 빌드할 때](docs/ko/build.md#예제별-컴파일)는 `-Iinclude`를 지정하고 표에 나온 소스 파일을 함께 컴파일합니다. 표는 기본 템플릿 기준이며 [동적 템플릿](#저장-공간)에는 `src/lwc_allocator.c`가 추가로 필요합니다.
[CMake](#cmake)에서는 `lwc::lwc` 타깃 하나를 연결하면 됩니다.

| 자료구조 | 공개 헤더 | `src/`에서 필요한 파일 | 기본 예제 |
|---|---|---|---|
| [FIFO 큐](docs/ko/collections/queue-stack.md) | [`<lwc/queue.h>`](include/lwc/queue.h) | 헤더만 사용 | [큐가 가득 찼을 때 처리](examples/basic/src/queue.c) |
| [LIFO 스택](docs/ko/collections/queue-stack.md) | [`<lwc/stack.h>`](include/lwc/stack.h) | 헤더만 사용 | [맨 위 항목 조회와 삭제](examples/basic/src/stack.c) |
| [양방향 큐(덱)](docs/ko/collections/deque-arraylist.md) | [`<lwc/deque.h>`](include/lwc/deque.h) | 헤더만 사용 | [양 끝 삽입과 삭제](examples/basic/src/deque.c) |
| [배열 리스트](docs/ko/collections/deque-arraylist.md) | [`<lwc/arraylist.h>`](include/lwc/arraylist.h) | 헤더만 사용 | [순서 유지 삭제와 교환 삭제](examples/basic/src/arraylist.c) |
| [고정 크기 비트맵](docs/ko/collections/bitmap.md) | [`<lwc/bitmap.h>`](include/lwc/bitmap.h) | 헤더만 사용 | [채널 상태 저장](examples/basic/src/bitmap.c) |
| [침투형 이중 연결 리스트](docs/ko/collections/linkedlist.md) | [`<lwc/linkedlist.h>`](include/lwc/linkedlist.h) | [`lwc_linkedlist.c`](src/lwc_linkedlist.c) | [기본 연산](examples/basic/src/linkedlist.c) |
| [침투형 단일 연결 리스트](docs/ko/collections/forwardlist.md) | [`<lwc/forwardlist.h>`](include/lwc/forwardlist.h) | [`lwc_forwardlist.c`](src/lwc_forwardlist.c) | [다음 항목 삭제와 삽입](examples/basic/src/forwardlist.c) |
| [침투형 일반 트리](docs/ko/collections/tree.md) | [`<lwc/tree.h>`](include/lwc/tree.h) | [`lwc_tree.c`](src/lwc_tree.c) | [전위 순회와 후위 순회](examples/basic/src/tree.c) |
| [침투형 해시 집합](docs/ko/collections/hashset.md) | [`<lwc/hashset.h>`](include/lwc/hashset.h) | [`lwc_hashset.c`](src/lwc_hashset.c) | [해시 충돌과 12바이트 키](examples/basic/src/hashset.c) |
| [해시 맵](docs/ko/collections/hashmap.md) | [`<lwc/hashmap.h>`](include/lwc/hashmap.h) | [`lwc_hashset.c`](src/lwc_hashset.c) | [정수와 구조체 포인터 저장](examples/basic/src/hashmap.c) |
| [침투형 레드 블랙 트리](docs/ko/collections/rbtree.md) | [`<lwc/rbtree.h>`](include/lwc/rbtree.h) | [`lwc_rbtree.c`](src/lwc_rbtree.c) | [범위 검색과 삭제](examples/basic/src/rbtree.c) |
| [침투형 AVL 트리](docs/ko/collections/avltree.md) | [`<lwc/avltree.h>`](include/lwc/avltree.h) | [`lwc_avltree.c`](src/lwc_avltree.c) | [인접 키 검색](examples/basic/src/avltree.c) |
| [침투형 이진 힙](docs/ko/collections/heap.md) | [`<lwc/heap.h>`](include/lwc/heap.h) | [`lwc_heap.c`](src/lwc_heap.c) | [키 변경과 최소·최대 힙 비교](examples/basic/src/heap.c) |
| [고정 크기 메모리 풀](docs/ko/collections/mempool.md) | [`<lwc/mempool.h>`](include/lwc/mempool.h) | [`lwc_mempool.c`](src/lwc_mempool.c) | [블록 재사용](examples/basic/src/mempool.c) |
| [문자열 인터닝](docs/ko/collections/strintern.md) | [`<lwc/strintern.h>`](include/lwc/strintern.h) | [`lwc_strintern.c`](src/lwc_strintern.c), [`lwc_avltree.c`](src/lwc_avltree.c), [`lwc_allocator.c`](src/lwc_allocator.c) | [토픽 이름 공유](examples/basic/src/strintern.c) |

**큐, 스택, 덱, 배열 리스트**의 모든 연산은 [헤더에 구현했습니다](docs/ko/templates.md#배열형-자료구조를-헤더에-구현한-이유). 컴파일러가 인덱스 계산과 원소 접근을 함께 최적화할 수 있기 때문입니다. 고정 용량 템플릿은 헤더만으로 사용할 수 있고, 동적 템플릿은 [`src/lwc_allocator.c`](src/lwc_allocator.c)가 추가로 필요합니다.

**문자열 인터닝**을 사용하려면 [`LWC_ENABLE_ALLOCATOR`](#저장-공간)를 켜야 합니다. 각 테이블은 내용이 같은 문자열의 복사본을 하나만 보관합니다.

고정 용량 **해시 맵**은 해시 집합의 구현을 사용합니다. 저장소 루트에서 다음 명령으로 예제를 실행할 수 있습니다.

```sh
cc -std=c99 -Iinclude examples/basic/src/hashmap.c src/lwc_hashset.c -o hashmap
./hashmap
```

## 저장 공간

배열형 자료구조는 값을 슬롯에 복사합니다. 침투형 자료구조는 객체에 내장한 노드를 연결하므로 연결을 해제할 때까지 객체의 주소를 유지해야 합니다. 자세한 내용은 [노드 수명](docs/ko/memory.md#노드-수명)과 [메모리 요구 사항](docs/ko/memory.md)을 참고하세요.

| 정수 큐 | 고정 용량 | 동적 용량 |
|---|---|---|
| 템플릿 | `LWC_QUEUE(int_queue, int)` | `LWC_QUEUE_DYNAMIC(int_queue, int)` |
| 초기화 | `int items[8];` 선언 후 `int_queue_init(&queue, items, 8)` | `int_queue_init(&queue, 8)` |
| 가득 찬 상태에서 삽입 | 기존 항목을 유지하고 `false` 반환 | 용량을 두 배로 확장하고, 확장 실패 시 `false` 반환 |
| 사용 종료 | 호출자가 `items` 관리 | `int_queue_fini(&queue)` 호출 |

`_DYNAMIC` 템플릿이나 문자열 인터닝을 사용하려면 CMake 구성 시 `-DLWC_ENABLE_ALLOCATOR=ON`을 지정합니다. 직접 빌드할 때는 모든 소스 파일에 `-DLWC_ENABLE_ALLOCATOR`를 지정하고 `src/lwc_allocator.c`를 한 번만 컴파일합니다.

최근 항목 N개를 유지하려면 용량이 N인 [고정 용량 큐](docs/ko/collections/queue-stack.md)를 사용하세요. 큐가 가득 차면 `pop`으로 가장 오래된 항목을 꺼낸 뒤 `push`로 새 항목을 추가합니다.

[동적 큐 예제](docs/ko/templates.md#동적-큐-예제) · [자료구조별 확장 규칙](docs/ko/templates.md#동적-저장-공간) · [할당자 설정](docs/ko/allocator.md)

## CMake

CMake 3.20 이상이 필요합니다. 이 저장소를 프로젝트의 `lightweight-collections` 하위 디렉터리에 두고, 애플리케이션의 `CMakeLists.txt`에서 `my_app` 타깃을 정의한 뒤 다음 두 줄을 추가합니다.

```cmake
add_subdirectory(lightweight-collections)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

설치된 패키지를 사용할 때는 `add_subdirectory(...)`를 `find_package(lwc CONFIG REQUIRED)`로 바꿉니다. 자세한 절차는 [설치 및 빌드 옵션](docs/ko/build.md)을 참고하세요.

[CMake 프리셋](docs/ko/build.md#cmake-프리셋)으로 디버그, 릴리스, Sanitizer, 커버리지, 벤치마크, 무작위 테스트 환경을 각각 구성할 수 있습니다.

예제를 빌드하고 [단위 테스트](test/README.md)를 실행하려면 라이브러리 루트에서 다음 명령을 실행합니다.

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DLWC_ENABLE_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L unit --output-on-failure
```

[무작위 테스트](test/randomized/README.md) · [벤치마크](test/benchmark/README.md) · [커버리지](test/coverage/README.md) · [MIT 라이선스](LICENSE)
