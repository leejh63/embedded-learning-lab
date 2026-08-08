---
title: S32K144 eDMA Software-Triggered Memory Copy Example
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
last_verified: 2026-08-08
---

# S32K144 eDMA Software-Triggered Memory Copy Example

S32K144 eDMA Channel 0을 Software Request로 실행하는 직접 Register 접근 예제다.

하나의 `main()`에서 두 작업을 순서대로 수행한다.

```text
STEP 1
"Hello World"
→ eDMA
→ 단일 Destination byte

STEP 2
source[16]
→ eDMA
→ destination[16]
```

## 파일

```text
README.md
main.c
```

## 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| DMA | Software-triggered eDMA |
| Channel | 0 |

## 코드 구조

```text
main
├─ WDOG_Disable
├─ DMA_TCD_Init_Cookbook
├─ DMA_Run_Channel
├─ Breakpoint 1
├─ DMA_TCD_Init_ArrayCopy
├─ DMA_Run_Channel
├─ Breakpoint 2
└─ idle loop
```

`DMA_Run_Channel()`은 `SSRT`를 반복 write하여 Minor Loop Service Request를 발생시킨다.

```text
SSRT
→ eDMA Minor Loop
→ START/ACTIVE retire
→ 다음 SSRT
```

`DONE=1`이면 Major Loop가 끝난 것으로 보고 반복을 종료한다.

## DMA instance abstraction

현재 원본 학습 자료는 Header 차이를 고려해 다음 구조를 사용한다.

```c
#if defined(IP_DMA)
    #define DMA_HW    (IP_DMA)
#elif defined(IP_DMA_0)
    #define DMA_HW    (IP_DMA_0)
#elif defined(DMA)
    #define DMA_HW    (DMA)
#else
    #error "DMA peripheral instance macro not found"
#endif
```

이 코드는 여러 가능한 이름을 무조건 S32K144 표준이라고 선언하기 위한 것이 아니다.

현재 설치된 RTD 3.0.0 QLP06 Header에서 실제 사용 가능한 symbol을 확인해야 한다.

관련 Issue:

```text
OPEN-006
```

## STEP 1 예상 결과

```text
TCD0_Dest = 'd' = 0x64
g_cookbookComplete = 1
```

이유:

```text
Source SOFF = +1
Destination DOFF = 0
CITER/BITER = 11
```

즉 문자 11개가 같은 Destination byte에 차례로 write된다.

## STEP 2 예상 결과

```text
destination[0..15]
=
00 01 02 03 04 05 06 07
08 09 0A 0B 0C 0D 0E 0F

g_arrayCopyComplete = 1
```

설정:

```text
SOFF = +1
DOFF = +1
NBYTES = 1
CITER/BITER = 16
```

## Breakpoint

### Breakpoint 1

첫 번째:

```c
__asm volatile ("nop");
```

확인:

```text
TCD0_Dest
g_cookbookComplete
TCD[0].CSR
TCD[0].CITER
ES
ERR
```

### Breakpoint 2

두 번째:

```c
__asm volatile ("nop");
```

확인:

```text
source
destination
g_arrayCopyComplete
TCD[0].CSR
TCD[0].CITER
ES
ERR
```

## CITER 관찰

`DMA_Run_Channel()`의:

```c
g_minorLoopCount++;
```

에 Breakpoint를 두면 Minor Loop 진행을 관찰하기 쉽다.

Major completion에서 `CITER`가 `BITER` 값으로 reload될 수 있으므로 마지막 시점의 값만 보고 CITER가 감소하지 않았다고 판단하지 않는다.

## 현재 검증 상태

원본 Day 4 자료에는 두 transfer가 모두 Target에서 동작 확인 완료라고 기록되어 있다.

그러나 이 GitHub 후보 파일은 아직 별도 재실행하지 않았다.

따라서:

```text
source material runtime claim = supplied
current example code-tested = false
current target hardware-tested = false
current register capture = false
```

로 유지한다.

## 사용 전 확인

1. 현재 Project가 S32K144용인지 확인한다.
2. 실제 설치 Header에서 DMA instance symbol을 확인한다.
3. `S32K144_DMA.h`, `S32K144_WDOG.h`가 현재 Project Header 구성과 맞는지 확인한다.
4. `DMA_TCD_*` macro와 TCD struct member 이름을 확인한다.
5. `OPEN-006`이 해결되지 않은 field/offset을 확정값으로 일반화하지 않는다.
6. Error 실험에서 임의의 invalid memory address를 사용하지 않는다.

## 관련 문서

- [eDMA Software-Triggered Memory Copy Lab](../../../labs/s32k144/edma-software-trigger-memory-copy.md)
- [eDMA Architecture](../../../curriculum/s32k144/edma/edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing / Scatter-Gather / BWC](../../../curriculum/s32k144/edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- [eDMA / DMAMUX Register Reference](../../../curriculum/s32k144/register-reference/edma-dmamux-registers.md)
- [eDMA Document Index](../../../references/s32k144-edma-document-index.md)
