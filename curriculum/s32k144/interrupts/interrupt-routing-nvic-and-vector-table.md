---
title: S32K144 Interrupt Routing, NVIC, and Vector Table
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
last_verified: 2026-08-07
---

# S32K144 Interrupt Routing, NVIC, and Vector Table

S32K144의 Peripheral event가 Cortex-M4F의 Interrupt Handler 실행으로 이어지는 경로를 정리한다. 핵심은 `Peripheral flag`, `Interrupt request`, `NVIC pending`, `IRQ number`, `Vector index`, `VTOR`, `ISR`를 서로 다른 계층으로 구분하는 것이다.

> 이 문서는 일반 Interrupt 구조를 설명한다. 특정 build의 RAM Vector 주소와 Handler 연결 문제는 [LPIT Interrupt Vector Table Debugging](../../../debugging/s32k144/lpit-interrupt-vector-table.md)에서 별도로 다룬다.

## 관련 문서

- [LPIT Interrupt 실습](../../../labs/s32k144/lpit-interrupt.md)
- [LPIT Interrupt 예제](../../../examples/s32k144/lpit-interrupt/)
- [NVIC, SCB and Vector Table Register Reference](../register-reference/nvic-scb-vector-table.md)
- [LPIT Register Reference](../register-reference/lpit-registers.md)
- [Interrupt 기준 자료](../../../references/s32k144-interrupt-document-index.md)

## 1. Polling과 Interrupt

### Polling

Polling에서는 CPU가 Peripheral status를 반복해서 읽는다.

```text
CPU main loop
  ↓
LPIT MSR[TIF0] 확인
  ↓
0이면 다시 확인
1이면 처리
```

장점은 흐름이 단순하다는 것이다. 반면 CPU가 실제 사건이 없는 동안에도 계속 Register를 확인한다.

### Interrupt

Interrupt에서는 Peripheral과 NVIC가 CPU에 사건 도착을 알린다.

```text
CPU는 main code 실행
        ↓
LPIT timeout
        ↓
Interrupt request
        ↓
NVIC arbitration
        ↓
CPU가 ISR 진입
        ↓
ISR 종료 후 이전 code로 복귀
```

Interrupt를 사용한다고 Peripheral의 실제 timeout 계산을 CPU가 대신하는 것은 아니다. LPIT Counter는 LPIT hardware가 수행한다.

## 2. 전체 Interrupt 경로

LPIT0 Channel 0을 예로 들면 다음 계층을 지난다.

```text
LPIT CVAL 감소
    ↓
Timeout event
    ↓
LPIT MSR[TIF0] = 1
    ↓ MIER[TIE0] = 1
LPIT interrupt request
    ↓
NVIC IRQ48 pending/enable/priority
    ↓
Cortex-M4 exception acceptance
    ↓
SCB VTOR에서 Vector Table base 확인
    ↓
Vector[16 + 48] 조회
    ↓
Handler 주소로 분기
    ↓
ISR에서 source flag 처리
    ↓
Exception return
```

이 경로 중 한 단계라도 잘못되면 `TIF0=1`인데 ISR에 진입하지 않는 상황이 가능하다.

## 3. Peripheral Flag와 Interrupt Request

LPIT `MSR[TIF0]`은 LPIT 내부 event 상태다.

```text
Timeout 발생
→ TIF0 = 1
```

하지만 `TIF0=1`만으로 CPU Interrupt가 반드시 발생하는 것은 아니다.

```text
TIF0 = 1
AND
MIER[TIE0] = 1
→ LPIT interrupt request 가능
```

즉 다음은 서로 다르다.

| 계층 | 예 | 의미 |
|---|---|---|
| Peripheral event flag | `LPIT.MSR[TIF0]` | LPIT에서 timeout이 발생했음 |
| Peripheral interrupt enable | `LPIT.MIER[TIE0]` | 해당 event를 IRQ request로 내보낼지 허용 |
| NVIC pending | IRQ48 pending | NVIC가 처리 대기 중인 상태 |
| NVIC active | IRQ48 active | CPU가 현재 해당 Handler를 수행 중 |

## 4. NVIC의 역할

NVIC는 Nested Vectored Interrupt Controller다. Cortex-M4 Core에 포함되어 다음을 담당한다.

- External IRQ enable/disable
- pending 상태
- active 상태
- priority
- preemption/nesting 판단
- CPU exception 진입 지원

NVIC는 LPIT Counter를 세거나 LPIT의 TIF flag를 생성하지 않는다.

```text
NXP Peripheral
LPIT / LPUART / FlexCAN / ...
          ↓ IRQ request
Arm NVIC
          ↓ arbitration
Cortex-M4 CPU
```

## 5. NVIC Register Group

대표적인 Cortex-M4 NVIC 영역은 다음과 같다.

| Register | Base | 역할 |
|---|---:|---|
| ISER | `0xE000E100` | Interrupt Set-Enable |
| ICER | `0xE000E180` | Interrupt Clear-Enable |
| ISPR | `0xE000E200` | Interrupt Set-Pending |
| ICPR | `0xE000E280` | Interrupt Clear-Pending |
| IABR | `0xE000E300` | Interrupt Active 상태 |
| IPR | `0xE000E400` | Interrupt Priority |

S32K144 Peripheral의 `0x400x_xxxx` 영역과 달리, NVIC/SCB는 Cortex-M processor-local System Control Space에 속한다.

## 6. IRQ48에서 `/32`와 `%32`

ISER, ICER, ISPR, ICPR 같은 Register는 32-bit Register 하나가 IRQ 32개를 담당한다.

```text
Register index = IRQ / 32
Bit index      = IRQ % 32
```

LPIT0 Channel 0의 External IRQ number가 48이라면:

```text
48 / 32 = 1
48 % 32 = 16
```

따라서:

```text
IRQ48
→ 두 번째 Register group
→ ISER[1], ICPR[1], ...
→ 그 안의 bit16
```

**`48 % 32 = 16`은 IRQ48이 IRQ16으로 바뀐다는 뜻이 아니다.** IRQ48의 상태를 32-bit Register 배열에서 어느 위치로 표현하는지 계산한 것이다.

## 7. Enable, Pending, Active

### Enable

```text
ISER[1].bit16 = 1 write
→ IRQ48 enable
```

### Pending

Pending은 Interrupt가 처리 대기 상태라는 의미다.

Peripheral source와 NVIC pending은 같은 Register가 아니다. 따라서 디버깅할 때는 다음을 구분한다.

```text
LPIT TIF0
NVIC IRQ48 pending
```

### Active

Active는 CPU가 현재 해당 IRQ Handler를 수행 중이라는 의미다.

```text
Pending → 처리 대기
Active  → ISR 실행 중
```

Preemption된 ISR도 exception return 전까지 active 상태일 수 있다.

## 8. Priority

Priority 숫자는 일반적으로 값이 작을수록 높은 urgency를 의미한다.

```text
0  → 높은 urgency
...
15 → 낮은 urgency   (4 implemented bits인 경우)
```

다만 다음 세 표현을 혼동하면 안 된다.

```text
Logical priority value
Vendor header가 제공하는 표현
실제 IPR byte의 raw bit pattern
```

표준 CMSIS `NVIC_SetPriority()`는 device header의 `__NVIC_PRIO_BITS`를 사용해 logical priority를 implemented MSB 위치로 배치한다. 예를 들어 **4 priority bits가 구현된 조건**에서 logical priority 10은 raw priority byte에서 `0xA0` 형태가 된다.

NXP Cookbook의 legacy 예제는 자체 header 표현을 사용하므로, Cookbook의 raw source literal과 현재 RTD/CMSIS Register 표현을 정의 확인 없이 직접 동일시하지 않는다. 현재 프로젝트의 `__NVIC_PRIO_BITS` exact definition은 Register Reference의 `OPEN-002`로 추적한다.

## 9. 같은 Priority가 겹치면

같은 priority를 가진 Interrupt가 동시에 pending될 수 있다. Priority number만으로 모든 순서를 결정하는 것은 아니다.

Cortex-M exception arbitration에는 현재 active exception, configurable priority, exception number 등의 구조가 함께 작용한다. 따라서 학습 단계에서는 다음 원칙을 우선한다.

- 더 높은 urgency의 Interrupt가 낮은 urgency보다 우선할 수 있다.
- 동일 priority라고 해서 두 Interrupt가 동시에 CPU instruction을 실행하는 것은 아니다.
- 한 ISR을 실행하는 동안 다른 IRQ는 pending으로 남을 수 있다.
- 상세 tie-break/preemption은 Cortex-M priority 모델과 현재 priority grouping을 함께 확인한다.

## 10. IRQ Number, Exception Number, Vector Index

External IRQ number와 Vector Table index는 다르다.

Cortex-M Vector Table 앞에는 Core exception entry가 존재한다.

```text
Vector[0]   Initial MSP
Vector[1]   Reset
...
Vector[15]  SysTick
Vector[16]  External IRQ0
Vector[17]  External IRQ1
...
```

따라서 External IRQ `n`은:

```text
Vector index = 16 + n
```

LPIT0 CH0 IRQ48:

```text
16 + 48 = 64
```

즉 LPIT0 CH0의 Handler pointer는 **Vector[64]**에 대응한다.

32-bit pointer entry라면 Vector Table base로부터 offset은:

```text
64 × 4 = 256 bytes = 0x100
```

이다.

## 11. Vector Table

Vector Table은 Interrupt source의 현재 flag 값을 저장하는 표가 아니다. CPU가 exception/interrupt에 진입할 때 사용할 Handler address를 제공한다.

```text
Vector Table
+0x000  Initial MSP
+0x004  Reset Handler
...
+0x100  External IRQ48 Handler entry
```

따라서 C 코드에 다음 함수가 존재해도:

```c
void LPIT0_Ch0_IRQHandler(void)
```

Vector Table의 해당 slot이 그 함수 주소와 연결되지 않았다면 CPU는 그 함수로 들어가지 않는다.

## 12. VTOR

VTOR는 Vector Table Offset Register다.

```text
VTOR register 자체의 주소
= 0xE000ED08
```

그리고:

```text
VTOR register 안에 저장된 값
= 현재 CPU가 사용하는 Vector Table base
```

는 별개의 주소다.

예를 들어 어떤 build가 RAM Vector Table을 사용한다면:

```text
0xE000ED08          ← VTOR register address
       │
       └─ [value]   ← RAM Vector Table base
```

이 구조를 이해해야 `VTOR 주소`와 `Vector Table 주소`를 혼동하지 않는다.

## 13. Static Vector와 Runtime Vector

Vector 연결 방식은 프로젝트에 따라 달라질 수 있다.

### Static Vector

Startup Vector Table이 특정 Handler symbol을 직접 참조한다.

```text
Vector[64]
→ LPIT0_Ch0_IRQHandler
```

### Weak Handler override

Startup이 weak default handler를 제공하고 application의 strong symbol이 이를 대체하는 구조를 사용할 수 있다.

### Runtime Vector update

Vector Table을 RAM에 둔 프로젝트에서는 runtime에 특정 entry를 갱신할 수도 있다. CMSIS도 RAM에 재배치된 Vector Table을 수정하는 `NVIC_SetVector()` 계열 API를 제공한다.

**S32K144가 반드시 runtime vector patch를 요구하는 것은 아니다.** 현재 LPIT IRQ 예제 프로젝트에서 왜 runtime patch를 사용했는지는 Debugging 문서에서 별도로 설명한다.

## 14. Interrupt 처리의 최소 원칙

ISR은 최소한 Interrupt source가 다시 즉시 요청되지 않도록 source 상태를 올바르게 처리해야 한다.

LPIT TIF가 W1C로 확인된 조건에서는 예를 들어:

```c
IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;
```

처럼 target flag를 clear한다.

`MSR[TIF]` access semantic과 read-after-write 적용 조건은 현재 최신 RM 재검증 항목이므로 [Open Issues](../register-reference/open-issues.md)의 `OPEN-005`를 따른다.

## 15. 디버깅 순서

ISR에 들어오지 않는다면 다음 순서를 사용한다.

```text
1. Peripheral counter가 실제 진행하는가?
2. Peripheral source flag가 발생하는가?
3. Peripheral interrupt enable이 켜져 있는가?
4. NVIC IRQ가 enable되어 있는가?
5. stale pending 상태가 있는가?
6. priority 설정이 의도한 값인가?
7. VTOR는 어디를 가리키는가?
8. 해당 Vector slot에는 어떤 Handler가 들어 있는가?
9. CPU global interrupt mask 상태는 무엇인가?
10. ISR 진입 후 source flag를 올바르게 clear하는가?
```

이 순서는 Peripheral 문제와 Core/Vector 문제를 분리하는 데 목적이 있다.

## 16. 핵심 정리

```text
Peripheral flag ≠ NVIC pending
IRQ48 ≠ bit16
IRQ48 ≠ Vector index 48
IRQ48 → Vector[64]
0xE000ED08 = VTOR register address
VTOR value = current Vector Table base
ISR symbol 존재 ≠ Vector 연결 완료
runtime vector patch = 가능한 구현 중 하나
```
