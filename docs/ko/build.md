# 빌드 및 테스트

[자료구조 목록](../../README.ko.md#자료구조-목록) · [할당자 설정](allocator.md) · [English](../build.md)

## CMake 빌드

- **빌드 도구** — CMake 3.20 이상
- **실행 위치** — 저장소 루트
- **단독 빌드 기본값** — 정적 라이브러리와 단위 테스트를 빌드합니다. 단일 구성 생성기에서 빌드 타입을 지정하지 않으면 `RelWithDebInfo`를 사용합니다.

**예제 포함 빌드 및 단위 테스트 실행**

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DLWC_ENABLE_EXAMPLES=ON
cmake --build build --config Release
ctest --test-dir build -C Release -L unit --output-on-failure
```

| CMake 옵션 | 기본값 | 활성화 시 동작 |
|---|---|---|
| `BUILD_SHARED_LIBS` | `OFF` | 공유 라이브러리 빌드 |
| `BUILD_TESTING` | `ON` | 단독 빌드에서 단위 테스트 빌드 및 등록 |
| `LWC_INSTALL` | 단독 빌드 시 `ON`, 하위 디렉터리로 추가 시 `OFF` | 라이브러리, 헤더, 라이선스 및 CMake 패키지 설치 |
| `LWC_ENABLE_EXAMPLES` | `OFF` | [기본 예제와 심화 예제](../../examples/README.md) 빌드. `LWC_ENABLE_ALLOCATOR=ON`이면 동적 예제, 문자열 인터닝, 사용자 정의 할당자 예제도 빌드 |
| `LWC_ENABLE_ALLOCATOR` | `OFF` | [할당자 설정 API](../../include/lwc/allocator.h), [동적 템플릿](templates.md#동적-저장-공간), [문자열 인터닝](collections/strintern.md) 활성화 |
| `LWC_ENABLE_WERROR` | `OFF` | 컴파일러 경고를 오류로 처리 |
| `LWC_ENABLE_DEBUG_CHECKS` | `OFF` | [실행 중 API 전제 조건 검사](#실행-중-api-전제-조건-검사) |
| `LWC_ENABLE_SANITIZERS` | `OFF` | 지원하는 GCC 및 Clang 환경에서 AddressSanitizer와 UndefinedBehaviorSanitizer 활성화. UBSan이 첫 오류를 보고하면 해당 프로세스가 즉시 종료되고 테스트가 실패합니다. |
| `LWC_BUILD_RANDOMIZED_TESTS` | `OFF` | `BUILD_TESTING=ON`일 때 [기본 자료구조의 무작위 테스트](../../test/randomized/README.md) 추가 |
| `LWC_BUILD_BENCHMARKS` | `OFF` | `BUILD_TESTING=ON`일 때 [기본 자료구조의 벤치마크](../../test/benchmark/README.md) 추가 |
| `LWC_ENABLE_COVERAGE` | `OFF` | GCC에서 [단위 테스트 커버리지 측정](../../test/coverage/README.md) 활성화 |

## CMake 프리셋

저장소 루트에서 다음 명령을 실행합니다. 다른 구성을 사용하려면 구성, 빌드, 테스트 명령의 `sanitizer`를 모두 같은 프리셋 이름으로 바꿉니다. 각 프리셋은 `build/<이름>` 디렉터리를 따로 사용합니다.

```sh
cmake --list-presets
cmake --preset sanitizer
cmake --build --preset sanitizer
ctest --preset sanitizer
```

| 프리셋 | 빌드 타입 | 빌드 및 테스트 범위 |
|---|---|---|
| `debug` | Debug | 할당자와 [런타임 검사](#실행-중-api-전제-조건-검사)를 켜고 예제를 빌드한 뒤 단위 테스트를 실행합니다. |
| `release` | Release | 기본 라이브러리 기능으로 최적화 빌드 후 단위 테스트를 실행합니다. |
| `sanitizer` | Debug | `debug`에 ASan, UBSan, 경고의 오류 처리, 무작위 테스트를 추가합니다. Sanitizer를 지원하는 GCC 또는 GNU 방식의 드라이버를 사용하는 Clang이 필요합니다. |
| `coverage` | Debug | GCC로 할당자 기능을 포함한 단위 테스트 커버리지를 측정합니다. HTML 보고서는 [커버리지 안내](../../test/coverage/README.md)에 따라 생성합니다. |
| `benchmark` | Release | [벤치마크](../../test/benchmark/README.md)만 빌드하고 실행해 측정값을 출력합니다. |
| `randomized` | RelWithDebInfo | [무작위 테스트](../../test/randomized/README.md)만 빌드하고 실행합니다. |

[CMakePresets.json](../../CMakePresets.json)의 기본 생성기는 `Unix Makefiles`입니다. 다른 생성기를 사용하려면 처음 구성할 때 `cmake --preset debug -G Ninja`처럼 지정합니다. 개인용 프리셋은 `CMakeUserPresets.json`에 작성합니다.

## 실행 중 API 전제 조건 검사

다른 리스트의 노드를 삭제하거나 같은 블록을 메모리 풀에 두 번 반환하는 실수는 유효한 메모리에 쓰면서 자료구조를 손상시킬 수 있습니다. `LWC_ENABLE_DEBUG_CHECKS`를 켜면 이런 호출을 변경 전에 감지합니다.

```sh
cmake -S . -B build/checks -DCMAKE_BUILD_TYPE=Debug -DLWC_ENABLE_DEBUG_CHECKS=ON
cmake --build build/checks --config Debug
ctest --test-dir build/checks -C Debug -L unit --output-on-failure
```

검사에 실패하면 파일, 줄 번호, 함수 이름, 실패한 조건을 표준 오류에 출력하고 `abort()`를 호출합니다. 예를 들어 `lwc_linkedlist_remove`에서 `lwc_linkedlist_contains_node(self, node)`가 실패했다면 호출자가 넘긴 리스트에 해당 노드가 없습니다. 디버거에서 `lwc_debug_fail`에 중단점을 설정하고 호출 스택을 확인하세요.

| 대상 | 검사하는 예 |
|---|---|
| 리스트, 트리, 해시 집합, 힙 | 같은 노드의 중복 연결, 잘못된 삽입 위치, 소속이 다른 노드의 삭제, 힙 인덱스 불일치 |
| 큐, 스택, 덱, 배열 리스트, 해시 맵 | 값을 꺼내거나 조회할 때 출력 주소가 내부 저장 배열에 포함되는지 확인 |
| 해시 집합과 해시 맵 | 버킷 수가 0인 상태에서 키 조회 |
| 메모리 풀과 문자열 인터닝 | 이미 반환한 블록의 재반환, 해당 테이블에서 발급하지 않은 문자열 포인터의 반환 |

가득 찬 고정 용량 큐에 삽입하면 기존처럼 `false`를 반환합니다. 검사는 `NDEBUG`와 무관하며 `lwc::lwc`를 연결하면 애플리케이션에서 생성하는 템플릿에도 적용됩니다. 직접 컴파일할 때는 애플리케이션과 라이브러리 소스 모두에 `-DLWC_ENABLE_DEBUG_CHECKS`를 지정합니다.

구조체 크기는 그대로입니다. 일부 검사는 전체 노드나 저장 공간을 순회하므로 벤치마크에서는 끄세요. 삽입할 노드가 다른 컬렉션에 이미 연결되어 있는지, 블록이 다른 풀에서 할당됐는지까지는 추적하지 않습니다. 메모리 접근 오류도 확인하려면 지원되는 환경에서 `-DLWC_ENABLE_SANITIZERS=ON`을 추가하세요.

## 예제별 컴파일

저장소 루트에서 C99 컴파일러로 다음 명령을 실행합니다. 고정 용량 큐는 헤더만으로 사용할 수 있습니다.

```sh
cc -std=c99 -Iinclude examples/basic/src/queue.c -o queue
./queue
```

[타이머 스케줄러](../../examples/advanced/src/timer_scheduler.c)는 힙으로 만료 순서를 관리하고 해시 집합으로 ID를 조회합니다. 타이머 객체는 고정 크기 메모리 풀에서 할당합니다.

```sh
cc -std=c99 -Iinclude examples/advanced/src/timer_scheduler.c src/lwc_heap.c src/lwc_hashset.c src/lwc_mempool.c -o timer_scheduler
./timer_scheduler
```

문자열 인터닝은 버킷에 AVL 트리를 사용하고 문자열 복사본을 저장할 때 라이브러리의 할당자를 사용합니다. 애플리케이션과 라이브러리 소스를 컴파일할 때 모두 `LWC_ENABLE_ALLOCATOR`를 정의합니다.

```sh
cc -std=c99 -Iinclude -DLWC_ENABLE_ALLOCATOR examples/basic/src/strintern.c src/lwc_strintern.c src/lwc_avltree.c src/lwc_allocator.c -o strintern
./strintern
```

[동적 큐 예제](../../examples/dynamic/src/queue.c)에 필요한 구현 파일은 `src/lwc_allocator.c` 하나입니다. 큐가 두 칸에서 네 칸으로 늘어나도 먼저 넣은 항목부터 꺼낼 수 있습니다.

```sh
cc -std=c99 -Iinclude -DLWC_ENABLE_ALLOCATOR examples/dynamic/src/queue.c src/lwc_allocator.c -o dynamic_queue
./dynamic_queue
```

## 다른 CMake 프로젝트에서 lwc 사용하기

**소스에서 빌드** — 프로젝트의 `lightweight-collections` 하위 디렉터리에 이 저장소를 두고, 상위 `CMakeLists.txt`에서 `my_app` 타깃을 정의한 뒤 다음 두 줄을 추가합니다.

```cmake
add_subdirectory(lightweight-collections)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

상위 프로젝트의 빌드 타입을 그대로 유지하며, 상위 프로젝트에서 `BUILD_TESTING`을 켜도 lwc 테스트는 빌드하지 않습니다. `add_subdirectory()`로 추가하면 기존 `lwc` 타깃도 사용할 수 있습니다.

**설치한 패키지 사용** — 라이브러리 저장소 루트에서 다음 명령을 실행합니다. `/path/to/prefix`는 원하는 설치 경로로 바꿉니다.

```sh
cmake -S . -B build/install -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/install --config Release
cmake --install build/install --config Release --prefix /path/to/prefix
```

애플리케이션의 CMake 구성 시 `-DCMAKE_PREFIX_PATH=/path/to/prefix`를 지정하고, 애플리케이션의 `CMakeLists.txt`에서 설치한 타깃을 연결합니다.

```cmake
find_package(lwc CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE lwc::lwc)
```

설치 전에도 같은 `find_package()` 호출을 사용할 수 있습니다. `LWC_INSTALL=ON`으로 lwc를 빌드한 뒤 애플리케이션을 구성할 때 `-Dlwc_DIR=/path/to/lightweight-collections/build/install`로 라이브러리의 빌드 디렉터리를 지정합니다.
