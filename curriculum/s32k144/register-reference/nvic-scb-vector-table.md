---
title: S32K144 NVIC, SCB, and Vector Table Reference
document_type: register-reference
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
scope: mixed
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-07
---
# S32K144 NVIC, SCB, and Vector Table Reference

NVIC/SCB는 NXP Peripheral Register Block과 달리 Cortex-M4 Core 영역에 속한다. 이 문서는 IRQ 번호, enable/pending/priority, Vector Index와 VTOR를 구분하고, S32K144 device-specific 사실과 현재 LPIT IRQ 예제 프로젝트의 관찰값을 분리해 기록한다.

## 1. NVIC는 NXP Peripheral과 성격이 다르다

NVIC = Nested Vectored Interrupt Controller.

S32K144의 Cortex-M4F Core에 포함된 Arm interrupt controller다.

```text
NXP LPIT / UART / CAN
       ↓ IRQ request
Arm NVIC
       ↓ exception arbitration
Cortex-M4 CPU
```

NVIC는 LPIT Counter를 세지 않는다.

NVIC가 하는 것:

- IRQ enable/disable
- pending 관리
- active 상태
- priority
- nested/preemption 판단

---

## 2. PPB / SCS

Cortex-M processor-local resource는 `0xE000_xxxx` 영역의 Private Peripheral Bus에 존재한다.

System Control Space(SCS)는 대략:

```text
0xE000_E000 ~ 0xE000_EFFF
```

범위에 위치하며 NVIC, SCB 등 core-local register를 포함한다.

이 주소는 일반 NXP AIPS peripheral의 `0x400x_xxxx` 계열과 다른 계층이다.

---

## 3. 현재 코드의 NVIC Base

```c
#define NVIC_ISER_BASE  (0xE000E100UL)
#define NVIC_ICPR_BASE  (0xE000E280UL)
#define NVIC_IPR_BASE   (0xE000E400UL)
```

관련 주요 register group:

| Register | 일반 Base | 역할 |
|---|---:|---|
| ISER | `0xE000E100` | Set Enable |
| ICER | `0xE000E180` | Clear Enable |
| ISPR | `0xE000E200` | Set Pending |
| ICPR | `0xE000E280` | Clear Pending |
| IABR | `0xE000E300` | Active status |
| IPR | `0xE000E400` | Priority |

---

## 4. 왜 ISER가 여러 개인가

External IRQ가 많기 때문이다.

32-bit ISER 하나가 IRQ 32개를 담당한다.

```text
ISER[0] → IRQ 0~31
ISER[1] → IRQ 32~63
ISER[2] → IRQ 64~95
...
```

따라서 어느 Register인지:

```text
register index = IRQ / 32
```

그 Register 안의 bit는:

```text
bit index = IRQ % 32
```

로 계산한다.

---

## 5. IRQ48 예제

```text
IRQ = 48
```

Register group:

```text
48 / 32 = 1
→ ISER[1], ICPR[1] 등
```

내부 bit:

```text
48 % 32 = 16
→ bit16
```

즉:

```text
ISER[1].bit16 = IRQ48
```

이다.

**IRQ48이 IRQ16으로 바뀌는 것이 아니다.**

`mod 32`는 "32칸짜리 Register 안에서 몇 번째 칸인가"를 구하는 계산이다.

---

## 6. ISER — Interrupt Set-Enable Register

```c
NVIC_ISER[1] = (1UL << 16);
```

의미:

```text
IRQ48 enable
```

Set-enable command 방식이므로 target bit에 1을 write한다.

다른 IRQ enable 상태를 유지하기 위해 굳이 `|=`로 read-modify-write할 필요가 없다.

---

## 7. ICER — Interrupt Clear-Enable Register

해당 IRQ를 disable할 때 target bit에 1 write.

```text
ICER[1].bit16 = 1 write
→ IRQ48 disable
```

ISER와 같은 bit mapping을 사용하지만 command의 의미가 반대다.

---

## 8. ISPR / ICPR — Pending

### ISPR

Software로 IRQ pending을 set할 수 있다.

### ICPR

Pending clear command.

현재:

```c
NVIC_ICPR[LPIT0_CH0_IRQ / 32u] =
    (1UL << (LPIT0_CH0_IRQ % 32u));
```

즉:

```text
ICPR[1].bit16에 1 write
→ IRQ48 stale pending clear
```

Peripheral flag clear와 NVIC pending clear는 서로 다른 동작이다.

---

## 9. IABR — Interrupt Active Bit Register

CPU가 현재 해당 IRQ Handler를 실제 실행 중인지 나타내는 상태.

```text
Pending
→ 아직 처리 기다림

Active
→ 현재 handler execution 중
```

둘은 다르다.

---

## 10. Priority — S32K144의 16단계

S32K144 Cookbook과 기존 device 구성은 External Interrupt당 4개의 implemented priority bit, 즉 16개 logical priority level을 전제로 한다. 현재 RTD Device Header의 `__NVIC_PRIO_BITS` exact definition은 Header 원문 확보 후 최종 대조한다.

```text
4 implemented bits → 2^4 = 16 logical priority levels
```

일반적인 숫자 관계:

```text
0  → 높은 urgency
15 → 낮은 urgency
```

현재 LPIT:

```text
priority = 10
```

---

## 11. IPR는 왜 IRQ 4개당 Register 하나인가

IPR 32-bit register 하나에는 IRQ 4개의 8-bit priority slot이 들어간다.

```text
IPR[0]
 ├─ IRQ0 byte
 ├─ IRQ1 byte
 ├─ IRQ2 byte
 └─ IRQ3 byte
```

S32K144는 각 byte의 상위 4-bit만 실제 priority로 사용한다.

따라서:

```text
IPR register = IRQ / 4
```

IRQ48:

```text
48 / 4 = 12
→ IPR[12]
```

IRQ48 % 4 = 0이므로 IPR[12]의 첫 byte.

실제 priority field 시작:

```text
8 × (IRQ % 4) + 4
= 8×0 + 4
= bit4
```

즉:

```text
bits 7:4
```

이다.

---

## 12. Priority 10 Encode

`priority = 10`이라는 논리값과 실제 IPR byte 표현을 구분한다. `__NVIC_PRIO_BITS == 4`인 CMSIS raw byte 표현에서는:

```text
logical priority = 10 = 0xA
raw IPR byte      = 0xA << 4 = 0xA0
```

반면 NXP Cookbook의 legacy `FSL_NVIC->IP[48] = 0x0A` 형태는 wrapper/header abstraction이 다르므로 `0x0A`와 `0xA0`을 같은 계층의 raw value로 혼동하지 않는다. 현재 RTD Header의 실제 priority API/구조체 정의를 확인한 뒤 예제 코드를 확정한다.

---

## 13. 같은 Priority가 겹치면

여러 IRQ가 같은 priority를 가질 수 있다.

```text
IRQ A priority 10
IRQ B priority 10
```

이것 자체는 오류가 아니다.

일반 Cortex-M 원리상 같은 preemption priority끼리는 서로를 중간에 preempt하지 않는다. 한 ISR이 끝난 뒤 pending된 다른 IRQ가 처리된다.

정확한 preempt/subpriority 분할에는 `SCB->AIRCR.PRIGROUP` 설정이 관여한다.

현재 확인한 LPIT IRQ 예제에서는 PRIGROUP을 직접 바꾸지 않는다.

---

## 14. IRQ Number와 Vector Index

Cortex-M Vector Table 앞 16개 entry는 core exception용이다.

```text
Vector 0  Initial SP
Vector 1  Reset
Vector 2  NMI
...
Vector 15 SysTick
Vector 16 External IRQ0
```

따라서:

```text
External IRQ48
→ Vector index = 16 + 48 = 64
```

---

## 15. Vector byte offset

Vector entry 하나는 32-bit = 4 bytes.

```text
64 × 4 = 256 = 0x100
```

따라서:

```text
LPIT0 CH0 Vector slot = Vector Table Base + 0x100
```

---

## 16. Vector Table은 무엇을 저장하는가

Vector Table은 interrupt source 번호 자체를 저장하는 표가 아니다.

각 slot에 **Handler 진입 주소**를 저장한다.

```text
Vector[64]
→ LPIT0 CH0가 발생했을 때 CPU가 실행할 code address
```

CPU는 C 함수 이름을 검색하지 않는다.

```text
함수 Symbol이 ELF에 존재
≠
Vector가 그 함수를 가리킴
```

이다.

---

## 17. VTOR — Vector Table Offset Register

현재 프로젝트 startup:

```asm
.set VTOR_REG, 0xE000ED08
```

따라서:

```text
0xE000ED08
= VTOR hardware register 자체의 고정 주소
```

이다.

VTOR 안의 값은:

```text
현재 CPU가 사용하는 Vector Table Base
```

다.

예:

```text
VTOR register address = 0xE000ED08
VTOR register value   = 0x1FFF8800   ← 특정 IRQ 예제 build에서 관찰된 값
```

`0xE000ED08`은 Cortex-M4 SCB의 architectural register address지만 `0x1FFF8800` 같은 VTOR 값은 linker/startup/build에 따라 달라지는 **project-observed 값**이다. 주소와 안의 값을 혼동하면 안 된다.

---

## 18. 현재 C 정의

```c
#define SCB_VTOR_REG_ADDRESS  (0xE000ED08UL)
#define SCB_VTOR_REG          (*(volatile uint32_t *)SCB_VTOR_REG_ADDRESS)
```

#### 첫 번째

```text
SCB_VTOR_REG_ADDRESS
→ Register 위치
```

#### 두 번째

```text
SCB_VTOR_REG
→ 그 Register를 실제 read/write한 값
```

---

## 19. Startup의 VTOR 설정

> **Scope: project-observed** — 아래 sequence는 현재 IRQ 예제 프로젝트에서 분석한 startup 구현이다. S32K144 모든 프로젝트의 필수 startup 구조로 일반화하지 않는다.

현재 프로젝트 분석:

```asm
ldr r0, =VTOR_REG
ldr r1, =__RAM_INTERRUPT_START
str r1, [r0]
```

해석:

```text
r0 = 0xE000ED08
r1 = RAM Vector Table Base
VTOR = r1
```

즉 startup이 RAM Vector Table을 현재 active vector로 지정한다.

---

## 20. Runtime Vector Install

현재 코드:

```c
volatile uint32_t *vectorTable =
    (volatile uint32_t *)(uintptr_t)SCB_VTOR_REG;

vectorTable[64] =
    ((uint32_t)(uintptr_t)&LPIT0_Ch0_IRQHandler) | 1UL;
```

흐름:

```text
VTOR read
→ 현재 vector base 얻음
→ Vector[64] 위치 계산
→ LPIT handler address write
```

RAM base를 하드코딩하지 않으므로 linker/startup이 vector 위치를 바꾸고 VTOR도 정상 설정하면 새 위치를 따라간다.

---

## 21. Thumb Bit

Cortex-M exception vector에는 올바른 Thumb-state handler address가 들어가야 한다. 정상적인 함수 포인터/ABI와 CMSIS 사용에서는 toolchain과 API가 적절한 handler address 표현을 제공한다.

현재 IRQ 예제 구현은 defensive하게:

```c
handler_address | 1UL
```

을 사용하지만 이것을 모든 vector 설치 코드의 필수 규칙으로 일반화하지 않는다. 이 `| 1UL`은 **project-specific technique**으로 추적한다.

---

## 22. DSB / ISB

현재 IRQ 예제 구현은 RAM Vector Table을 수정한 뒤 다음 barrier를 실행한다.

```asm
dsb
isb
```

각 instruction의 일반적인 의미는:

```text
DSB → 이전 memory access 완료를 동기화
ISB → 이후 instruction fetch/execution pipeline을 동기화
```

다만 Arm CMSIS Cortex-M4의 `NVIC_SetVector()` 구현은 vector entry write 후 DSB/ISB를 architectural 필수 절차로 요구하지 않는다. 따라서 이 barrier는 **현재 구현의 보수적 synchronization 조치**로 기록하며, Cortex-M4 vector patch의 보편적 필수 규칙으로 설명하지 않는다.

---

## 23. Weak / Strong Symbol

Cookbook legacy startup은 Vector Table이 `LPIT0_Ch0_IRQHandler` symbol을 직접 참조하는 구조일 수 있다.

그 경우:

```text
startup weak handler
+
application strong handler
→ linker가 strong 선택
```

하지만 현재 RTD project에서는 Vector64 초기 entry가 `undefined_handler`를 가리켰다.

따라서 함수 이름만 같은 strong symbol을 작성해도 vector 연결이 자동 변경되지 않았다.

이 프로젝트에서는 runtime vector install 단계가 필요했다.

---

## 24. Interrupt 전체 경로

```text
LPIT CVAL timeout
      ↓
LPIT MSR[TIF0] = 1
      ↓
LPIT MIER[TIE0] = 1 ?
      ↓ yes
IRQ48 request
      ↓
NVIC ISER enable?
      ↓
Pending / Priority arbitration
      ↓
Cortex-M exception entry
      ↓
VTOR에서 Vector Table Base 확인
      ↓
Vector[64] Handler address fetch
      ↓
LPIT0_Ch0_IRQHandler
      ↓
TIF0 W1C clear
      ↓
exception return
```

이 흐름을 계층별로 분리해 이해해야 한다.

## 관련 Interrupt 문서

- [Interrupt Routing, NVIC and Vector Table](../interrupts/interrupt-routing-nvic-and-vector-table.md)
- [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md)
- [LPIT Interrupt Example](../../../examples/s32k144/lpit-interrupt/)
- [LPIT Interrupt Vector Table Debugging](../../../debugging/s32k144/lpit-interrupt-vector-table.md)
- [Interrupt Document Index](../../../references/s32k144-interrupt-document-index.md)

특정 build의 VTOR runtime value, 초기 Vector[64] target, runtime Vector64 install은 architecture constant가 아니라 `PROJECT-001`의 project evidence로만 유지한다.
