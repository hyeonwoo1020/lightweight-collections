# 이중 연결 리스트

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [빠른 시작](../../../README.ko.md#빠른-시작) · [노드 수명](../memory.md#노드-수명) · [`linkedlist.h`](../../../include/lwc/linkedlist.h) · [예제](../../../examples/basic/src/linkedlist.c) · [English](../../collections/linkedlist.md)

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
