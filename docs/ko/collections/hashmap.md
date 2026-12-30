# 해시 맵

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [`hashmap.h`](../../../include/lwc/hashmap.h) · [English](../../collections/hashmap.md)

키와 값을 별도 인자로 전달합니다. 맵이 생성한 엔트리에 둘을 함께 저장하므로 값에 키나 노드를 넣을 필요가 없습니다. 두 번째 템플릿 인자가 `entry->value`의 실제 타입입니다. [예제](../../../examples/basic/src/hashmap.c)에서는 문자열 키에 정수를 저장하고, 숫자 키 `42`와 `45`에 같은 항목의 주소 `&one`을 저장합니다.

```c
#include <lwc/hashmap.h>

#define LWC_TEMPLATE LWC_HASHMAP(count_map, int, LWC_KEY_STR(key))
#include <lwc/template.h>

struct item {
	int value;
};

#define LWC_TEMPLATE LWC_HASHMAP(item_map, struct item*, LWC_KEY_UINT(key))
#include <lwc/template.h>
```

- **저장 공간** — `item_map_bucket buckets[3]`과 `item_map_entry entries[2]`를 준비하면 버킷 3개에 최대 2개의 키를 저장할 수 있습니다. 두 배열의 주소를 유지합니다. 이 고정 용량 맵은 메모리를 할당하지 않습니다. [`LWC_HASHMAP_DYNAMIC`](../templates.md#동적-저장-공간)은 두 배열을 직접 관리하고 확장합니다.
- **키** — `LWC_KEY_UINT(key)`는 `entry->key` 멤버를 생성합니다. `node`와 `value`는 예약된 멤버 이름입니다. [기본 키](hashset.md#기본-키), `LWC_KEY_HASHED`, `LWC_KEY_CUSTOM`을 사용할 수 있습니다. 맵은 키를 값으로 복사합니다. 문자열 키는 포인터만 복사하므로 저장하는 동안 원본 문자열의 수명과 내용을 유지합니다.
- **값** — `insert`와 `update`는 전달한 값을 복사합니다. 포인터 값으로 `NULL`도 저장할 수 있습니다. 호출자는 해당 객체를 가리키는 엔트리가 있는 동안 객체의 수명을 유지합니다. 포인터를 교체해도 기존 객체는 해제되지 않습니다.
- **출력** — `int count`나 `struct item* item`처럼 저장 타입과 같은 출력 변수를 별도로 준비합니다. 저장된 값이 `0`이나 `NULL`이어도 `find`와 `remove`는 `true`를 반환합니다. 키가 없으면 `false`를 반환하고 출력값을 그대로 둡니다.

| 호출 | 동작 |
|---|---|
| `item_map_init(&map, buckets, 3, entries, 2)` | 빈 맵으로 초기화합니다. 배열이 `NULL`이거나 크기가 0이면 맵과 두 배열을 그대로 두고 `false`를 반환합니다. |
| `item_map_get_bucket_count(&map)` | 버킷 수를 반환합니다. |
| `item_map_insert(&map, 42, &one)` | 값을 복사하고 `true`를 반환합니다. 키가 중복되거나 맵이 가득 차면 기존 항목을 유지하고 `false`를 반환합니다. |
| `item_map_update(&map, 42, &two)` | 맵이 가득 차 있어도 기존 키의 값만 교체하고 `true`를 반환합니다. 키가 없으면 맵을 그대로 두고 `false`를 반환합니다. |
| `item_map_contains(&map, 42)` | 값을 복사하지 않고 키가 있는지 확인합니다. 키가 있으면 `true`를 반환합니다. |
| `item_map_find(&map, 42, &item)` | 저장된 포인터를 `item`에 복사하고 `true`를 반환합니다. 출력 인자가 `NULL`이면 `false`를 반환합니다. |
| `item_map_remove(&map, 42, &item)` | 삭제한 항목의 포인터를 `item`에 복사하고 `true`를 반환합니다. 값을 버리려면 `NULL`을 전달합니다. 빈자리는 즉시 재사용할 수 있습니다. |
| `item_map_clear(&map)` | 맵을 비우고 모든 엔트리 슬롯을 다시 사용할 수 있게 합니다. |
| `LWC_FOREACH(item_map, &map, entry)` | 버킷을 인덱스 오름차순으로 방문하고 각 버킷에서는 최근에 삽입한 순서로 `const item_map_entry*`를 반환합니다. 순회 중에 값을 갱신해도 순서는 유지됩니다. 다음으로 넘어가기 전에 현재 엔트리를 키로 삭제할 수 있습니다. |

키 연산이 O(1)이고 해시값이 고르게 분포하며 버킷당 평균 항목 수가 일정하면 삽입, 조회, 갱신, 삭제는 평균 O(1)입니다. 최악의 경우 O(n)입니다. 버킷이 b개이고 항목이 n개일 때 초기화와 비우기는 O(b), 전체 순회는 O(b + n)입니다.
