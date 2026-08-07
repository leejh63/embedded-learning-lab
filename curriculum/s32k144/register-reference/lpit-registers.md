---
title: S32K144 LPIT Register Reference
document_type: register-reference
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
scope: device
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-07
---
# S32K144 LPIT Register Reference

LPIT의 Module/Channel Register와 status/interrupt 연결을 조회하기 위한 문서다. Trigger/Chaining/Timer Mode의 장문 원리는 [LPIT Architecture, Registers and Modes](../lpit/lpit-architecture-registers-and-modes.md)를 정본으로 사용한다.

## 1. LPIT는 무엇인가

LPIT = Low Power Interrupt Timer.

S32K144에는 하나의 LPIT module과 4개 channel이 있다.

각 Channel은 독립 Counter를 가지고 다음 용도로 사용할 수 있다.

- periodic timeout
- interrupt 발생
- hardware trigger
- trigger accumulation
- input capture
- channel chaining

현재 사용:

```text
LPIT0 Channel 0
→ 40 MHz functional clock
→ 약 1초 periodic timeout
→ Interrupt request
→ LED Toggle
```

---

## 2. Base Address와 Memory Map

Rev.13:

```text
LPIT base = 0x4003_7000
```

| Offset | Register | Access | 역할 |
|---:|---|---|---|
| `0x00` | VERID | RO | module version |
| `0x04` | PARAM | RO | implemented feature parameter |
| `0x08` | MCR | RW | module common control |
| `0x0C` | MSR | W1C | channel event flags |
| `0x10` | MIER | RW | channel interrupt enable |
| `0x14` | SETTEN | command/RW | channel enable set |
| `0x18` | CLRTEN | WORZ | channel enable clear |
| `0x20` | TVAL0 | RW | CH0 timer value |
| `0x24` | CVAL0 | RO | CH0 current value |
| `0x28` | TCTRL0 | RW | CH0 control |
| `0x30` | TVAL1 | RW | CH1 timer value |
| `0x34` | CVAL1 | RO | CH1 current value |
| `0x38` | TCTRL1 | RW | CH1 control |
| ... | ... | ... | CH2/CH3 동일 구조 |

---

## 3. Clock 계층

LPIT가 동작하려면 여러 단계가 필요하다.

```text
SCG SPLLDIV2 = 40 MHz
        ↓
PCC LPIT PCS = 6
        ↓
PCC CGC = 1
        ↓
LPIT Register Interface/Functional Clock 경로 사용 가능
        ↓
MCR[M_CEN] = 1
        ↓
TCTRL[T_EN] = 1
        ↓
Channel Counter 동작
```

`CGC`, `M_CEN`, `T_EN`은 모두 "enable" 같아 보이지만 계층이 다르다.

---

## 4. PCC LPIT Register

현재 코드:

```c
IP_PCC->PCCn[LPIT_PCC_INDEX] &= ~PCC_PCCn_CGC_MASK;

IP_PCC->PCCn[LPIT_PCC_INDEX] =
    PCC_PCCn_PCS(6u) |
    PCC_PCCn_CGC_MASK;
```

주요 field:

```text
PR      bit31    peripheral present
CGC     bit30    interface clock gate
INUSE   bit29    use/lock status
PCS     bits26:24 functional clock source
```

PCS는 CGC=0일 때 변경해야 한다.

현재:

```text
PCS = 6 → SPLLDIV2_CLK
CGC = 1 → LPIT clock interface enabled
```

---

## 5. MCR — Module Control Register

현재 코드:

```c
IP_LPIT0->MCR = 0x00000001u;
```

Field:

| Bit | Field | 현재 | 의미 |
|---:|---|---:|---|
| 0 | `M_CEN` | 1 | module timer clock enable |
| 1 | `SW_RST` | 0 | software reset inactive |
| 2 | `DOZE_EN` | 0 | low-power/doze 조건 동작 설정 |
| 3 | `DBG_EN` | 0 | debug halt에서 counter 정지 |

---

## 6. M_CEN

M_CEN=0일 때 일부 LPIT Register를 write하면 transfer error가 발생할 수 있다.

이유를 구조적으로 보면:

```text
CPU Bus Domain
   ↓
Access Synchronizer
   ↓
LPIT Functional/Timer Domain
```

Timer Domain이 비활성인데 동기화가 필요한 Register를 쓰면 정상 전달할 수 없기 때문이다.

따라서:

```text
PCC clock 먼저
→ M_CEN=1
→ 4 peripheral clocks wait
→ Channel Register 설정
```

순서가 중요하다.

---

## 7. 4 Peripheral Clock 대기

기존 RM/학습 자료의 initialization sequence에는 다음 요구가 기록되어 있다.

```text
M_CEN=1 이후 최소 4 peripheral clock cycles 대기
```

현재 공식 Rev.14.2 RM 본문에서 동일 조건과 적용 범위를 다시 확인하기 전까지 이 항목은 `pending-current-RM`으로 추적한다.

현재 LPIT clock 40 MHz:

```text
1 cycle = 1 / 40 MHz = 25 ns
4 cycles = 100 ns
```

현재 학습 코드는 여유 있는 NOP loop를 사용한다.

```c
for (volatile uint32_t i = 0u; i < 16u; i++)
{
    __asm volatile ("nop");
}
```

이 Loop의 정확한 시간은 compiler/core clock에 의존한다. 핵심 요구는 "4 LPIT peripheral clock cycle 이상"이다.

---

## 8. MSR — Module Status Register

Channel별 Timer Interrupt Flag를 가진다.

```text
TIF0 bit0
TIF1 bit1
TIF2 bit2
TIF3 bit3
```

현재 학습 자료에서는 Access Type을 다음과 같이 사용한다.

```text
W1C
```

최신 Rev.14.2 RM의 Access Type 표를 직접 재대조하기 전까지 `document_checked` 완료로 올리지 않는다.

Timeout이 발생하면 Hardware가 해당 TIF를 1로 set한다.

---

## 9. TIF와 Interrupt는 다르다

```text
CVAL reaches timeout
       ↓
TIF0 = 1
```

여기까지만으로 CPU interrupt가 반드시 발생하는 것은 아니다.

```text
TIF0=1 + MIER[TIE0]=0
→ event flag만 존재

TIF0=1 + MIER[TIE0]=1
→ interrupt request 생성
```

즉:

```text
Flag 발생
≠
Interrupt 허용
```

이다.

---

## 10. W1C Clear

올바른 코드:

```c
IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;
```

의미:

```text
TIF0 위치에 1 write → TIF0 clear
다른 TIF 위치에는 0 write → 영향 없음
```

잘못된 RMW 예:

```c
IP_LPIT0->MSR |= LPIT_MSR_TIF0_MASK;
```

이미 1인 다른 Flag까지 read되어 다시 1로 write될 수 있으므로 함께 clear될 위험이 있다.

---

## 11. MIER — Module Interrupt Enable Register

현재 코드:

```c
IP_LPIT0->MIER = 0x00000001u;
```

Field:

```text
TIE0 bit0
TIE1 bit1
TIE2 bit2
TIE3 bit3
```

현재:

```text
TIE0=1
→ CH0 TIF0 assertion을 LPIT interrupt request로 연결
```

---

## 12. TVAL — Timer Value Register

현재:

```c
IP_LPIT0->TMR[0].TVAL = 40000000UL;
```

Periodic Counter mode에서는 initial/reload count를 제공한다.

40 MHz라면:

```text
40,000,000 counts / 40,000,000 Hz ≈ 1 s
```

100 ms:

```text
40 MHz × 0.1 s = 4,000,000
```

---

## 13. CVAL — Current Timer Value

현재 남은 Counter 값을 읽는다.

```text
RO
```

Periodic mode:

```text
TVAL load
   ↓
CVAL decreases
   ↓
0
   ↓
TIF set / reload
```

Debugger에서 CVAL이 감소하는 것은 LPIT Functional Clock이 공급되고 해당 Channel Counter가 진행 중임을 확인하는 **유용한 보조 관찰값**이다. CVAL 감소만으로 MIER, NVIC, Vector Table, ISR 연결까지 정상이라고 판정하지 않는다.

`DBG_EN=0`이면 CPU debug halt 시 Timer도 정지하므로 CVAL이 멈추는 것이 정상이다.

---

## 14. TCTRL — Timer Control Register

현재:

```c
IP_LPIT0->TMR[0].TCTRL = 0x00000001u;
```

주요 Field:

| Bit | Field | 현재 | 역할 |
|---:|---|---:|---|
| 0 | `T_EN` | 1 | channel enable |
| 1 | `CHAIN` | 0 | previous channel chaining |
| 3:2 | `MODE` | 00 | timer mode |
| 16 | `TSOT` | 0 | start on trigger |
| 17 | `TSOI` | 0 | stop on interrupt/timeout |
| 18 | `TROT` | 0 | reload on trigger |
| 23 | `TRG_SRC` | 0 | internal/external trigger source family |
| 27:24 | `TRG_SEL` | 0 | concrete trigger selection |

따라서 `0x1`은:

```text
T_EN=1
나머지 control=0
```

이다.

---

## 15. 현재 `TCTRL=1`의 실제 동작

```text
32-bit periodic counter
No channel chaining
No trigger start
No trigger reload
No stop after timeout
Channel enabled
```

흐름:

```text
T_EN 0→1
  ↓
TVAL load
  ↓
functional clock마다 decrement
  ↓
0 도달
  ↓
TIF0 set
  ↓
TVAL reload
  ↓
반복
```

---

## 16. MODE

### MODE 00 — 32-bit Periodic Counter

시간 기반 periodic timeout.

현재 사용.

### MODE 01 — Dual 16-bit Periodic Counter

32-bit TVAL을 lower/upper 16-bit 두 단계로 사용.

두 개의 독립 Timer가 아니다.

### MODE 10 — 32-bit Trigger Accumulator

Clock tick이 아니라 trigger event 횟수를 count.

### MODE 11 — 32-bit Trigger Input Capture

Trigger가 들어온 시점의 counter/time 정보를 capture하는 용도.

---

## 17. CHAIN

Channel n의 counter를 자체 functional clock마다 감소시키는 대신 이전 channel timeout마다 감소시키는 구조.

예:

```text
CH0 = 1 ms timeout
CH1 TVAL = 1000
CH1 CHAIN = 1
```

이면 CH1은 CH0 timeout을 누적하여 약 1초 규모 timeout을 만들 수 있다.

---

## 18. TSOT / TSOI / TROT

### TSOT — Timer Start On Trigger

```text
0 → Enable 후 즉시 count
1 → trigger를 받은 후 count 시작
```

### TSOI — Timer Stop On Interrupt

```text
0 → timeout 후 반복 가능
1 → timeout 후 stop
```

### TROT — Timer Reload On Trigger

```text
0 → trigger가 와도 현재 count 유지
1 → trigger에서 TVAL reload
```

---

## 19. SETTEN / CLRTEN

여러 Channel의 Enable 상태를 command 방식으로 set/clear하는 Register.

```text
SETTEN: write 1 → corresponding channel enable
CLRTEN: write 1 → corresponding channel disable
```

TCTRL[T_EN]를 직접 조작하는 방법과 별도의 command interface를 제공한다.

---

## 20. ISR의 Read-after-Write

현재 ISR:

```c
IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;
(void)IP_LPIT0->MSR;
```

첫 줄:

```text
W1C clear request
```

두 번째 줄:

```text
Peripheral read transaction 수행
→ 이전 write가 peripheral까지 반영되도록 serialization
```

ISR을 빠져나가기 전에 interrupt source clear가 실제 완료되도록 하기 위한 패턴이다.

---

## 21. LPIT Flag와 NVIC Pending의 차이

```text
LPIT MSR[TIF0]
= Peripheral 내부 원인 flag

NVIC Pending
= CPU interrupt controller가 처리 대기 중인 IRQ 상태
```

둘은 다른 하드웨어에 있다.

따라서 문제를 디버깅할 때:

```text
TIF0가 안 선다 → LPIT clock/counter 문제
TIF0는 서는데 NVIC pending이 안 선다 → MIER/IRQ routing 문제
Pending은 서는데 ISR 안 감 → NVIC enable/global mask/vector 문제
ISR은 가는데 반복 폭주 → TIF clear/serialization 문제
```

처럼 계층별로 나눈다.

---

## 22. Debugger 체크리스트

```text
PCC LPIT: PCS=6, CGC=1
MCR: M_CEN=1
MIER: TIE0=1
TCTRL0: T_EN=1, MODE=00
TVAL0: 40000000
CVAL0: run 중 감소
MSR: timeout 순간 TIF0=1
NVIC: IRQ48 enabled
```

이 순서로 보면 원인을 빠르게 좁힐 수 있다.

## 관련 Interrupt 문서

LPIT Register 자체의 조회 정보와 Interrupt 학습 문서를 분리한다.

- [Interrupt Routing, NVIC and Vector Table](../interrupts/interrupt-routing-nvic-and-vector-table.md)
- [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md)
- [LPIT Interrupt Example](../../../examples/s32k144/lpit-interrupt/)
- [Vector Table Debugging](../../../debugging/s32k144/lpit-interrupt-vector-table.md)
- [Interrupt Document Index](../../../references/s32k144-interrupt-document-index.md)

현재 Interrupt 실습에서 `MSR`, `MIER`, `TVAL`, `CVAL`, `TCTRL`이 다시 사용되었지만 이 항목들의 `Tracking origin`은 기존 `baseline-import`를 유지한다. 실습은 Reference의 버전 기준이 아니라 관련 Runtime/Usage evidence다.
