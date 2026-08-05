# S32K144 GPIO Polling and Rising Edge Toggle

S32K144EVB-Q100에서 다음 동작을 확인하기 위한 최소 Register-level 예제다.

| 입력 | 출력 | 동작 |
|---|---|---|
| SW2, PTC12 | Blue LED, PTD0 | 버튼을 누르는 동안 ON |
| SW3, PTC13 | Red LED, PTD15 | Rising Edge마다 상태 토글 |

## 대상 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| 접근 방식 | RTD Register Definition Header를 사용한 직접 Register 접근 |
| Scheduling | Bare-metal Polling |
| Debounce | 미적용 |

## 파일

- [`main.c`](main.c): SW2 Level 제어와 SW3 Rising Edge 토글
- [관련 실습](../../../labs/s32k144/gpio-input-output-polling.md)
- [레지스터 설명](../../../curriculum/s32k144/gpio/gpio-registers-and-pin-control.md)

## 프로젝트 적용

1. S32K144용 프로젝트를 생성한다.
2. 사용 중인 RTD Package에서 다음 Header가 제공되는지 확인한다.
   - `S32K144_GPIO.h`
   - `S32K144_PCC.h`
   - `S32K144_PORT.h`
3. 프로젝트의 기존 `main.c`와 예제 코드를 비교하여 필요한 부분만 반영한다.
4. Startup Code가 Watchdog과 Clock을 어떻게 처리하는지 확인한다.
5. Pin 설정 도구 또는 다른 초기화 코드가 PTC12, PTC13, PTD0, PTD15를
   다시 설정하지 않는지 확인한다.
6. 빌드 후 Register View에서 `PCC`, `PCR`, `PDDR`, `PDIR`, `PDOR`를 확인한다.

## 코드 설계 의도

- `PDIR`은 Loop마다 한 번만 읽어 입력 Snapshot을 만든다.
- `PSOR`, `PCOR`, `PTOR`에는 `|=`가 아니라 직접 대입한다.
- Active-Low LED의 출력 Latch를 High로 Preload한 뒤 출력 Driver를 활성화한다.
- SW3의 이전 상태는 부팅 시 실제 입력으로 초기화한다.
- Edge 검출과 Debounce를 분리한다. 현재 코드는 Edge만 검출한다.

## 현재 제한

- Software Debounce가 없다.
- Polling Loop에 긴 Blocking 작업이 추가되면 입력을 놓치거나 응답이 늦어질 수 있다.
- Compiler, Debug Probe, Board VDD 설정은 아직 기록되지 않았다.
- Register View의 실제 값과 계측기 측정값은 아직 없다.
- RTD Header의 공식 Field Macro 이름은 추가 확인이 필요하다.

## 검증 상태

| 항목 | 상태 |
|---|---|
| 코드 구현 | 완료 |
| 보드 LED 동작 | 완료 |
| Register View 기록 | 미완료 |
| 반복 바운싱 시험 | 추가 확인 필요 |
| 전압·전류·파형 측정 | 실측 전 |
| 최신 Reference Manual 대조 | 진행 필요 |

## 출처와 라이선스

코드는 사용자 실습에서 작성한 Register-level 예제를 정리한 것이다.
NXP 공식 문서와 Cookbook은 동작 분석을 위한 참고 자료이며 원문을 저장소에
복사하지 않는다. 세부 문서 목록은
[`references/s32k144-gpio-document-index.md`](../../../references/s32k144-gpio-document-index.md)를
참고한다.
