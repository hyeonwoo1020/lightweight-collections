# 해시 집합

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [노드 수명](../memory.md#노드-수명) · [`hashset.h`](../../../include/lwc/hashset.h) · [English](../../collections/hashset.md)

- **노드 타입** — `struct lwc_hashset_node`
- **버킷** — `LWC_HASHSET`에는 버킷이 1개 이상인 `struct lwc_hashset_node*` 배열을 제공하고 주소와 크기를 유지합니다. [`LWC_HASHSET_DYNAMIC`](../templates.md#동적-저장-공간)은 버킷을 직접 관리하고 자동으로 재해싱합니다.
- **충돌 처리** — 같은 버킷에 속한 항목을 연결 리스트로 관리하는 분리 연결법(separate chaining)
- **키** — 같은 키는 같은 해시값을 가져야 합니다. 키를 변경하려면 항목을 먼저 제거하고 변경 후 다시 삽입합니다.
- **순회** — `LWC_FOREACH`는 버킷 인덱스 오름차순으로 순회합니다. 같은 버킷에서는 최근에 삽입한 항목부터 방문합니다.
- **순회 중 삭제** — 현재 항목은 삭제할 수 있습니다. 그 외의 구조 변경은 [반복자를 무효화합니다](../templates.md#반복자-무효화).

## 타입별 API

```c
#include <lwc/hashset.h>

struct item {
	unsigned int key;
	struct lwc_hashset_node node;
};

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, node, LWC_KEY_UINT(key))
#include <lwc/template.h>
```

- **키 지정** — `LWC_KEY_UINT(key)`는 `unsigned int` 타입의 `key` 멤버를 키로 사용합니다.
- **해시 계산 및 비교** — 생성된 함수가 키 연산을 직접 호출하므로 집합에 함수 포인터를 저장하지 않습니다.

| 호출 | 동작 |
|---|---|
| `item_set_init(&set, buckets, bucket_count)` | 성공 시 `true`, 배열이 `NULL`이거나 버킷 수가 0이면 `false` 반환 |
| `item_set_get_bucket_count(&set)` | 버킷 수 반환 |
| `item_set_insert(&set, &one)` | 삽입 성공 시 `true` 반환. 키가 중복되면 기존 항목을 유지하고 `false` 반환 |
| `item_set_find(&set, key)` | 일치하는 항목의 포인터(`struct item*`) 또는 `NULL` 반환 |
| `item_set_remove(&set, &one)` | 지정한 항목의 연결 해제 |

**버킷 3개를 사용하는 [충돌 예제](../../../examples/basic/src/hashset.c)**

1. 키 `1`과 `4`를 차례로 삽입합니다. 두 키 모두 버킷 `1`에 배정되어 `4 → 1` 순서로 연결됩니다.
2. `item_set_find(&set, 1)`로 키가 `1`인 항목을 찾아 삭제합니다.
3. `LWC_FOREACH`로 순회하면 키가 `4`인 항목만 남아 있습니다.

## 기본 키

- **헤더** — [`<lwc/key.h>`](../../../include/lwc/key.h) (`<lwc/hashset.h>`, `<lwc/hashmap.h>`, `<lwc/rbtree.h>`, `<lwc/avltree.h>`, `<lwc/heap.h>`에 포함)
- **인자** — 항목 또는 생성된 맵 엔트리에서 키로 사용할 멤버 이름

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

- **정렬 순서** — 트리와 힙에서 모든 기본 키의 기본 순서는 오름차순(`_ASC`)입니다. 예를 들어 `LWC_KEY_UINT(key)`와 `LWC_KEY_UINT_ASC(key)`는 같은 뜻입니다. 내림차순은 `LWC_KEY_UINT_DESC(key)`, `LWC_KEY_STR_DESC(name)`처럼 `_DESC`를 붙여 지정합니다. 접미사는 해시 집합과 해시 맵의 동작에 영향을 주지 않습니다.
- **정수** — 해시 계산에는 `size_t`로 변환한 값을 사용하고 비교에는 원래 타입을 사용합니다.
- **고정폭 정수** — `<stdint.h>`에서 해당 타입을 제공할 때 사용할 수 있습니다.
- **문자열** — 대소문자를 구분해 내용을 비교합니다. 항목이 연결된 동안 널 종료 문자열의 메모리와 내용을 유지합니다.

## 사용자 정의 키

| 키 정의 | 지원 자료구조 | 같은 키로 판단하는 조건 |
|---|---|---|
| `LWC_KEY_CUSTOM(type, member, compare_fn, hash_fn)` | 해시 집합, 해시 맵, 레드 블랙 트리, AVL 트리, 이진 힙 | `compare_fn(a, b) == 0` |
| `LWC_KEY_HASHED(type, member, hash_fn, equal_fn)` | 해시 집합, 해시 맵 | `equal_fn(a, b)`가 `true` 반환 |
| `LWC_KEY_ORDERED(type, member, compare_fn)` | 레드 블랙 트리, AVL 트리, 이진 힙 | `compare_fn(a, b) == 0` |

각 함수는 키를 값으로 받으며 `<lwc/template.h>`를 포함하기 전에 선언합니다.
`compare_fn`은 첫 번째 키가 두 번째 키보다 앞서면 음수, 같으면 0, 뒤따르면 양수인 `int`를 반환합니다.
`equal_fn`은 두 키가 같은지 `bool`로 반환합니다. `hash_fn`은 키 하나를 받아 `size_t`를 반환합니다. 같은 키는 같은 해시값을 가져야 합니다.

[키 공유 테스트](../../../test/unit/src/tmpl/custom_key.c)에서는 키를 한 번 정의하고 자료구조마다 별도의 노드를 사용합니다.

```c
#define BINARY_KEY LWC_KEY_CUSTOM(struct binary_key, key, compare_key, hash_key)

#define LWC_TEMPLATE LWC_HASHSET(item_set, struct item, hash_node, BINARY_KEY)
#include <lwc/template.h>

#define LWC_TEMPLATE LWC_RBTREE(item_tree, struct item, tree_node, BINARY_KEY)
#include <lwc/template.h>
```

## 기본 API

1. `lwc_hashset_init(&set, buckets, bucket_count)`로 초기화합니다.
2. `index = hash % set.bucket_count`로 버킷 인덱스를 계산합니다.
3. `buckets[index]`부터 `next`를 따라가며 키를 직접 비교하고 중복 여부를 확인합니다.
4. `lwc_hashset_insert(&set, index, node)`로 버킷 맨 앞에 노드를 연결합니다. 인덱스가 범위를 벗어나면 `false`를 반환합니다.

## 시간 복잡도

| 연산 | 평균 | 최악 |
|---|---|---|
| 초기화, 비우기 | O(b) | O(b) |
| 타입별 API의 키 삽입 및 조회 | O(1) | O(n) |
| 위치를 아는 항목 삭제 | O(1) | O(1) |
| 전체 버킷과 항목 순회 | O(b + n) | O(b + n) |

- **기호** — `n`은 항목 수, `b`는 버킷 수
- **키 연산 비용** — 해시 계산과 비교는 각각 O(1)로 가정합니다.
- **평균 시간의 전제** — 해시값이 고르게 분포하고 버킷당 평균 항목 수가 일정한 경우
