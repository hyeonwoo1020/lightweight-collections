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
| `LWC_ENABLE_SANITIZERS` | `OFF` | 지원하는 GCC 및 Clang 환경에서 AddressSanitizer와 UndefinedBehaviorSanitizer 활성화 |
| `LWC_BUILD_RANDOMIZED_TESTS` | `OFF` | `BUILD_TESTING=ON`일 때 [기본 자료구조의 무작위 테스트](../../test/randomized/README.md) 추가 |
| `LWC_BUILD_BENCHMARKS` | `OFF` | `BUILD_TESTING=ON`일 때 [기본 자료구조의 벤치마크](../../test/benchmark/README.md) 추가 |
| `LWC_ENABLE_COVERAGE` | `OFF` | GCC에서 [단위 테스트 커버리지 측정](../../test/coverage/README.md) 활성화 |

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
