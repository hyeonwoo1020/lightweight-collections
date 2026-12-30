# 이중 연결 리스트

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [노드 수명](../memory.md#노드-수명) · [`linkedlist.h`](../../../include/lwc/linkedlist.h) · [예제](../../../examples/basic/src/linkedlist.c) · [English](../../collections/linkedlist.md)

각 항목에 노드를 내장하면 리스트가 항목을 직접 연결합니다. 아래 코드는 리스트를 순회하면서 `1`과 `2`를 출력하고 [현재 항목을 삭제합니다](../templates.md#반복자-무효화). [빠른 시작](../../../README.ko.md#빠른-시작)과 같은 명령으로 컴파일할 수 있습니다.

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

- **노드 타입** — `struct lwc_linkedlist_node`
- **위치 지정 삽입** — `insert_before`와 `insert_after`의 기준 항목은 대상 리스트에 속해야 합니다.
- **순회** — [`LWC_FOREACH`](../../../include/lwc/foreach.h)는 현재 항목을 방문하기 전에 다음 노드를 저장합니다.
- **순회 중 삭제** — 현재 항목은 삭제할 수 있습니다. 순회를 이어갈 때까지 다음 노드의 연결과 메모리를 유지합니다.
- **비우기** — `clear`는 `head`, `tail`, `count`를 초기화합니다.

| 연산 | 시간 복잡도 (항목 수 n) |
|---|---|
| 초기화, 비우기, 항목 수 조회, 빈 리스트 확인 | O(1) |
| 맨 앞과 뒤에서 조회, 삽입, 삭제 | O(1) |
| 위치를 아는 항목의 앞뒤에 삽입하거나 해당 항목 삭제 | O(1) |
| 이전 또는 다음 항목으로 이동 | O(1) |
| 전체 순회, 값으로 항목 검색 | O(n) |
