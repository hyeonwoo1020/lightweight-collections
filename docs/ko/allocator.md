# 할당자 설정

[자료구조 목록](../../README.ko.md#자료구조-목록) · [동적 저장 공간](templates.md#동적-저장-공간) · [문자열 인터닝](collections/strintern.md) · [English](../allocator.md)

`-DLWC_ENABLE_ALLOCATOR=ON`으로 빌드하고 `<lwc/allocator.h>`를 포함한 뒤 `lwc::lwc`를 연결합니다. 동적 자료구조와 문자열 인터닝 테이블은 전역 할당자를 공유하며 기본 함수 쌍은 `malloc`과 `free`입니다. 사용자 정의 할당자는 각 저장 타입에 필요한 정렬을 보장해야 합니다.

사용자 정의 할당자는 최초 할당 전에 설정합니다. **할당된 메모리가 남아 있는 동안에는 할당자를 변경하지 않습니다.** 변경하려면 모든 동적 자료구조에 `fini`를 호출하고 모든 문자열 인터닝 테이블을 비운 뒤 이 할당자로 할당한 나머지 메모리도 모두 해제합니다. 이 규약은 호출자가 지켜야 하며 여러 스레드에서 할당자 사용과 변경이 겹치지 않도록 동기화합니다.

`lwc_set_allocator(&allocator)`는 `struct lwc_allocator`의 두 함수 포인터를 복사합니다. 인자나 함수 포인터 중 하나라도 `NULL`이면 기존 설정을 유지하고 `false`를 반환합니다. `lwc_get_allocator()`는 현재 함수 쌍의 복사본을 반환합니다.
