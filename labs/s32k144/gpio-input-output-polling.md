---
title: S32K144 GPIO Input and Output Polling Lab
document_type: lab
status: hardware-tested
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
verification:
  document_checked: false
  code_tested: true
  register_checked: false
  hardware_tested: true
  measured: false
  fault_tested: false
last_verified: 2026-08-05
---

# S32K144 GPIO Input and Output Polling Lab

SW2(PTC12) 입력으로 Blue LED(PTD0)를 레벨 제어하고, SW3(PTC13)의
소프트웨어 Rising Edge를 검출하여 Red LED(PTD15)를 토글한다.

> 실제 LED 동작은 구현 완료 상태를 기준으로 기록했다. Register View의 실제 값,
> 버튼 파형, LED 전류 및 응답 시간은 아직 측정하지 않았다.

## 관련 문서

- [GPIO Pin Control과 Register 구조](../../curriculum/s32k144/gpio/gpio-registers-and-pin-control.md)
- [실행 코드](../../examples/s32k144/gpio-polling-edge-toggle/main.c)
- [예제 적용 방법](../../examples/s32k144/gpio-polling-edge-toggle/README.md)
- [기준 자료](../../references/s32k144-gpio-document-index.md)

## 실습 목표

1. `PCC` Clock Gate, `PCR[MUX]`, `PDDR`, `PDIR`, `PSOR`, `PCOR`, `PTOR`의 관계를 확인한다.
2. Active-Low RGB LED를 안전한 초기 상태로 설정한다.
3. 동일한 `PDIR` Snapshot에서 SW2와 SW3 상태를 읽는다.
4. 이전 상태와 현재 상태를 비교해 SW3의 `0 → 1` 전이를 검출한다.
5. Polling, Edge 검출, Debounce를 서로 다른 문제로 구분한다.

## 대상 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| 구현 방식 | RTD Register Definition Header를 사용한 직접 Register 접근 |
| 입력 | SW2: PTC12, SW3: PTC13 |
| 출력 | Blue LED: PTD0, Red LED: PTD15 |
| 측정 장비 | 없음 |
| Compiler | 추가 확인 필요 |
| Debug Probe | 추가 확인 필요 |
| VDD 설정 | 추가 확인 필요 |

## 사전 확인

- PTC12와 PTC13이 실제로 입력 상태인지 확인한 뒤 버튼을 누른다.
- SW2와 SW3는 외부 Pull-down 회로이므로 해제 시 `0`, 누름 시 `1`이다.
- RGB LED는 Active-Low이므로 출력 `0`에서 켜지고 `1`에서 꺼진다.
- Startup Code 또는 다른 초기화 코드가 같은 Pin과 Watchdog을 변경하는지 확인한다.
## 현재 구현 기능

### 기본 과제 — SW2로 Blue LED 레벨 제어

- SW2를 누르면 Blue LED가 켜진다.
- SW2를 떼면 Blue LED가 꺼진다.
- SW2의 현재 입력 레벨을 그대로 LED 상태에 반영한다.
- 입력 확인 방식은 Polling이다.

```text
SW2 해제: PDIR[12] = 0 → PSOR[0] = 1 → PDOR[0] = 1 → Blue LED OFF
SW2 누름: PDIR[12] = 1 → PCOR[0] = 1 → PDOR[0] = 0 → Blue LED ON
```

### 변형 과제 — SW3로 Red LED 상태 토글

- SW3를 처음 누르면 Red LED가 켜진다.
- 버튼을 떼어도 Red LED는 켜진 상태를 유지한다.
- SW3를 다시 누르면 Red LED가 꺼진다.
- 버튼을 누르고 있는 동안에는 추가 토글하지 않는다.
- `0 → 1` Rising Edge에서만 `PTOR[15]`에 1을 쓴다.

```text
SW3 입력 0 → 1:
    PTOR[15]에 1 쓰기
    PDOR[15] 반전
    Red LED 상태 반전
```

---
## 구현 절차

1. `PCC_PORTC[CGC]`와 `PCC_PORTD[CGC]`를 활성화한다.
2. PTC12와 PTC13의 `PDDR` Bit를 0으로 설정한다.
3. PTC12와 PTC13의 `PCR`을 GPIO MUX와 Passive Filter로 설정한다.
4. PTD0과 PTD15의 출력 Latch를 `PSOR`로 High에 Preload한다.
5. PTD0과 PTD15의 `PCR`을 GPIO MUX로 설정한다.
6. PTD0과 PTD15의 `PDDR` Bit를 1로 설정한다.
7. 부팅 시점의 SW3 입력을 `sw3_prev`에 저장한다.
8. Main Loop에서 `PDIR`을 한 번 읽어 입력 Snapshot을 만든다.
9. SW2의 현재 Level에 따라 Blue LED를 `PCOR` 또는 `PSOR`로 제어한다.
10. SW3가 `0 → 1`로 바뀐 경우에만 `PTOR`로 Red LED를 토글한다.

전체 코드는 [`main.c`](../../examples/s32k144/gpio-polling-edge-toggle/main.c)에 둔다.
문서에는 핵심 Edge 조건만 중복해서 기록한다.

```c
sw3_now = ((input_state & SW3_MASK) != 0u) ? 1u : 0u;

if ((sw3_prev == 0u) && (sw3_now == 1u))
{
    IP_PTD->PTOR = RED_LED_MASK;
}

sw3_prev = sw3_now;
```

## 정상 판정 기준

| 항목 | 정상 기준 |
|---|---|
| 초기 상태 | Blue OFF, Red OFF |
| SW2 누름 | Blue ON |
| SW2 해제 | Blue OFF |
| SW3 첫 누름 | Red 상태 1회 반전 |
| SW3 계속 누름 | 추가 반전 없음 |
| SW3 해제 | Red 상태 유지 |
| SW3 다음 누름 | Red 상태 다시 1회 반전 |
| 반복 입력 | 사용자 관찰 기준 다중 토글 없음 |
| 계측 기반 판정 | 실측 전 |
## Rising Edge 소프트웨어 검출

### 상태 변수

```c
uint32_t sw3_now;
uint32_t sw3_prev;
```

- `sw3_now`: 현재 Polling에서 읽은 입력
- `sw3_prev`: 이전 Polling에서 읽은 입력

### 상태 전이표

| `sw3_prev` | `sw3_now` | 의미 | Red LED |
|---:|---:|---|---|
| 0 | 0 | 계속 해제 | 유지 |
| 0 | 1 | Rising Edge | 토글 |
| 1 | 1 | 계속 누름 | 유지 |
| 1 | 0 | Falling Edge | 유지 |

### 핵심 조건

```c
if ((sw3_prev == 0u) && (sw3_now == 1u))
{
    IP_PTD->PTOR = RED_LED_MASK;
}
```

버튼을 계속 누르는 동안:

```text
첫 반복: 0 → 1, 토글
다음 반복: 1 → 1, 토글 없음
다음 반복: 1 → 1, 토글 없음
```

### 시작 상태 초기화

```c
sw3_prev = ((IP_PTC->PDIR & SW3_MASK) != 0u) ? 1u : 0u;
```

`sw3_prev = 0`으로 고정해서 시작하면 부팅 중 SW3가 이미 눌려 있을 때 첫 반복에서 가짜 Rising Edge가 발생한다.

현재 코드는 실제 입력으로 초기화하므로 그 문제를 줄인다.

### Software Edge와 Hardware Edge의 차이

| 구분 | 현재 구현 | PORT Interrupt 구현 |
|---|---|---|
| Edge 검출 주체 | CPU Software | PORT Hardware |
| 설정 | `prev`, `now` 비교 | `PCR[IRQC]` |
| CPU 사용 | 계속 Polling | Edge 발생 시에만 ISR |
| 짧은 Pulse | Polling 사이에 놓칠 수 있음 | Hardware가 Flag 설정 가능 |
| 구현 복잡도 | 낮음 | NVIC/ISR/Flag Clear 필요 |
| 현재 단계 | 사용 | 다음 확장 실습 |

---

## Polling 방식 분석

### 장점

- 구조가 단순함
- Register 동작을 직접 확인하기 쉬움
- Interrupt 설정이 필요 없음
- 작은 학습 예제에 적합

### 한계

- CPU가 계속 `PDIR`를 확인함
- 입력이 없어도 CPU 시간이 사용됨
- 다른 작업이 길어지면 입력 응답 지연 증가
- Polling 간격보다 짧은 Pulse를 놓칠 수 있음
- 여러 버튼과 기능이 증가하면 구조가 복잡해짐

사람이 누르는 버튼은 매우 느린 입력이므로 이번 단계에서는 Polling으로 충분하다.

---
## 예상 Register 값

> 전체 Register 값은 다른 초기화 코드가 같은 Port를 사용하면 달라질 수 있다.  
> 아래에서는 관련 Bit만 판정한다.

### 초기화 직후

| Register | 확인값 |
|---|---|
| `PCC_PORTC[CGC]` | 1 |
| `PCC_PORTD[CGC]` | 1 |
| `PORTC_PCR12` | `0x00000110` |
| `PORTC_PCR13` | `0x00000110` |
| `PORTD_PCR0` | `0x00000100` |
| `PORTD_PCR15` | `0x00000100` |
| `PTC_PDDR[12]` | 0 |
| `PTC_PDDR[13]` | 0 |
| `PTD_PDDR[0]` | 1 |
| `PTD_PDDR[15]` | 1 |
| `PTD_PDOR[0]` | 1 |
| `PTD_PDOR[15]` | 1 |

관련 Bit만 존재한다고 가정한 Mask 값:

```text
PTD_PDDR 관련 Bit = 0x00008001
PTD_PDOR 관련 Bit = 0x00008001
```

### 동작 상태표

| SW2 | SW3 이벤트 | `PDIR[12]` | `PDIR[13]` | `PDOR[0]` | `PDOR[15]` |
|---|---|---:|---:|---:|---:|
| 해제 | 없음 | 0 | 0 | 1 | 유지 |
| 누름 | 없음 | 1 | 0 | 0 | 유지 |
| 해제 | 첫 누름 | 0 | 1 | 1 | 1→0 |
| 해제 | 계속 누름 | 0 | 1 | 1 | 0 유지 |
| 해제 | 버튼 해제 | 0 | 0 | 1 | 0 유지 |
| 해제 | 두 번째 누름 | 0 | 1 | 1 | 0→1 |

---

## 디버거 확인 절차

### Watch / Register View 항목

```text
IP_PCC->PCCn[PCC_PORTC_INDEX]
IP_PCC->PCCn[PCC_PORTD_INDEX]

IP_PORTC->PCR[12]
IP_PORTC->PCR[13]
IP_PORTD->PCR[0]
IP_PORTD->PCR[15]

IP_PTC->PDDR
IP_PTC->PDIR
IP_PTC->PIDR

IP_PTD->PDDR
IP_PTD->PDOR

input_state
sw3_now
sw3_prev
```

### 확인 순서

1. PORT Clock 설정 직후 Breakpoint
   - `CGC = 1`
2. Pin 초기화 직후 Breakpoint
   - PCR 값 확인
   - PDDR 방향 확인
   - 초기 PDOR = LED OFF 확인
3. SW2를 누르고 PDIR bit 12 확인
4. Blue LED ON/OFF 시 PDOR bit 0 확인
5. SW3를 누르기 직전 `sw3_prev = 0`
6. 누른 직후 `sw3_now = 1`
7. PTOR 실행 후 PDOR bit 15 반전 확인
8. SW3를 계속 누르고 추가 토글이 없는지 확인
9. 버튼을 해제하고 `sw3_prev = 0`으로 복귀하는지 확인

### PSOR/PCOR/PTOR를 직접 읽지 않는다

이 레지스터는 Write-only Read-zero 특성을 가진다.

따라서 Register View에서 PSOR/PCOR/PTOR가 0으로 보이는 것은 오류가 아니다.

결과는 `PDOR`에서 확인한다.

### Breakpoint가 버튼 동작에 미치는 영향

버튼 바운싱을 확인할 때 Loop 내부 Breakpoint를 사용하면 CPU가 멈추면서 실제 시간 흐름이 달라진다. 바운싱 검증은 다음 방법이 더 적합하다.

- LED 최종 상태 및 카운터 기록
- GPIO Debug Pin 토글
- 오실로스코프 또는 로직 애널라이저
- SWO/Trace 사용 가능 시 Timestamp 기록

---
## 측정 계획

현재 측정 장비가 없으므로 파형과 전기적 수치는 기록하지 않는다. 장비 확보 후
다음 항목을 별도 `results/` 문서로 작성한다.

- PTC12/PTC13 버튼 입력 파형과 바운싱 지속시간
- RC 회로와 `PFE` 적용 상태의 Edge 형태
- PTD0/PTD15 Low/High 출력 전압
- LED 직렬 저항 양단 전압과 근사 전류
- 버튼 입력부터 LED 상태 변경까지의 응답 시간

예정 결과 경로:

```text
results/s32k144/gpio-input-output-polling-results.md
```

실측 전에는 위 파일을 생성하지 않는다.
## 자주 발생하는 오류

### PORT Clock을 켜지 않음

#### 증상

- PCR 설정이 반영되지 않음
- PDIR가 갱신되지 않음
- 주변장치 기능을 사용할 수 없거나 접근 결과가 기대와 다를 수 있음
- 정확한 BusFault 발생 여부는 현재 Reference Manual과 실행 환경에서 추가 확인 필요

#### 확인

```text
PCC_PORTC[CGC]
PCC_PORTD[CGC]
```

### MUX 설정 오류

#### 증상

- PDDR와 PDOR가 변하지만 실제 핀은 움직이지 않음
- PDIR가 항상 0

#### 확인

```text
PCR[MUX] = 001
```

### PDDR 방향 반대

#### 증상

- 버튼 입력이 읽히지 않음
- LED가 켜지지 않음
- 버튼 Pin 출력 충돌 위험

### Active-Low를 반대로 이해

#### 증상

- 버튼을 누르면 LED가 꺼짐
- 초기 상태가 예상과 반대

#### 원인

```text
LED ON = PDOR 0
LED OFF = PDOR 1
```

### PSOR/PCOR/PTOR에 `|=` 사용

#### 증상

기능상 동작할 수 있지만 Write-only Register를 불필요하게 읽는다.

#### 수정

```c
IP_PTD->PSOR = MASK;
IP_PTD->PCOR = MASK;
IP_PTD->PTOR = MASK;
```

### 바운싱으로 여러 번 토글

#### 증상

SW3를 한 번 눌렀는데 Red LED의 최종 상태가 예상과 다름

#### 원인

```text
0 → 1 → 0 → 1
```

을 여러 Rising Edge로 인식

#### 다음 해결 후보

- 일정 시간 Delay 후 다시 확인
- 동일 입력 연속 N회 확인
- 버튼 해제까지 Lock
- PORT Digital Filter
- Timer 기반 Non-blocking Debounce

### Watchdog Reset

Cookbook은 명시적으로 Watchdog을 비활성화한다. 현재 코드에는 별도 `WDOG_disable()`가 없다.

Startup 또는 프로젝트 설정에서 Watchdog이 처리되지 않았다면 주기적으로 Reset될 수 있다.

확인 항목:

- Startup Code
- MCAL 초기화
- WDOG Register
- Reset Cause Register

---

## 현재 코드에서 개선할 수 있는 부분

### Magic Number 제거

현재:

```c
IP_PORTC->PCR[SW2_PIN] = 0x00000110u;
```

개선 방향:

```c
#define PORT_PCR_MUX_GPIO     (1UL << 8u)
#define PORT_PCR_PFE_ENABLE   (1UL << 4u)

IP_PORTC->PCR[SW2_PIN] =
    PORT_PCR_MUX_GPIO |
    PORT_PCR_PFE_ENABLE;
```

현재 RTD Header의 Field Macro를 확인한 뒤 동일 의미의 공식 Macro로 교체할 수 있다.

### 초기화 함수 분리

```c
static void PORT_GPIO_Init(void);
static uint32_t Read_Button_Snapshot(void);
static void Update_Blue_LED(uint32_t input_state);
static void Update_Red_LED_Toggle(uint32_t input_state);
```

다만 첫 학습 단계에서는 Register 흐름을 한눈에 보기 위해 `main()` 안에 유지해도 된다.

### Software Debounce 추가

현재는 Edge 검출만 구현했으며 Debounce는 구현하지 않았다.

다음 단계에서는 Timer Tick 또는 연속 Sample 기반 Non-blocking Debounce를 권장한다.

### Polling에서 Interrupt로 변경

SW3에 대해:

```text
PCR[IRQC] = Rising Edge Interrupt
PORTC Interrupt NVIC Enable
ISR에서 ISF Clear
Main Loop에서 Event 처리
```

구조로 확장할 수 있다.

ISR에서 LED 제어 전체를 처리하기보다, Event Flag 또는 Queue만 기록하고 Main Context에서 상태를 처리하는 방식을 비교한다.

---
## 실습 결과 기록

### 구현 판정

| 항목 | 결과 |
|---|---|
| SW2 해제 시 Blue OFF | 정상 동작 확인 |
| SW2 누름 시 Blue ON | 정상 동작 확인 |
| SW3 첫 누름 시 Red ON | 정상 동작 확인 |
| SW3 계속 누름 시 상태 유지 | 정상 동작 확인 |
| SW3 해제 후 상태 유지 | 정상 동작 확인 |
| SW3 두 번째 누름 시 Red OFF | 정상 동작 확인 |
| 다중 토글 발생 여부 | 반복 시험 및 계측 추가 필요 |

### Register 측정

| Register / Bit | 예상 | 실제 | 판정 |
|---|---:|---:|---|
| `PCC_PORTC[CGC]` | 1 | | |
| `PCC_PORTD[CGC]` | 1 | | |
| `PORTC_PCR12` | `0x110` | | |
| `PORTC_PCR13` | `0x110` | | |
| `PORTD_PCR0` | `0x100` | | |
| `PORTD_PCR15` | `0x100` | | |
| `PTC_PDDR[12]` | 0 | | |
| `PTC_PDDR[13]` | 0 | | |
| `PTD_PDDR[0]` | 1 | | |
| `PTD_PDDR[15]` | 1 | | |

### 측정 장비 기반 검증

실측 전.
