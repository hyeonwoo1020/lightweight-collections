# lightweight-collections

[한국어](#한국어) | [English](#english)

## 한국어

lightweight-collections(lwc)는 임베디드 시스템, Linux, Windows를 위한 경량 C 자료구조 라이브러리입니다.
현재 **침투형 이중 연결 리스트(intrusive doubly linked list)**를 제공합니다.

사용자가 정의한 구조체에 연결 정보를 담는 노드를 직접 넣습니다.
리스트는 노드 간의 연결만 관리하므로 항목을 삽입하거나 삭제할 때 동적으로 메모리를 할당하거나 데이터를 복사하지 않습니다.

### 빠른 시작

다음 예제는 작업 두 개를 등록하고 순서대로 처리하면서 리스트에서 제거합니다.
`LWC_LINKEDLIST_DEFINE`에 리스트 타입, 항목 타입, 노드 멤버 이름을 차례로 지정하면
[템플릿 헤더](include/lwc/tmpl/linkedlist.h)가 `struct task*`를 받는 `task_list_*` 함수를 생성합니다.

```c
#include <lwc/linkedlist.h>

#include <stdio.h>

struct task {
	int id;
	struct lwc_linkedlist_node node;
};

#define LWC_LINKEDLIST_DEFINE (task_list, struct task, node)
#include <lwc/tmpl/linkedlist.h>

int main(void) {
	task_list tasks;
	struct task first = { .id = 1 };
	struct task second = { .id = 2 };
	struct task* task;

	task_list_init(&tasks);
	task_list_add_last(&tasks, &first);
	task_list_add_last(&tasks, &second);

	LWC_FOREACH(task_list, &tasks, task) {
		printf("%d\n", task->id);
		task_list_remove(&tasks, task);
	}

	return 0;
}
```

위 코드를 저장소 루트에 `main.c`로 저장하면 다음 명령으로 실행할 수 있습니다.
`1`과 `2`가 한 줄씩 출력됩니다.

```sh
cc -std=c99 -Iinclude main.c src/linkedlist.c -o demo
./demo
```

노드 포인터를 직접 다루려면 [기본 API](include/lwc/linkedlist.h)의 `lwc_linkedlist_*` 함수를 사용하세요.
[기본 연산 예제](examples/src/linkedlist.c)에서 위치 지정 삽입, 역방향 탐색, 반복자 사용법을 확인할 수 있습니다.

### 노드 수명과 순회 규칙

- **소유권** — 호출자가 항목의 메모리를 관리합니다. 항목이 연결된 동안에는 주소를 바꾸지 말고, 메모리를 해제하기 전에 모든 리스트에서 제거하세요.
- **소속** — 노드 하나는 한 번에 한 리스트에만 속할 수 있습니다. 같은 항목을 [여러 리스트에 동시에 연결](examples/src/linkedlist_multiple.c)하려면 리스트마다 별도의 노드 멤버를 사용하세요.
- **삽입과 삭제** — `insert_before`와 `insert_after`의 기준 항목, `remove`로 삭제할 항목은 해당 리스트에 속해 있어야 합니다.
- **순회 중 삭제** — [`LWC_FOREACH`](include/lwc/foreach.h)는 다음 노드를 미리 저장하므로 현재 항목을 제거할 수 있습니다. 저장된 다음 노드는 순회가 이어질 때까지 연결된 상태로 유지해야 합니다.
- **비우기** — `clear`는 리스트의 양 끝과 개수만 초기화하고 모든 반복자를 무효화합니다. 기존 노드는 다시 삽입할 수 있지만, 남아 있는 링크를 따라가거나 비운 리스트에서 다시 삭제하면 안 됩니다.

### 시간 복잡도

| 연산 | 시간 |
|---|---|
| 초기화, 비우기, 개수 조회, 빈 리스트 확인 | O(1) |
| 맨 앞과 뒤에서 조회, 삽입, 삭제 | O(1) |
| 위치를 알고 있을 때 앞뒤에 삽입하거나 해당 항목 삭제 | O(1) |
| 이전 또는 다음 항목으로 이동 | O(1) |
| 전체 순회, 값으로 항목 찾기 | O(n) |

### 빌드와 테스트

C99 이상을 지원하는 컴파일러와 `<stdint.h>`를 비롯한 C 표준 헤더가 필요합니다.
이 요건을 충족하면 Linux와 Windows 외의 운영체제에서도 사용할 수 있습니다.

CMake 3.20 이상을 사용한다면 저장소 루트에서 다음 명령으로 라이브러리와 예제를 빌드하고 단위 테스트를 실행할 수 있습니다.

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DLWC_ENABLE_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L unit --output-on-failure
```

기본 설정에서는 정적 라이브러리와 단위 테스트를 빌드합니다. 위 명령은 예제도 함께 빌드합니다.
GCC 또는 Clang에서 AddressSanitizer와 UndefinedBehaviorSanitizer를 지원하는 경우
CMake 설정 명령에 `-DLWC_ENABLE_SANITIZERS=ON`을 추가해 실행 중 메모리 접근 오류와 정렬 오류 등을 검사할 수 있습니다.
[무작위 테스트](test/randomized/README.md)와 [단위 테스트 커버리지 측정](test/coverage/README.md)은 별도로 실행할 수 있습니다.

### 라이선스

이 라이브러리는 [MIT 라이선스](LICENSE)로 배포됩니다.

## English

lightweight-collections (lwc) is a lightweight C data structure library for embedded systems, Linux, and Windows.
It currently provides an **intrusive doubly linked list**.

You embed a node in your own structure. The list manages the links between nodes,
so inserting or removing an item requires no dynamic memory allocation or copying of item data.

### Quick start

This example queues two tasks and removes each one as it runs.
Define `LWC_LINKEDLIST_DEFINE` with the list type, item type, and node member name, in that order.
The [template header](include/lwc/tmpl/linkedlist.h) generates a `task_list_*` API that works with `struct task*` pointers.

```c
#include <lwc/linkedlist.h>

#include <stdio.h>

struct task {
	int id;
	struct lwc_linkedlist_node node;
};

#define LWC_LINKEDLIST_DEFINE (task_list, struct task, node)
#include <lwc/tmpl/linkedlist.h>

int main(void) {
	task_list tasks;
	struct task first = { .id = 1 };
	struct task second = { .id = 2 };
	struct task* task;

	task_list_init(&tasks);
	task_list_add_last(&tasks, &first);
	task_list_add_last(&tasks, &second);

	LWC_FOREACH(task_list, &tasks, task) {
		printf("%d\n", task->id);
		task_list_remove(&tasks, task);
	}

	return 0;
}
```

Save the example as `main.c` in the repository root and run the following commands.
The program prints `1` and `2` on separate lines.

```sh
cc -std=c99 -Iinclude main.c src/linkedlist.c -o demo
./demo
```

To work directly with node pointers, use the `lwc_linkedlist_*` functions in the [base API](include/lwc/linkedlist.h).
The [basic examples](examples/src/linkedlist.c) cover positional insertion, reverse traversal, and iterators.

### Node lifetime and traversal

- **Ownership** — The caller owns the items. Keep their addresses stable while linked and remove them from all lists before freeing them.
- **Membership** — A node can belong to only one list at a time. To link the [same item into multiple lists](examples/src/linkedlist_multiple.c), use a separate node member for each list.
- **Insertion and removal** — The position passed to `insert_before` or `insert_after` and the item passed to `remove` must belong to the target list.
- **Removal during traversal** — [`LWC_FOREACH`](include/lwc/foreach.h) saves the next node before visiting the current item. You can remove the current item as long as the saved successor stays linked and alive until traversal resumes.
- **Clearing** — `clear` resets the endpoints and count and invalidates all iterators. You can reinsert the nodes, but do not follow their old links or remove them from the cleared list.

### Time complexity

| Operation | Time |
|---|---|
| Initialize, clear, get the count, or check whether the list is empty | O(1) |
| Get, insert, or remove an item at either end | O(1) |
| Insert before or after a known item, or remove that item | O(1) |
| Move to the previous or next item | O(1) |
| Traverse the list or search by value | O(n) |

### Build and test

The library requires a C99 or later compiler and standard C headers, including `<stdint.h>`.
It also supports operating systems beyond Linux and Windows that meet these requirements.

With CMake 3.20 or later, run these commands from the repository root to build the library and examples and run the unit tests.

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DLWC_ENABLE_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L unit --output-on-failure
```

The default build includes the static library and unit tests. The commands above also enable the examples.
If your GCC or Clang toolchain supports AddressSanitizer and UndefinedBehaviorSanitizer,
add `-DLWC_ENABLE_SANITIZERS=ON` to the CMake configure command to check for memory access and alignment errors at runtime.
See the separate instructions for [randomized testing](test/randomized/README.md) and [unit test coverage](test/coverage/README.md).

### License

This library is distributed under the [MIT License](LICENSE).
