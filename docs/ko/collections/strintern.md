# 문자열 인터닝

[자료구조 목록](../../../README.ko.md#자료구조-목록) · [할당자 설정](../allocator.md) · [`strintern.h`](../../../include/lwc/strintern.h) · [English](../../collections/strintern.md)

`-DLWC_ENABLE_ALLOCATOR=ON`으로 빌드하고 [`<lwc/strintern.h>`](../../../include/lwc/strintern.h)를 포함한 뒤 `lwc::lwc`를 연결합니다. 문자열 인터닝 테이블(`struct lwc_strintern`)은 내용이 같은 C 문자열의 복사본을 하나만 보관합니다. 같은 테이블에서 얻은 유효한 포인터끼리는 주소를 비교해 문자열이 같은지 확인할 수 있습니다.

[토픽 이름 공유 예제](../../../examples/basic/src/strintern.c)에서 송신자와 수신자가 각각 `"temperature"`로 `lwc_strintern_acquire`를 호출합니다. 둘은 같은 포인터를 받고 참조를 하나씩 갖습니다. 송신자가 참조를 반환해도 수신자는 문자열을 계속 읽을 수 있습니다. 수신자까지 참조를 반환하면 테이블이 복사본을 해제합니다.

- **초기화** — 호출자가 `struct lwc_avltree` 배열을 준비하고 `lwc_strintern_init(&table, buckets, bucket_count)`를 호출합니다. 초기화 시 동적 할당은 없으며 배열이 `NULL`이거나 버킷 수가 0이면 `false`를 반환합니다. 테이블을 사용하는 동안 배열의 주소를 유지하고 해당 테이블 전용으로 사용합니다. `LWC_STRINTERN_INITIALIZER`는 테이블의 필드를 0으로만 초기화합니다.
- **조회** — 32비트 djb2 해시값으로 `hash % bucket_count`를 계산해 버킷을 선택합니다. 해당 버킷에 서로 다른 문자열이 M개일 때 AVL 트리에서 O(log M)개의 노드를 방문합니다. 키의 상위 32비트에는 문자열의 바이트 길이, 하위 32비트에는 해시값을 저장합니다. 길이순 정렬은 각 버킷 안에서만 유지됩니다. 두 값이 모두 같으면 원본 바이트를 비교해 해시 충돌을 구분합니다.
- **공유** — `lwc_strintern_acquire`는 호출에 성공할 때마다 참조를 하나씩 획득합니다. 빈 문자열을 허용하고 대소문자를 구분합니다. 입력이 `NULL`이거나 종료 문자를 제외한 길이가 `UINT32_MAX`바이트를 초과할 때, 또는 할당 실패나 오버플로가 발생할 때는 테이블을 변경하지 않고 `NULL`을 반환합니다. `lwc_strintern_get_count`는 서로 다른 문자열 수를 반환합니다.
- **수명** — 참조를 획득할 때마다 같은 테이블과 반환받은 포인터로 `lwc_strintern_release`를 한 번씩 호출합니다. 다른 참조가 남아 있으면 O(1), 마지막 참조를 반환하면 저장된 해시값으로 버킷을 찾아 O(log M)에 항목을 삭제합니다. `lwc_strintern_clear`는 모든 버킷을 순회하며 참조를 무효화합니다. 같은 버킷 배열로 테이블을 바로 재사용할 수 있습니다.
