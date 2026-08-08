---
title: S32K144 LPIT Interrupt Vector Table Debugging
document_type: debugging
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

# S32K144 LPIT Interrupt Vector Table Debugging

LPIT/NVIC 설정을 추가했는데 작성한 ISR에 진입하지 않았던 프로젝트 사례를, Peripheral → NVIC → Vector Table → startup 순서로 분해하여 원인을 찾은 기록이다.

> 이 문서의 `RAM Vector base`, `undefined_handler`, runtime Vector install은 **분석 대상 프로젝트에 한정된 관찰/해결**이며 Register Reference의 `PROJECT-001`로 추적한다. S32K144의 모든 프로젝트가 같은 startup 구조를 사용하는 것은 아니다.

## 관련 문서

- [LPIT Interrupt Lab](../../labs/s32k144/lpit-interrupt.md)
- [LPIT Interrupt Example](../../examples/s32k144/lpit-interrupt/)
- [Interrupt Routing, NVIC and Vector Table](../../curriculum/s32k144/interrupts/interrupt-routing-nvic-and-vector-table.md)
- [NVIC/SCB Register Reference](../../curriculum/s32k144/register-reference/nvic-scb-vector-table.md)
- [Interrupt 기준 자료](../../references/s32k144-interrupt-document-index.md)

## 1. 증상

초기 문제를 단순화하면 다음과 같았다.

```text
Clock 설정 완료
LPIT counter 설정 완료
MIER 설정 완료
NVIC pending clear / priority / enable 설정
LPIT0_Ch0_IRQHandler 함수 작성

그런데
→ 원하는 ISR에 진입하지 않음
```

이때 `NVIC 설정이 틀렸다`고 바로 결론내리지 않고 Interrupt 경로를 계층별로 분해했다.

## 2. 진단 전략

```text
Peripheral가 사건을 만드는가?
    ↓
Peripheral가 IRQ request를 허용하는가?
    ↓
NVIC가 IRQ를 받도록 설정됐는가?
    ↓
CPU가 사용할 Vector Table은 어디인가?
    ↓
IRQ48에 대응하는 Vector[64]는 누구를 가리키는가?
```

이 방식의 목적은 다음 두 문제를 구분하는 것이다.

```text
LPIT 자체가 작동하지 않는 문제
vs
LPIT는 정상인데 Handler 연결이 잘못된 문제
```

## 3. LPIT 자체 분리

확인 항목:

```text
PCC LPIT clock
MCR[M_CEN]
TVAL
CVAL
TCTRL[T_EN]
MSR[TIF0]
MIER[TIE0]
```

`CVAL`이 Run 상태에서 감소한다면 LPIT Counter 경로가 실제 진행 중인지 판단하는 데 유용하다. 그러나 이것만으로 NVIC/Vector까지 정상임을 증명하지 않는다.

## 4. NVIC 분리

LPIT0 CH0 IRQ는 48이다.

```text
48 / 32 = 1
48 % 32 = 16
```

따라서:

```text
ICPR[1].bit16
ISER[1].bit16
```

을 확인한다.

여기까지 정상이어도 Vector 연결이 잘못되면 원하는 ISR로 진입할 수 없다.

## 5. IRQ48에서 Vector64 찾기

Cortex-M external IRQ는 Vector Table의 Core exception 16개 뒤에 배치된다.

```text
16 + IRQ48 = Vector64
```

Entry offset:

```text
64 × 4 = 0x100
```

따라서 CPU가 사용할 실제 Handler pointer는:

```text
current Vector Table base + 0x100
```

에서 조사한다.

## 6. VTOR register와 Vector Table base

중요한 구분:

```text
0xE000ED08
= SCB VTOR register 자체의 주소
```

그리고:

```text
*(0xE000ED08)
= 현재 Vector Table base
```

는 다른 값이다.

분석 대상 build에서는 VTOR value로 RAM 영역의 `0x1FFF8800`이 관찰/기록되었다. 이 값은 Cortex-M architecture constant가 아니라 **해당 build의 linker/startup 결과**다.

따라서 코드에서는 RAM Vector base를 고정값으로 쓰기보다 VTOR의 현재 값을 읽는 방식이 사용되었다.

## 7. Root Cause — Vector64가 사용자 ISR을 가리키지 않음

분석 대상 프로젝트의 startup/vector 자료를 조사했을 때 External IRQ slot이 generic `undefined_handler`로 초기화되는 구조가 확인되었다.

정리:

```text
LPIT0_Ch0_IRQHandler 함수는 application에 존재

하지만

현재 Vector[64]
→ undefined_handler
```

즉:

```text
Function symbol 존재
≠
Vector Table entry 연결 완료
```

였다.

이것이 LPIT/NVIC 설정이 존재해도 원하는 ISR에 들어가지 않은 핵심 원인으로 분석되었다.

## 8. Cookbook과 현재 프로젝트 startup 차이

Cookbook legacy example은 Vector Table에서 특정 ISR symbol을 직접 연결하는 형태를 보여준다.

개념적으로:

```text
Vector64
→ LPIT0_Ch0_IRQHandler
```

반면 분석 대상 RTD 프로젝트는:

```text
Flash/default vector
→ RAM vector copy
→ VTOR = RAM vector base
→ external entry가 generic handler 상태
```

인 구조였다.

따라서 Cookbook에서 가능한 weak/strong symbol override 흐름을 그대로 기대하면 현재 프로젝트에서는 같은 결과가 나오지 않을 수 있었다.

## 9. Runtime Vector Install 해결

현재 해결은 generated startup/linker 파일을 직접 수정하지 않고, startup이 설정한 RAM Vector Table의 해당 slot만 application 초기화 과정에서 갱신하는 방식이다.

개념:

```text
vectorTable = (uint32_t *)SCB->VTOR
vectorTable[64] = LPIT0_Ch0_IRQHandler address
```

장점:

- RAM Vector base를 build-specific constant로 하드코딩하지 않는다.
- startup/linker generated file을 직접 수정하지 않는다.
- 현재 Vector Table을 따라간다.

제약:

- VTOR가 writable RAM Vector Table을 가리켜야 한다.
- 현재 startup 구조에 의존한다.
- 다른 RTD/RTOS 프로젝트에서는 별도 interrupt registration 방식이 더 적절할 수 있다.

## 10. Manual `| 1UL`의 범위

현재 example은 직접 vector word를 쓰면서 기존 verified build의 구현을 유지한다.

```c
((uint32_t)(uintptr_t)&LPIT0_Ch0_IRQHandler) | 1UL
```

Cortex-M exception handler는 유효한 Thumb-state handler address를 필요로 하지만, 이 수동 OR 연산을 모든 CMSIS/RTD 프로젝트의 필수 API 규칙으로 일반화하지 않는다.

표준 CMSIS나 toolchain이 제공하는 vector API/function address 표현을 사용할 때는 해당 API와 ABI 규칙을 따른다.

이 교정은 Register Reference의 `CORRECTION-002`와 연결한다.

## 11. DSB / ISB의 범위

현재 코드에는 Vector entry write 뒤 barrier가 존재한다.

```c
__asm volatile ("dsb" ::: "memory");
__asm volatile ("isb" ::: "memory");
```

이 코드는 현재 구현에서 보수적인 synchronization 조치로 남길 수 있다. 그러나 **Cortex-M4에서 모든 RAM Vector entry update 뒤 반드시 필요한 universal sequence**로 설명하지 않는다.

이 교정은 `CORRECTION-001`과 연결한다.

## 12. Global Interrupt Mask 확인

Interrupt가 오지 않을 때 NVIC enable만 볼 것이 아니라 CPU global mask도 확인해야 한다.

분석 대상 startup 자료에서는 reset 초기에 interrupt를 mask하고 main 진입 전 unmask하는 sequence가 확인된 것으로 기록되어 있다.

따라서 이 프로젝트에서는 global mask가 최종 root cause가 아니었던 것으로 분석했다.

단, 이 역시 해당 startup source의 project-specific evidence다.

## 13. 정적 검증에서 확보한 증거

원본 진단 자료에는 다음 종류의 검증이 기록되어 있다.

```text
source review
startup review
linker/map review
build success
ELF symbol inspection
flash/static vector inspection
disassembly inspection
```

특히 disassembly에서 runtime vector install이 current VTOR를 읽어 Vector64 offset에 Handler address를 write하는 형태를 확인한 기록이 있다.

이 증거는 **코드가 의도한 구조로 build되었다는 정적 근거**다.

## 14. 아직 별도로 확인해야 하는 Runtime 증거

정적 분석과 실제 Target 실행은 구분한다.

향후 확인:

```text
Debugger에서 VTOR value 직접 확인
Vector64 install 전 값
Vector64 install 후 값
ISR breakpoint 실제 진입
g_lpitCh0IrqCount 증가
Blue LED toggle
실제 timeout 주기
```

이 항목이 확인되기 전에는 문서를 `hardware-tested`나 `measured`로 올리지 않는다.

## 15. Debugger 검증 절차

### Step 1 — VTOR

```text
SCB VTOR register address = 0xE000ED08
```

Debugger에서 VTOR value를 읽고 current Vector Table base를 기록한다.

### Step 2 — Vector64 install 전

```text
slot = VTOR value + 0x100
```

현재 32-bit entry를 기록한다.

### Step 3 — Vector install 후

동일 slot이 사용자 Handler를 가리키는지 확인한다.

### Step 4 — NVIC

```text
IRQ48 enable
IRQ48 pending
IRQ48 priority
```

확인.

### Step 5 — LPIT

```text
TVAL
CVAL
TIF0
TIE0
T_EN
```

확인.

### Step 6 — ISR Breakpoint

Handler에 breakpoint를 두고 실제 진입을 확인한다.

## 16. Debug Halt 주의

`MCR[DBG_EN]=0`이면 Debugger halt 시 LPIT Counter가 멈출 수 있다.

따라서:

```text
Breakpoint에서 CVAL이 고정됨
```

을 곧바로 LPIT fault로 해석하지 않는다. Run 상태와 Halt 상태를 구분한다.

## 17. 실패 증상별 추적표

| 증상 | 다음 확인 |
|---|---|
| `CVAL`이 움직이지 않음 | PCC, M_CEN, T_EN, DBG_EN |
| `TIF0=1`인데 pending 없음 | MIER, IRQ routing |
| pending인데 ISR 없음 | ISER, priority, CPU mask, Vector64 |
| Vector64가 default handler | startup/vector linking |
| ISR 무한 반복 | source flag clear, write completion |
| ISR count 증가, LED 정지 | GPIO/PTOR/active-low |

## 18. 재발 방지 원칙

Interrupt 디버깅에서는 `ISR 함수가 코드에 존재하는지`만 확인하지 않는다.

항상:

```text
Source event
→ Peripheral flag
→ Peripheral IRQ enable
→ NVIC state
→ VTOR
→ Vector slot
→ Handler
→ source clear
```

의 전체 chain을 확인한다.
