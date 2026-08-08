---
title: S32K144 LPIT Interrupt Lab
document_type: lab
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
last_verified: 2026-08-07
---

# S32K144 LPIT Interrupt Lab

LPIT0 Channel 0의 1초 timeout을 Polling이 아닌 Interrupt로 처리하고, `main()`이 계속 실행되는 동안 ISR이 주기적으로 Blue LED를 Toggle하는 구조를 학습한다.

> 원본 자료에는 build/ELF/disassembly 기반 정적 검증이 포함되어 있지만, 현재 GitHub 후보본에서는 실제 Target 실행·Register View·시간 측정을 별도 검증 항목으로 남긴다.

## 관련 문서

- [Interrupt Routing, NVIC and Vector Table](../../curriculum/s32k144/interrupts/interrupt-routing-nvic-and-vector-table.md)
- [LPIT Register Reference](../../curriculum/s32k144/register-reference/lpit-registers.md)
- [NVIC/SCB Register Reference](../../curriculum/s32k144/register-reference/nvic-scb-vector-table.md)
- [LPIT Architecture](../../curriculum/s32k144/lpit/lpit-architecture-registers-and-modes.md)
- [Clock Tree](../../curriculum/s32k144/clock/spll-clock-tree-and-clock-domains.md)
- [실행 코드](../../examples/s32k144/lpit-interrupt/main.c)
- [Vector Table Debugging](../../debugging/s32k144/lpit-interrupt-vector-table.md)
- [기준 자료](../../references/s32k144-interrupt-document-index.md)

## 1. 실습 목표

실습 후 다음 질문에 답할 수 있어야 한다.

1. LPIT timeout flag와 Interrupt request는 무엇이 다른가?
2. `MIER[TIE0]`가 하는 일은 무엇인가?
3. 왜 LPIT0 CH0 IRQ48이 `ISER[1].bit16`에 대응하는가?
4. 왜 IRQ48의 Vector index가 64인가?
5. VTOR register 주소와 VTOR value는 무엇이 다른가?
6. ISR에 진입하지 않을 때 Peripheral과 Vector 문제를 어떻게 분리하는가?
7. ISR에서 TIF0를 왜 clear해야 하는가?
8. Interrupt가 동작해도 `main()`이 계속 실행될 수 있는 이유는 무엇인가?

## 2. 대상 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| Register 접근 | RTD가 제공하는 Register Definition Header를 이용한 직접 접근 |
| LPIT Channel | LPIT0 CH0 |
| IRQ | 48 |
| Vector index | 64 |
| LED | PTD0 Blue LED, Active-Low |
| 측정 장비 | 현재 별도 실측 자료 없음 |

## 3. 사전 지식

이 실습은 다음 기존 학습을 전제로 한다.

```text
SOSC 8 MHz
→ SPLL 160 MHz
→ Core 80 MHz
→ SPLLDIV2 40 MHz
→ PCC
→ LPIT Functional Clock 40 MHz
```

그리고 LPIT polling 실습에서 이미 다음을 이해했다고 가정한다.

```text
TVAL
CVAL
TIF
MCR[M_CEN]
TCTRL[T_EN]
```

Interrupt 실습에서는 여기에:

```text
MIER
NVIC
IRQ
Vector Table
VTOR
ISR
```

가 추가된다.

## 4. 목표 동작

```text
main()
└─ g_idleCounter 계속 증가

LPIT0 CH0
└─ 약 1초마다 timeout
       ↓
    IRQ48
       ↓
    ISR
       ├─ TIF0 clear
       ├─ g_lpitCh0IrqCount++
       └─ Blue LED toggle
       ↓
    main()으로 복귀
```

Polling 실습과 달리 main loop에는 `MSR[TIF0]` 확인 코드가 없다.

## 5. Clock와 Timeout 계산

현재 구성에서 LPIT functional clock은 40 MHz다.

```text
40 MHz = 40,000,000 ticks/s
```

따라서 1초 목표값:

```text
TVAL = 40,000,000
```

현재 예제:

```c
#define LPIT_CH0_TICKS (40000000UL)
```

> NXP Cookbook의 interrupt example에는 40 MHz 설명과 `TVAL=80,000,000` 코드가 함께 존재하는 source conflict가 있다. 이 실습은 raw Cookbook 값을 복사하지 않고 현재 실제 Clock Tree를 기준으로 계산한다. 자세한 내용은 [Interrupt Document Index](../../references/s32k144-interrupt-document-index.md)를 참고한다.

## 6. 초기화 순서

권장 학습 순서:

```text
1. WDOG 처리
2. SOSC 설정
3. SPLL 설정
4. RUN Clock 전환
5. GPIO 설정
6. 현재 프로젝트 Vector 연결 준비
7. NVIC stale pending clear / priority / enable
8. PCC에서 LPIT clock 선택
9. LPIT M_CEN enable
10. synchronization wait
11. CH0 disable 상태에서 설정
12. 기존 TIF0 clear
13. TVAL 설정
14. MIER[TIE0] enable
15. TCTRL[T_EN] enable
16. main loop 진입
```

현재 프로젝트에서 Vector 연결이 왜 별도 단계가 되었는지는 Debugging 문서에 한정해 설명한다. 다른 startup 구조에서는 이 단계가 다를 수 있다.

## 7. LPIT 설정

### PCC

```c
IP_PCC->PCCn[LPIT_PCC_INDEX] &= ~PCC_PCCn_CGC_MASK;
IP_PCC->PCCn[LPIT_PCC_INDEX] =
    PCC_PCCn_PCS(6u) |
    PCC_PCCn_CGC_MASK;
```

현재 실습 의도:

```text
PCS = 6
→ SPLLDIV2 clock source
→ 40 MHz

CGC = 1
→ LPIT clock gate enable
```

현재 RTD exact PCS/Header mapping은 Register Reference의 `OPEN-002` 범위에서 관리한다.

### Module Enable

```c
IP_LPIT0->MCR = 0x00000001u;
```

현재 해석:

```text
M_CEN = 1
```

기존 학습 자료에는 `M_CEN=1` 이후 synchronization wait 요구가 있다. 최신 Rev.14.2의 정확한 조건은 `OPEN-005`로 유지한다.

### 기존 Flag Clear

```c
IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;
```

현재 학습에서는 `TIF0`를 W1C로 다룬다. `|=` 대신 target mask direct write를 사용해 다른 set flag를 Read-Modify-Write 과정에서 의도치 않게 clear하는 위험을 피한다.

### TVAL

```c
IP_LPIT0->TMR[0].TVAL = 40000000UL;
```

### MIER

```c
IP_LPIT0->MIER = 0x00000001u;
```

즉:

```text
TIE0 = 1
```

### Channel Start

```c
IP_LPIT0->TMR[0].TCTRL = 0x00000001u;
```

현재 실습은 32-bit periodic counter로 사용한다.

## 8. NVIC 설정

LPIT0 CH0 IRQ:

```text
IRQ = 48
```

### Pending clear

```text
48 / 32 = 1
48 % 32 = 16
```

따라서:

```c
NVIC_ICPR[1] = (1UL << 16);
```

의 의미는 IRQ48의 stale pending을 clear하는 것이다.

### Priority

현재 예제는 logical priority 10을 사용한다. Raw bit 위치 계산은 현재 예제의 4-bit priority 표현을 전제로 한다. 현재 RTD Device Header의 `__NVIC_PRIO_BITS`는 `OPEN-002`로 재확인한다.

### Enable

```c
NVIC_ISER[1] = (1UL << 16);
```

IRQ48 자체가 16번으로 바뀐 것이 아니라 IRQ48의 enable bit가 두 번째 32-bit ISER의 bit16에 있는 것이다.

## 9. Vector 연결

External IRQ48은 Cortex-M Vector Table에서:

```text
Vector index = 16 + 48 = 64
```

이다.

현재 예제 프로젝트는 RAM Vector Table을 사용하는 startup 구조를 분석했고, 해당 project에서 Vector64를 runtime에 사용자 ISR로 연결하는 방법을 적용했다.

이 방식은 **현재 프로젝트 해결 방법**이며 S32K144 전체의 필수 초기화 규칙으로 일반화하지 않는다.

자세한 root cause와 증거는 [LPIT Interrupt Vector Table Debugging](../../debugging/s32k144/lpit-interrupt-vector-table.md)에 기록한다.

## 10. ISR

최소 ISR:

```c
void LPIT0_Ch0_IRQHandler(void)
{
    IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;
    (void)IP_LPIT0->MSR;

    g_lpitCh0IrqCount++;
    IP_PTD->PTOR = BLUE_LED_MASK;
}
```

각 단계:

```text
TIF0 clear
→ source 재요청 조건 제거

read-after-write
→ 기존 S32K 자료의 write completion 주의사항 반영
→ 최신 정확 조건은 OPEN-005

g_lpitCh0IrqCount++
→ ISR 실행 관찰용

PTOR
→ Blue LED toggle
```

## 11. Main Loop

```c
for (;;)
{
    g_idleCounter++;
}
```

여기에는 LPIT flag polling이 없다.

Debugger에서:

```text
g_idleCounter 계속 증가
+
g_lpitCh0IrqCount 주기적 증가
```

가 함께 관찰된다면 main context와 ISR context가 번갈아 실행된다는 것을 확인하는 데 도움이 된다.

## 12. Debugger 검증 순서

### 12.1 Clock / LPIT

확인 후보:

```text
PCC LPIT 설정
LPIT MCR
LPIT TVAL
LPIT CVAL
LPIT MIER
LPIT MSR
LPIT TCTRL
```

`CVAL` 감소는 Counter가 실제 진행 중인지 확인하는 보조 근거다. Interrupt 전체 경로가 정상이라는 단독 증거는 아니다.

### 12.2 NVIC

```text
ISER[1].bit16
ICPR/ISPR pending 상태
IRQ48 priority
```

### 12.3 Vector

```text
VTOR register value
VTOR + 0x100의 Vector64 entry
```

현재 프로젝트에서는 runtime install 전후 값을 비교한다.

### 12.4 ISR

`LPIT0_Ch0_IRQHandler()`에 breakpoint를 설정한다.

확인:

```text
ISR 진입 여부
g_lpitCh0IrqCount 증가
TIF0 clear
LED toggle
```

## 13. Debug Halt 주의

현재 LPIT `MCR[DBG_EN]=0` 조건에서는 Debugger가 CPU를 halt했을 때 Counter도 정지할 수 있다.

따라서 breakpoint 상태에서 `CVAL`이 움직이지 않는 것만 보고 LPIT fault라고 결론내리지 않는다.

```text
Run 상태에서 관찰
vs
Halt 상태에서 관찰
```

을 구분한다.

## 14. 정상 판정 기준

현재 후보본의 판정표:

| 항목 | 정상 기준 | 현재 상태 |
|---|---|---|
| Build/static source | compile/build 및 symbol/vector/disassembly 정적 확인 | 원본 자료에 증거 있음 |
| LPIT CVAL | Run 상태에서 감소 | Target 재확인 필요 |
| TIF0 | timeout 시 event 발생 | Target 재확인 필요 |
| NVIC enable | IRQ48 enable | Target 재확인 필요 |
| Vector64 | 사용자 ISR address와 연결 | Target 재확인 필요 |
| ISR breakpoint | 주기적 진입 | 실측 전 |
| IRQ counter | 증가 | 실측 전 |
| Blue LED | 약 1초마다 toggle | 실측 전 |
| 실제 주기 | 약 1초 | 계측 전 |

따라서 `build 성공`을 `hardware-tested`와 동일한 상태로 표현하지 않는다.

## 15. 실패 증상별 빠른 분리

| 증상 | 먼저 확인할 계층 |
|---|---|
| CVAL이 전혀 진행하지 않음 | PCC / M_CEN / T_EN / Debug Halt |
| CVAL은 진행하지만 TIF가 없음 | TVAL / Mode / Clock 계산 |
| TIF는 발생하지만 ISR이 없음 | MIER / NVIC / global mask / Vector |
| NVIC pending인데 ISR이 없음 | enable / priority / CPU mask / Vector |
| ISR은 들어가지만 반복 진입 | source flag clear / write completion |
| ISR은 정상이나 LED 변화 없음 | GPIO / active-low / PTOR |

## 16. 필수 변형 실습 — 100 ms Tick

다음 단계에서는 LPIT CH0를 100 ms system tick으로 변경할 수 있다.

40 MHz 기준:

```text
40,000,000 × 0.1 s = 4,000,000
```

따라서 후보:

```c
#define LPIT_CH0_TICKS (4000000UL)
```

ISR에서는 tick counter만 증가시키고, application pattern은 main 또는 별도 state machine에서 처리하는 방식도 비교할 수 있다.

**이 항목은 현재 후보본에서 구현 완료로 표시하지 않는다.**

## 17. 결과 기록

향후 Target 검증 후 최소 다음을 기록한다.

```text
Build configuration:
Debugger:
VTOR value:
Vector64 before install:
Vector64 after install:
IRQ priority:
CVAL observation:
ISR count / time:
LED behavior:
Measured period:
Unexpected behavior:
```

실제 측정 결과가 생기면 `results/`에 별도 문서로 분리한다.
