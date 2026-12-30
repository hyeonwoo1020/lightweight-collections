# 내부 구조

[빠른 시작](../../README.ko.md#빠른-시작) · [템플릿 사용법](templates.md) · [연결 리스트](#연결-리스트에-항목을-추가하는-과정) · [큐](#큐와-덱이-공유하는-원형-배열) · [키 연산](#키-연산을-선택하는-과정) · [English](../architecture.md)

[빠른 시작](../../README.ko.md#빠른-시작)의 `item_list_add_last`를 검색하면 호출하는 코드는 보이지만 함수 정의는 찾기 어렵습니다. `item_list`는 예제에서 정한 이름이고, 전처리기가 이 이름에 `_add_last`를 붙여 함수 정의를 만들기 때문입니다.

**연결 리스트**와 **큐** 예제에서 여러 자료구조가 템플릿 구현을 공유하는 방식을 살펴봅니다. **해시 집합** 예제에서는 생성된 함수와 별도로 컴파일한 함수가 어떻게 함께 동작하는지 확인합니다.

## 설계와 디렉터리 구조

`lwc`는 기본 설정에서 호출자가 준비한 메모리를 사용합니다. 각 템플릿은 항목 타입에 맞는 자료구조의 상태와 공개 연산을 정의합니다. 두 연결 리스트와 고정 용량 힙, 고정 용량 메모리 풀은 헤더만으로 동작합니다.

여러 자료구조에서 사용하는 노드 변환, 원형 배열, 검색, 저장 공간 확장 코드는 `internal/`에서 공유합니다. 해시 테이블과 트리는 버킷 연결, 순회, 균형 조정 등에 별도로 컴파일한 함수를 사용합니다.

| 위치 | 구현을 읽을 때 확인할 내용 |
|---|---|
| [`include/lwc/`](../../include/lwc/) | 자료구조별 공개 헤더에 타입, 템플릿 매크로, 생성할 연산을 함께 정의합니다. |
| [`include/lwc/template.h`](../../include/lwc/template.h) | 자료구조의 헤더를 선택하고 타입 하나를 생성하는 데 필요한 매크로를 설정합니다. |
| [`include/lwc/internal/`](../../include/lwc/internal/) | 공통 알고리즘, 상태와 함수 선언, 키 연산 설정, 오류 진단, 디버그 검사를 확인합니다. |
| [`src/`](../../src/) | 노드 연결과 트리 회전 등의 공통 연산, 할당자, 문자열 인터닝 등 별도로 컴파일하는 구현을 찾습니다. |

자료구조 헤더는 두 부분으로 나뉩니다. 헤더 가드 안에서는 노드 타입과 설정 매크로를 한 번만 정의합니다. 사용자가 `<lwc/template.h>`를 포함하면 이 파일은 `LWC_TMPL_GENERATE`를 정의하고 선택한 자료구조 헤더를 다시 읽습니다. 이때 헤더 가드 밖에서 타입 하나와 해당 함수를 생성합니다.

선택한 헤더는 다른 헤더를 포함하기 전에 `LWC_TMPL_GENERATE`를 해제합니다. 덕분에 해시 맵을 생성할 때 해시 집합 헤더의 버킷 노드를 사용해도 해시 집합이 함께 생성되지 않습니다. 생성된 타입의 내부 필드와 `internal/`의 선언은 구현에 따라 바뀔 수 있습니다.

## 연결 리스트에 항목을 추가하는 과정

[연결 리스트 예제](../../examples/basic/src/linkedlist.c)는 항목 안에 연결용 노드를 둡니다. 이런 구조를 **침투형 자료구조**라고 합니다.

```c
#include <lwc/linkedlist.h>

struct item {
	int value;
	struct lwc_linkedlist_node node;
};

#define LWC_TEMPLATE LWC_LINKEDLIST(item_list, struct item, node)
#include <lwc/template.h>
```

### 타입별 함수와 공통 코드

아래는 전처리 결과에서 삽입에 필요한 부분만 발췌한 코드입니다.

```c
typedef struct item_list {
	struct lwc_linkedlist_node* head;
	struct lwc_linkedlist_node* tail;
	size_t count;
} item_list;

static inline void item_list_add_last(item_list* lwc_self, struct item* lwc_item) {
	item_list_link(lwc_self, lwc_self->tail, NULL, &lwc_item->node);
}
```

`item_list_add_last(&list, &one)`은 기존 꼬리와 `NULL`을 새 노드의 양쪽 이웃으로 지정해 `item_list_link`를 호출합니다. 이 함수는 기존 꼬리의 `next`와 리스트의 `tail`을 새 노드로 바꾸고 항목 수를 늘립니다. 빈 리스트에서는 새 노드가 머리와 꼬리를 겸합니다.

[두 리스트가 공유하는 템플릿](../../include/lwc/internal/list.h)이 두 함수를 모두 생성합니다. [이중 연결 리스트](../../include/lwc/linkedlist.h)는 `LWC_TMPL_DOUBLY_LINKED`를 정의해 `prev`를 갱신하는 코드도 포함합니다.

### 노드에서 항목으로 돌아가기

`one`과 `two`를 차례로 추가하면 리스트는 두 객체 안에 있는 노드를 직접 가리킵니다.

```text
  list.head                              list.tail
      |                                      |
      v                                      v
   one.node  ---------- next ---------->  two.node
             <--------- prev -----------
```

`item_list_get_first(&list)`는 [리스트 공통 템플릿](../../include/lwc/internal/list.h)에서 머리 노드 `&one.node`를 읽어 [`item_list_from_node`](../../include/lwc/internal/from_node.h)에 넘깁니다. 이 함수는 `NULL`이면 그대로 반환하고, 유효한 노드라면 [`LWC_TMPL_ITEM_ADDRESS`](../../include/lwc/template.h)로 항목의 시작 주소를 구합니다.

```text
&one                              &one.node
  |                                   |
  v                                   v
  [ value | optional padding          | node.prev | node.next ]
  <--- offsetof(struct item, node) --->
```

`offsetof`는 패딩을 포함한 바이트 단위 거리입니다. 노드 주소를 `char*`로 변환하고 이 거리만큼 빼면 `&one`을 얻습니다. 따라서 연결된 동안에는 객체의 주소를 유지해야 합니다. 두 리스트에 동시에 연결하려면 [단위 테스트의 항목 정의](../../test/unit/src/tmpl/linkedlist_tmpl.h)처럼 각 리스트에 별도의 노드를 지정합니다. [노드 수명](memory.md#노드-수명)에서 삭제와 비우기의 차이를 확인할 수 있습니다.

### 전처리기가 함수 이름을 만드는 과정

[`linkedlist.h`](../../include/lwc/linkedlist.h)의 `LWC_LINKEDLIST`를 펼치면 다음 여섯 필드가 나옵니다.

```text
("lwc/linkedlist.h", item_list, struct item, node, (), 0)
```

[`template.h`](../../include/lwc/template.h)는 `LWC_TMPL_APPLY`로 이 목록을 선택 매크로에 전달합니다. 첫 필드는 포함할 헤더를 결정합니다. 다음 세 필드는 각각 `LWC_TYPE`, `LWC_ITEM_TYPE`, `LWC_NODE_MEMBER`로 사용합니다. 마지막 두 필드는 추가 옵션과 동적 저장 공간 사용 여부입니다. 이 리스트는 옵션이 없고 동적 저장 공간을 사용하지 않습니다.

[`internal/list.h`](../../include/lwc/internal/list.h)에서 `LWC_NAME(_add_last)`를 찾으면 앞에서 본 함수 정의가 나옵니다. `LWC_NAME`은 `LWC_TYPE`을 먼저 펼친 뒤 `##`로 `item_list`와 `_add_last`를 붙입니다.

`template.h`는 포함될 때마다 다른 타입을 생성할 수 있도록 중복 포함 방지 매크로를 두지 않습니다. 생성이 끝나면 `LWC_TEMPLATE`과 임시 매크로를 해제합니다. 저장소 루트에서 GCC나 Clang으로 다음 명령을 실행한 뒤 출력에서 `item_list_add_last`를 검색해 보세요.

```sh
cc -std=c99 -Iinclude -E -P examples/basic/src/linkedlist.c
```

## 큐와 덱이 공유하는 원형 배열

[큐 예제](../../examples/basic/src/queue.c)의 `int_queue_push`는 어디에서 배열에 값을 쓸까요?

1. `LWC_QUEUE(int_queue, int)`를 지정하면 `template.h`가 [`queue.h`](../../include/lwc/queue.h)를 다시 읽어 `int_queue`를 생성합니다.
2. 이 헤더는 `LWC_TMPL_PUSH_BACK`을 `LWC_NAME(_push)`로 정의합니다. [덱](../../include/lwc/deque.h)은 같은 매크로를 `LWC_NAME(_push_last)`로 정의합니다.
3. 두 헤더 모두 [`internal/circular.h`](../../include/lwc/internal/circular.h)를 포함합니다. 여기서 `LWC_TMPL_PUSH_BACK`을 검색하면 빈자리를 확인하고 `_slot(self, count)` 위치에 값을 쓰는 함수가 나옵니다.

용량이 2인 큐에 예제의 연산을 적용하면 배열 인덱스와 꺼내는 순서가 어떻게 달라지는지 볼 수 있습니다.

| 연산 직후 | `head` | `items[0]` | `items[1]` | 꺼내는 순서 |
|---|---:|---:|---:|---|
| 0과 10 삽입 | 0 | 0 | 10 | 0, 10 |
| 0 삭제 | 1 | 0 (빈 슬롯) | 10 | 10 |
| 20 삽입 | 1 | 20 | 10 | 10, 20 |

고정 용량 큐는 [모든 연산을 헤더에 구현](templates.md#배열형-자료구조를-헤더에-구현한-이유)하므로 별도로 컴파일할 소스가 없습니다. [동적 큐 예제](../../examples/dynamic/src/queue.c)에서 30을 추가할 때는 [`internal/dynamic.h`](../../include/lwc/internal/dynamic.h)의 `_ensure_space`가 먼저 새 배열에 10과 20을 순서대로 복사합니다. 이때 사용하는 할당자는 [`lwc_allocator.c`](../../src/lwc_allocator.c)에서 제공합니다.

## 키 연산을 선택하는 과정

[해시 집합 예제](../../examples/basic/src/hashset.c)는 `LWC_KEY_UINT(key)`로 항목의 `unsigned int key` 멤버를 지정합니다. [`key.h`](../../include/lwc/key.h)는 키 타입, 멤버 이름, 해시 연산, 정렬 연산을 묶어 템플릿의 옵션 필드로 전달합니다.

[`internal/key_begin.h`](../../include/lwc/internal/key_begin.h)는 해시 집합과 맵에서 해시 계산에 `LWC_HASH_FN`을, 키 일치 검사에 `LWC_MATCH_FN`을 정의합니다. 균형 트리와 힙에서는 순서를 비교하는 `LWC_COMPARE_FN`을 정의합니다. 함수 생성이 끝나면 [`internal/key_end.h`](../../include/lwc/internal/key_end.h)가 사용한 매크로를 해제합니다.

| 자료구조 | 타입별 함수가 처리하는 일 | 공통 C 함수가 처리하는 일 |
|---|---|---|
| [해시 집합](../../include/lwc/hashset.h), [해시 맵](../../include/lwc/hashmap.h) | 해시값으로 버킷을 선택하고 키를 비교해 중복을 검사합니다. | [버킷에 노드를 연결하거나 분리합니다.](../../src/lwc_hashtable.c) |
| [AVL 트리와 레드 블랙 트리](../../include/lwc/internal/binary_tree.h) | 키를 비교해 삽입 위치를 찾습니다. | [노드 연결과 순회, 회전](../../src/lwc_binary_tree.h)을 공유하고 [AVL 트리](../../src/lwc_avltree.c) 또는 [레드 블랙 트리](../../src/lwc_rbtree.c)의 균형을 복구합니다. |
| [이진 힙](../../include/lwc/heap.h) | 항목의 키를 직접 비교하며 노드 포인터 배열을 재정렬합니다. | 없음 |

예를 들어 버킷이 3개이면 키 1과 4는 모두 버킷 1에 들어갑니다. `lwc_hashtable_link`가 새 노드를 버킷 맨 앞에 연결하므로 1과 4를 차례로 삽입하면 `4 → 1` 순서가 됩니다. `item_set_find(&set, 1)`은 [`_find_in_bucket`](../../include/lwc/internal/hash.h)에서 4와 1을 차례로 비교해 원래 항목을 찾습니다.

이 동작을 확인하려면 [버킷 연결 테스트](../../test/unit/src/hashset.c)의 `test_insert_prepends_to_matching_bucket`에서 노드의 연결을, [타입별 API 테스트](../../test/unit/src/tmpl/hashset.c)의 `test_find_compares_keys_along_chain`에서 키 비교 결과를 살펴보세요.

힙은 항목 타입과 비교 순서에 맞춰 `_sift`를 생성합니다. 컴파일러가 키 비교를 인라인으로 처리할 수 있지만 서로 다른 힙 타입을 많이 사용하면 재정렬 코드가 반복되어 실행 파일이 커질 수 있습니다. 코드 크기가 중요하면 실제 사용하는 타입을 모두 포함한 프로그램으로 측정하세요.
