# lightweight-collections

[한국어](#한국어) | [English](#english)

## 한국어

lightweight-collections(lwc)는 임베디드 시스템, Linux, Windows를 위한 경량 C 자료구조 라이브러리입니다.
현재 **침투형 이중 연결 리스트(intrusive doubly linked list)**와 **침투형 해시 테이블(intrusive hash table)**을 제공합니다.

사용자가 정의한 구조체에 연결 정보를 담는 노드를 직접 넣습니다.
두 자료구조 모두 항목을 삽입하거나 삭제할 때 동적으로 메모리를 할당하거나 항목을 복사하지 않습니다.

### 빠른 시작

다음 예제는 리스트에 항목 두 개를 추가한 뒤, 순서대로 값을 출력하고 항목을 제거합니다.
구조체를 정의한 뒤 [`LWC_LINKEDLIST`](include/lwc/linkedlist.h)에 리스트 타입, 항목 타입, 노드 멤버 이름을 차례로 전달해 `LWC_TEMPLATE`을 정의하세요.
파일 범위에서 [`<lwc/template.h>`](include/lwc/template.h)를 포함하면 `struct item*`를 받는 `item_list_*` 함수가 생성됩니다.
헤더가 `LWC_TEMPLATE`을 자동으로 해제하므로 타입마다 `#define`과 `#include` 두 줄을 반복할 수 있습니다. 두 줄 모두 세미콜론을 붙이지 않습니다.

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

### 연결 리스트의 시간 복잡도

| 연산 | 시간 |
|---|---|
| 초기화, 비우기, 개수 조회, 빈 리스트 확인 | O(1) |
| 맨 앞과 뒤에서 조회, 삽입, 삭제 | O(1) |
| 위치를 알고 있을 때 앞뒤에 삽입하거나 해당 항목 삭제 | O(1) |
| 이전 또는 다음 항목으로 이동 | O(1) |
| 전체 순회, 값으로 항목 찾기 | O(n) |

### 해시 테이블

[해시 테이블 예제](examples/src/hashtable.c)에서는 키가 1과 4인 항목을 같은 버킷에 삽입합니다.
`item_table_find(&table, 1)`로 키가 1인 항목을 찾아 삭제한 뒤, `LWC_FOREACH`로 순회하며 키가 4인 항목만 남았는지 확인합니다.

[`LWC_HASHTABLE`](include/lwc/hashtable.h)에 테이블 타입, 항목 타입, 노드 멤버, 키 정의를 차례로 전달해 `LWC_TEMPLATE`을 정의합니다.
테이블 타입마다 파일 범위에서 [`<lwc/template.h>`](include/lwc/template.h)를 한 번씩 포함하세요.
아래의 `LWC_KEY_UINT(key)`는 `unsigned int` 타입의 `key` 멤버를 키로 사용합니다.
템플릿이 생성한 삽입·조회 함수가 직접 해시를 계산하고 키를 비교하므로 테이블에 함수 포인터를 저장하지 않습니다.

```c
#include <lwc/hashtable.h>

struct item {
	unsigned int key;
	struct lwc_hashtable_node node;
};

#define LWC_TEMPLATE LWC_HASHTABLE(item_table, struct item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>
```

[기본 키 매크로](include/lwc/key.h)는 `<lwc/hashtable.h>`에 포함되어 있습니다. 각 매크로에는 키 멤버 이름을 전달하세요.

| 멤버 타입 | 키 매크로 |
|---|---|
| `int`, `unsigned int` | `LWC_KEY_INT`, `LWC_KEY_UINT` |
| `short`, `unsigned short` | `LWC_KEY_SHORT`, `LWC_KEY_USHORT` |
| `char`, `unsigned char` | `LWC_KEY_CHAR`, `LWC_KEY_UCHAR` |
| `int8_t`, `uint8_t` | `LWC_KEY_INT8`, `LWC_KEY_UINT8` |
| `int16_t`, `uint16_t` | `LWC_KEY_INT16`, `LWC_KEY_UINT16` |
| `int32_t`, `uint32_t` | `LWC_KEY_INT32`, `LWC_KEY_UINT32` |
| `int64_t`, `uint64_t` | `LWC_KEY_INT64`, `LWC_KEY_UINT64` |
| `const char*` | `LWC_KEY_STR` |

정수 키는 `size_t`로 변환한 값을 해시로 사용하고 원래 타입으로 비교합니다. 고정폭 키는 `<stdint.h>`에서 해당 타입을 제공할 때 사용할 수 있습니다.
`LWC_KEY_STR(name)`은 대소문자를 구분해 문자열 내용을 비교합니다. 항목이 연결된 동안 `name`은 내용이 변하지 않는 널 종료 문자열을 가리켜야 합니다.
해시와 비교 함수를 직접 지정하려면 두 함수를 먼저 선언한 뒤 `LWC_KEY_CUSTOM`에 키 타입, 멤버 이름, 해시 함수, 비교 함수를 전달하세요.

[12바이트 키 예제](examples/src/hashtable.c)에서는 키를 값으로 전달하기 위해 `unsigned char bytes[12]`를 `struct binary_key`로 감쌉니다.
`hash_binary_key`와 `equal_binary_key`는 중간에 있는 0도 포함해 12바이트 전체를 해시하고 비교합니다.

```c
#define LWC_TEMPLATE LWC_HASHTABLE(binary_table, struct binary_item, node, \
	LWC_KEY_CUSTOM(struct binary_key, key, hash_binary_key, equal_binary_key))
#include <lwc/template.h>
```

[기본 API](include/lwc/hashtable.h)로 노드를 직접 다룰 때는 `lwc_hashtable_init(&table, buckets, bucket_count)`로 초기화합니다.
`index = hash % table.bucket_count`로 인덱스를 구하고 `buckets[index]`부터 `next`를 따라가며 키를 직접 비교합니다.
`lwc_hashtable_insert(&table, index, node)`는 버킷 맨 앞에 노드를 연결합니다. 인덱스가 범위를 벗어나면 `false`를 반환합니다.

- **버킷** — 호출자가 `struct lwc_hashtable_node*` 배열을 제공합니다. 버킷은 하나 이상이어야 합니다. 같은 버킷의 항목은 연결되므로 버킷 수보다 많은 항목을 넣을 수 있습니다. 배열 크기는 자동으로 바뀌지 않습니다.
- **키** — 같은 키는 같은 해시값을 가져야 합니다. 타입별 API는 중복 키를 삽입하면 기존 항목을 유지하고 `false`를 반환합니다. 기본 API에서는 호출자가 중복을 검사합니다. 키를 변경하려면 먼저 항목을 제거한 뒤 변경하고 다시 삽입하세요.
- **순회** — `LWC_FOREACH`에서 현재 항목을 제거할 수 있습니다. 그 외에 테이블을 변경하면 반복자가 무효화됩니다.
- **시간 복잡도** — 해시값이 고르게 분포하고 버킷당 평균 항목 수가 일정하면 삽입과 조회는 평균 O(1)입니다. 최악의 경우 O(n)입니다. 노드로 삭제하면 O(1)입니다. 버킷 수가 b일 때 초기화와 비우기는 O(b), 전체 순회는 O(b + n)입니다.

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
It provides an **intrusive doubly linked list** and an **intrusive hash table**.

You embed a node in your own structure. Both collections insert and remove items
without allocating memory dynamically or copying the items.

### Quick start

This example adds two items to a list. During traversal, it prints each item's value and removes the item.
After defining the item, set `LWC_TEMPLATE` to [`LWC_LINKEDLIST`](include/lwc/linkedlist.h) with the list type, item type and node member name.
Include [`<lwc/template.h>`](include/lwc/template.h) at file scope to generate `item_list_*` functions that work with `struct item*` pointers.
The header undefines `LWC_TEMPLATE`, so you can repeat the two directives for each type. Omit the trailing semicolon on both lines.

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

### Linked list time complexity

| Operation | Time |
|---|---|
| Initialize, clear, get the count, or check whether the list is empty | O(1) |
| Get, insert, or remove an item at either end | O(1) |
| Insert before or after a known item, or remove that item | O(1) |
| Move to the previous or next item | O(1) |
| Traverse the list or search by value | O(n) |

### Hash table

The [hash table example](examples/src/hashtable.c) inserts two items with keys 1 and 4 into the same bucket.
It finds the item with key 1 using `item_table_find(&table, 1)`, removes it and uses `LWC_FOREACH` to show that only the item with key 4 remains.

Set `LWC_TEMPLATE` to [`LWC_HASHTABLE`](include/lwc/hashtable.h) with the table type, item type, node member and key definition.
Include [`<lwc/template.h>`](include/lwc/template.h) once per table type at file scope.
Here, `LWC_KEY_UINT(key)` selects the `unsigned int` member `key`.
The generated insertion and lookup functions hash and compare keys directly. Each table stores only the bucket array pointer, bucket count and item count.

```c
#include <lwc/hashtable.h>

struct item {
	unsigned int key;
	struct lwc_hashtable_node node;
};

#define LWC_TEMPLATE LWC_HASHTABLE(item_table, struct item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>
```

`<lwc/hashtable.h>` includes the [built-in key macros](include/lwc/key.h). Pass the key member name to the matching macro.

| Member type | Key macro |
|---|---|
| `int`, `unsigned int` | `LWC_KEY_INT`, `LWC_KEY_UINT` |
| `short`, `unsigned short` | `LWC_KEY_SHORT`, `LWC_KEY_USHORT` |
| `char`, `unsigned char` | `LWC_KEY_CHAR`, `LWC_KEY_UCHAR` |
| `int8_t`, `uint8_t` | `LWC_KEY_INT8`, `LWC_KEY_UINT8` |
| `int16_t`, `uint16_t` | `LWC_KEY_INT16`, `LWC_KEY_UINT16` |
| `int32_t`, `uint32_t` | `LWC_KEY_INT32`, `LWC_KEY_UINT32` |
| `int64_t`, `uint64_t` | `LWC_KEY_INT64`, `LWC_KEY_UINT64` |
| `const char*` | `LWC_KEY_STR` |

Integer keys use their value converted to `size_t` as the hash and retain their original type for equality checks. Fixed-width keys are available when `<stdint.h>` provides the corresponding type.
`LWC_KEY_STR(name)` compares string contents case-sensitively. Keep `name` pointing to a valid, unchanged, null-terminated string while the item is linked.
To use custom hash and equality functions, declare them first, then pass the key type, member name and both functions to `LWC_KEY_CUSTOM`.

The [12-byte key example](examples/src/hashtable.c) wraps `unsigned char bytes[12]` in `struct binary_key` to pass the key by value.
`hash_binary_key` and `equal_binary_key` hash and compare all 12 bytes, including embedded zeros.

```c
#define LWC_TEMPLATE LWC_HASHTABLE(binary_table, struct binary_item, node, \
	LWC_KEY_CUSTOM(struct binary_key, key, hash_binary_key, equal_binary_key))
#include <lwc/template.h>
```

To work directly with nodes through the [base API](include/lwc/hashtable.h), initialize the table with `lwc_hashtable_init(&table, buckets, bucket_count)`.
Compute `index = hash % table.bucket_count`, then compare keys while following `next` from `buckets[index]`.
`lwc_hashtable_insert(&table, index, node)` prepends the node to the bucket and returns `false` for an out-of-range index.

- **Buckets** — Supply an array of at least one `struct lwc_hashtable_node*`. Each bucket holds a chain, so the item count can exceed the bucket count. The array never resizes automatically.
- **Keys** — Equal keys must have the same hash. The typed API returns `false` for a duplicate and preserves the original item. With the base API, the caller checks for duplicates. Remove an item before changing its key and reinsert it afterward.
- **Traversal** — You may remove the current item during `LWC_FOREACH`. Other changes to the table invalidate the iterator.
- **Time complexity** — With well-distributed hashes and a bounded load factor, insertion and lookup take O(1) on average and O(n) in the worst case. Removal by node takes O(1). With b buckets, initialization and clearing take O(b) and traversal takes O(b + n).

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
