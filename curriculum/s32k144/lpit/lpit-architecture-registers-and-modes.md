---
title: S32K144 LPIT Architecture, Registers, and Timer Modes
document_type: concept
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-06
---
# S32K144 LPIT Architecture, Registers, and Timer Modes

S32K144 LPIT의 Clock 경로, 초기화 순서, Module·Channel Enable 계층,
`MCR`, `MSR`, `MIER`, `TVAL`, `CVAL`, `TCTRL`, Trigger, Chaining과 네 가지
Timer Mode를 정리한다. W1C Flag와 Read-Modify-Write 위험도 포함한다.

> 초기 원문에는 구 Draft 문서의 LPIT 설명과 Page 참조가 포함되어 있다. 공개
> 저장소에서는 최신 공식 Reference Manual, Device Trigger Mapping과 RTD Header로
> 재검증하기 전까지 `document_checked: false`를 유지한다.

## 관련 문서

- [SPLL, Clock Tree와 Clock Domain](../clock/spll-clock-tree-and-clock-domains.md)
- [Polling Super Loop와 Debounce](polling-super-loop-and-debounce.md)
- [Clock·LPIT Polling 실습](../../../labs/s32k144/clock-lpit-polling-rgb-mode.md)
- [LPIT Troubleshooting](../../../debugging/s32k144/clock-lpit-polling-troubleshooting.md)
- [Clock·LPIT 기준 자료](../../../references/s32k144-clock-lpit-document-index.md)

## LPIT 구조와 초기화 순서

LPIT는 Low Power Interrupt Timer다. S32K144에는 여러 독립 Channel이 있다.

현재 사용:

```text
CH0 → LED 점멸 주기
CH1 → 1 ms Debounce Tick
```

### Clock 경로

```text
SPLL_CLK 160 MHz
    ↓ SPLLDIV2 /4
40 MHz
    ↓ PCC PCS=6
LPIT Functional Clock
```

Register 접근:

```text
CPU
 ↓ BUS_CLK
LPIT Register Interface
```

Counter 동작:

```text
SPLLDIV2_CLK
 ↓
LPIT Timer Engine
```

### 초기화 순서

Reference Manual §39.5.1 기반:

1. PCC에서 LPIT Clock Source 선택 및 Clock Gate Enable
2. `MCR[M_CEN]=1`
3. 최소 4 Peripheral Clock Cycle 대기
4. Channel Mode와 Trigger 설정
5. `TVAL` 설정
6. 필요하면 Interrupt/DMA 설정
7. `T_EN=1`

### 4 Peripheral Clock 대기 검증

원문은 `M_CEN=1` 후 최소 4 Peripheral Clock Cycle의 동기화 시간을 두도록
기록하고 있다. 다만 원문이 인용한 자료가 구 Draft이므로, 공개 최신 Reference
Manual에서 같은 요구와 정확한 적용 조건을 다시 확인해야 한다. 재검증 전에는
`추가 확인 필요`로 관리한다.

LPIT Functional Clock이 40 MHz라면 4 Cycle은 계산상 100 ns다. 학습 코드의
NOP Loop는 보수적인 대기 예시이며, 제품 코드에서는 Compiler, Core Clock, Flash
Wait State를 고려하거나 RTD가 제공하는 초기화 Sequence를 우선한다.

### M_CEN=0 접근 제한

Reference Manual은 `M_CEN=0` 상태에서 MSR, SETTEN, CLRTEN, TVAL, TCTRL Write가 Transfer Error를 유발할 수 있다고 설명한다. CVAL Write는 M_CEN과 무관하게 허용되지 않는다.

이유:

```text
Bus Domain Write
    ↓
Clock Synchronizer
    ↓
LPIT Timer Domain
```

Timer Domain Clock이 꺼져 있으면 설정을 정상적으로 동기화할 수 없다.

---

## LPIT Register 상세

### MCR

주요 Field:

| Field | 의미 |
|---|---|
| M_CEN | LPIT Module Timer Clock Enable |
| SW_RST | LPIT Channel/Register Software Reset |
| DOZE_EN | Doze 조건에서 Timer 동작 허용 |
| DBG_EN | Debug Halt 중 Timer 동작 허용 |

현재:

```c
IP_LPIT0->MCR = 0x00000001u;
```

즉:

```text
M_CEN=1
SW_RST=0
DOZE_EN=0
DBG_EN=0
```

### M_CEN

- 0: Timer Peripheral Clock Disabled
- 1: Timer Peripheral Clock Enabled

PCC CGC와 별개다.

```text
PCC CGC → LPIT까지 Clock 경로
M_CEN   → LPIT 내부 Timer Clock
T_EN    → 개별 Channel 시작
```

### SW_RST

1을 쓰면 MCR 자체를 제외한 Channel과 Register를 Reset한다. 설정을 다시 초기 상태로 돌릴 때 사용한다. Reset 상태를 유지한 채 다른 Register를 설정하면 안 된다.

### DOZE_EN

Doze는 CPU가 일반 실행을 하지 않는 저전력/Compute 관련 조건에서 Peripheral을 계속 동작시킬지 정하는 제어다.

- 0: Doze 조건에서 Timer 정지
- 1: 지원되는 조건에서 Timer 계속 동작

현재 Normal RUN 실습에서는 직접적인 영향이 없다.

### DBG_EN

- 0: Debugger가 CPU를 Halt하면 LPIT도 정지
- 1: Debug Halt 중에도 LPIT 계속 동작

현재 0이므로 Breakpoint에서 CVAL이 멈춰 있는 것이 정상이다.

### TVAL

Timer Value Register. Periodic Mode에서 시작/Reload 값이다.

```text
TVAL Load
    ↓
CVAL 감소
    ↓
0 도달
```

### CVAL

Current Timer Value. 현재 남은 Count를 읽는다.

- Read Only
- Write 금지
- Debug Halt에서 `DBG_EN=0`이면 값 고정

### MSR

Module Status Register. Channel별 Timeout/Capture Flag를 가진다.

```text
TIF0, TIF1, TIF2, TIF3
```

### MIER

Module Interrupt Enable Register.

- TIF가 Set되는 것과 CPU Interrupt 발생은 별개다.
- `MIER[TIE0]=1`이고 TIF0가 Set되어야 LPIT CH0 Interrupt 요청이 NVIC로 전달된다.
- 현재 Polling 실습에서는 MIER를 사용하지 않는다.

### TCTRL

```c
IP_LPIT0->TMR[0].TCTRL = 0x00000001u;
```

주요 Field:

| Field | 값 | 현재 의미 |
|---|---:|---|
| T_EN | 1 | Channel Enable |
| CHAIN | 0 | 이전 Channel과 연결하지 않음 |
| MODE | 00 | 32-bit Periodic Counter |
| TSOT | 0 | Enable 후 즉시 Count |
| TSOI | 0 | Timeout 후 자동 반복 |
| TROT | 0 | Trigger에 의해 Reload하지 않음 |
| TRG_SRC | 0 | Trigger 미사용 상태의 기본값 |
| TRG_SEL | 0 | Trigger 미사용 상태의 기본값 |

현재 설정을 한 문장으로 표현하면:

> Channel을 독립적인 32-bit Periodic Down Counter로 즉시 시작하고 Timeout 후 자동 Reload하며 Hardware Trigger는 사용하지 않는다.

---

## Trigger, Chaining, 네 가지 LPIT Mode

### Trigger란

Trigger는 Hardware Module이 다른 Hardware Module에 전달하는 사건 신호다.

Clock:

```text
일정한 주기로 계속 반복
```

Trigger:

```text
특정 사건이 발생할 때 Pulse 또는 Edge 발생
```

예:

- FTM Compare Match
- External Pin Edge
- LPIT Timeout
- PDB Event
- 다른 LPIT Channel Timeout

Trigger를 사용하면 CPU가 Register를 쓰지 않아도 Hardware끼리 동작을 연결할 수 있다.

### 입력 Trigger와 출력 Trigger

입력:

```text
외부/내부 Event → LPIT Start/Reload/Capture
```

출력:

```text
LPIT Timeout → ADC/DMA/다른 Peripheral Trigger
```

현재 실습은 입력/출력 Trigger를 사용하지 않고 TIF Flag만 Polling한다.

### T_EN

- 0: Channel Disabled
- 1: Channel Enabled

Periodic Mode에서는 0→1 전환 시 TVAL을 Load하고 시작한다.

### CHAIN

Channel N이 자체 Functional Clock마다 감소하지 않고 이전 Channel N-1의 Timeout마다 한 번 감소한다.

예:

```text
CH0 Timeout = 1 ms
CH1 TVAL = 1000
CH1 CHAIN = 1
```

CH1은 CH0 Timeout 1000회를 세므로 약 1초가 된다.

Channel 0은 이전 Channel이 없어 Chaining할 수 없다.

### TSOT

Timer Start On Trigger.

- 0: Enable/Restart 조건에 따라 즉시 감소
- 1: 선택된 Trigger Rising Edge에서 감소 시작

현재 0이므로 Trigger를 기다리지 않는다.

### TSOI

Timer Stop On Interrupt.

- 0: Timeout 후 계속 반복
- 1: Timeout 후 정지, 재시작 조건 필요

현재 LED를 반복 점멸해야 하므로 0이다.

### TROT

Timer Reload On Trigger.

- 0: Trigger가 와도 현재 Count 유지
- 1: Trigger Rising Edge에서 TVAL Reload

예: 1초 Timer가 700 ms 진행됐을 때 Trigger가 오면:

```text
TROT=0 → 남은 300 ms 계속
TROT=1 → 다시 1초부터 시작
```

### TRG_SRC와 TRG_SEL

- TRG_SRC: Internal Trigger 계열인지 External Trigger 계열인지 선택
- TRG_SEL: 해당 계열에서 구체적인 Trigger 번호 선택

정확한 연결 목록은 Device Trigger Mux 자료를 확인해야 한다.

현재 TSOT=0, TROT=0이므로 입력 Trigger가 Timer 동작에 영향을 주지 않는다.

### Mode 00: 32-bit Periodic Counter

```text
TVAL Load
    ↓
Clock마다 1 감소
    ↓
0 도달
    ↓
TIF Set
    ↓
Reload 후 반복
```

현재 LED 점멸에 사용한다.

### Mode 01: Dual 16-bit Periodic Counter

하나의 32-bit `TVAL`을 두 단계의 16-bit Count로 사용한다.

```text
TVAL[15:0]  = Lower 16-bit Count
TVAL[31:16] = Upper 16-bit Count
```

두 개의 독립적인 Timer가 아니다. 한 Channel이 다음 순서로 동작한다.

```text
Lower 16-bit Load 및 감소
    ↓ Lower가 0
Output Pre-trigger Assert
    ↓ Peripheral Timer Clock 1회 후
Output Trigger Assert
    ↓ Upper 16-bit 감소
    ↓ Upper가 0
Pre-trigger와 Trigger Negate
TIF Flag Set
    ↓
두 Count Reload 후 반복
```

Reference Manual은 일반 32-bit Mode에서 Pre-trigger가 2 Clock, Trigger가 1 Clock의 짧은 Pulse가 되며, Dual 16-bit Mode에서는 Upper 16-bit 값에 따라 두 출력이 여러 Clock 동안 Assert될 수 있다고 설명한다.

#### 구체적인 시간 예

LPIT Functional Clock이 40 MHz이면 1 Tick은 25 ns다.

```text
Lower = 40,000 → 약 1 ms
Upper = 20,000 → 약 0.5 ms
```

```text
시간 →

|--------- Lower 약 1 ms ---------|---- Upper 약 0.5 ms ----|

Pre-trigger _______________________|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|___
                                      ↑                    ↑
                                 Lower 완료            Upper 완료/TIF

Trigger     __________________________|‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾‾|___
                                      ↑
                           Pre-trigger보다 1 Clock 늦음
```

#### 왜 이런 Mode가 존재하는가

Mode 00은 Period 끝에서 짧은 Hardware Trigger를 만드는 데 적합하다. Mode 01은 한 Channel 안에서 다음 두 구간을 별도로 정할 수 있다.

- 주기 시작 후 Trigger가 나오기 전까지의 지연
- Trigger가 Assert된 후 전체 Period가 끝날 때까지의 구간

이 기능은 내부 Module 사이의 Timing Window나 두 단계 Timing을 만들 때 사용할 수 있다.

#### ADC와 연결할 때 주의

ADC Hardware Trigger는 보통 유효 Edge를 사건으로 인식하여 변환을 시작한다. Trigger가 High로 유지되는 전체 시간 동안 ADC가 계속 변환한다는 의미가 아니다.

단순히 ADC를 1 ms마다 한 번 시작하려면 Mode 00의 짧은 주기 Trigger로 충분할 수 있다. Mode 01은 반드시 ADC에 필요한 Mode가 아니라, Pre-trigger와 Trigger의 두 Timing 지점을 활용해야 할 때 검토하는 특수 기능이다.

### Mode 10: Trigger Accumulator

시간 Clock을 세는 대신 Trigger Event 횟수를 센다.

```text
첫 Trigger → Count Load
다음 Trigger마다 1 감소
0 도달 → TIF
```

예:

```text
TVAL=100
→ Trigger 100회 누적 후 Flag
```

용도:

- 외부 Pulse N회 감지
- Event N회 누적
- 다른 Timer Timeout N회 계산

### Mode 11: Trigger Input Capture

Counter는 최대값부터 감소하고 Trigger Rising Edge가 발생한 순간의 시간 정보를 Capture한다.

```text
Counter 계속 감소
    ↓ Trigger Edge
현재 Count 기반 값 저장
    ↓
TIF Set
```

용도:

- Pulse 도착 시점 측정
- Event 간격 측정
- 외부 신호 Timestamp

Periodic Counter가 “언제 Event를 만들지”를 결정한다면 Input Capture는 “Event가 언제 왔는지”를 기록한다.

---

## W1C Flag와 Read-Modify-Write 위험

### W1C

W1C는 Write One to Clear다.

일반 R/W Bit:

```text
0 Write → 0 저장
1 Write → 1 저장
```

W1C Flag:

```text
0 Write → 변화 없음
1 Write → 해당 Flag Clear
```

### TIFn

- TIF0: Channel 0 Timer Interrupt Flag
- TIF1: Channel 1 Timer Interrupt Flag
- TIF2: Channel 2 Timer Interrupt Flag
- TIF3: Channel 3 Timer Interrupt Flag

Timeout 또는 Capture Event에서 Hardware가 자동으로 1로 만든다. Interrupt가 Disabled여도 Flag는 Set된다.

### CH0만 Clear하는 올바른 방법

현재:

```text
TIF1=1, TIF0=1
MSR = 0b0011
```

CH0만 Clear:

```c
IP_LPIT0->MSR = 0b0001;
```

Hardware 해석:

```text
bit0에 1 → TIF0 Clear
bit1에 0 → TIF1 변화 없음
```

결과:

```text
TIF1=1, TIF0=0
```

### `&= ~MASK`가 잘못되는 이유

```c
IP_LPIT0->MSR &= ~0b0001;
```

C의 실제 동작:

```text
Read  0b0011
AND   0b1110
Write 0b0010
```

W1C Hardware 해석:

```text
bit1에 1 → TIF1 Clear
bit0에 0 → TIF0 유지
```

지우려던 TIF0는 남고 다른 TIF1이 지워진다.

### `|= MASK`가 위험한 이유

```c
IP_LPIT0->MSR |= 0b0001;
```

실제:

```text
Read  0b0011
OR    0b0001
Write 0b0011
```

W1C 해석:

```text
TIF0 Clear
TIF1 Clear
```

두 Flag를 모두 잃는다.

따라서:

```c
IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;
```

처럼 Clear 대상만 1로 직접 Write한다.

### 모든 Register가 W1C인가

아니다.

대표 Access Type:

- R: Read Only
- W: Write Only
- R/W: 일반 Read/Write
- W1C: 1을 쓰면 Clear
- W0C: 0을 쓰면 Clear
- RC: Read하면 Clear
- Self-clear: Command 후 자동 Clear
- Write-one-set: 1을 쓰면 Set
- Reserved: 변경 금지

Register를 사용할 때 반드시 Manual의 Access Type과 Field 설명을 확인해야 한다.

---

## Enable 계층 요약

```text
PCC CGC = 1
    ↓ LPIT까지 Clock 경로 허용
LPIT MCR[M_CEN] = 1
    ↓ Module 내부 Timer Clock 활성
TCTRL[T_EN] = 1
    ↓ 개별 Channel Count 시작
```

`M_CEN=1` 직후에는 원문이 인용한 Reference Manual 초기화 절차에 따라 최소
4 Peripheral Clock Cycle의 동기화 시간을 둔다.
