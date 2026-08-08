---
title: S32K144 LPIT Interrupt Example
document_type: example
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

# S32K144 LPIT Interrupt Example

S32K144EVB-Q100에서 LPIT0 Channel 0 timeout을 IRQ48 Interrupt로 처리하는 직접 Register 접근 예제다.

## 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| 코드 | `main.c` |

## 동작

```text
SOSC 8 MHz
→ SPLL 160 MHz
→ Core 80 MHz
→ SPLLDIV2 40 MHz
→ LPIT0 CH0 TVAL 40,000,000
→ 약 1초 timeout
→ IRQ48
→ LPIT0_Ch0_IRQHandler
→ Blue LED toggle
```

`main()`은 LPIT flag를 polling하지 않고 `g_idleCounter`를 계속 증가시킨다. ISR은 `g_lpitCh0IrqCount`를 증가시킨다.

## 현재 프로젝트의 Vector 처리

이 예제는 분석 대상 프로젝트의 startup이 RAM Vector Table을 사용하고, 초기 Vector64가 사용자 LPIT ISR과 연결되지 않았던 문제를 해결하기 위해 runtime vector install을 포함한다.

```text
SCB VTOR
→ current RAM Vector Table base
→ Vector[64]
→ LPIT0_Ch0_IRQHandler
```

이 방식은 S32K144의 유일한 Interrupt 등록 방법이 아니다. 다른 프로젝트에서는 static vector, weak handler override, RTD interrupt controller 또는 RTOS가 vector를 관리할 수 있다.

자세한 원인은 [Vector Table Debugging](../../../debugging/s32k144/lpit-interrupt-vector-table.md)을 참고한다.

## 코드 사용 전 확인

1. 현재 프로젝트가 같은 S32K144/RTD header 구조를 사용하는지 확인한다.
2. `PCC_LPIT_INDEX` 또는 `PCC_LPIT0_INDEX`가 존재하는지 확인한다.
3. 현재 project startup이 RAM Vector Table을 사용하는지 확인한다.
4. 현재 `__NVIC_PRIO_BITS` 및 Device Header 정의를 확인한다.
5. `SOSCCFG=0x24`는 현재 학습 코드의 값이며 `OPEN-001`이 남아 있다.
6. LPIT `MSR[TIF]`, synchronization, read-after-write 세부 조건은 `OPEN-005`가 남아 있다.

## 검증 상태

원본 학습 자료에는 build, ELF symbol, vector 및 disassembly 기반 정적 검증 기록이 있다. 이 GitHub 후보본에서는 다음을 별도로 남긴다.

```text
Target hardware execution: 재확인 필요
Debugger register capture: 재확인 필요
Measured period: 실측 전
```

따라서 이 예제의 존재만으로 `hardware-tested` 또는 `measured`로 간주하지 않는다.

## 관련 문서

- [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md)
- [Interrupt Routing, NVIC and Vector Table](../../../curriculum/s32k144/interrupts/interrupt-routing-nvic-and-vector-table.md)
- [LPIT Register Reference](../../../curriculum/s32k144/register-reference/lpit-registers.md)
- [NVIC/SCB Register Reference](../../../curriculum/s32k144/register-reference/nvic-scb-vector-table.md)
- [Interrupt Document Index](../../../references/s32k144-interrupt-document-index.md)
