---
title: S32K144 UART Document Index
document_type: reference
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
  code_tested: true
  register_checked: false
  hardware_tested: true
  measured: false
  fault_tested: false
last_verified: 2026-08-12
---

# S32K144 UART Document Index

S32K144 Day 7 UART 학습에서 다룬 UART frame, EVB/OpenSDA routing,
LPUART clock/baud, TX/RX internal data path, polling, FIFO/interrupt,
DMA, command parser와 실제 Board Control 실습의 자료 역할과 검증 경계를 관리한다.

공식 PDF 원본은 저장소에 복사하지 않는다.

## 관련 저장소 문서

### Concept

- [UART Frame, Signal and Timing Fundamentals](../curriculum/s32k144/uart/uart-frame-signal-and-timing.md)
- [S32K144 EVB LPUART Routing and OpenSDA](../curriculum/s32k144/uart/s32k144-evb-lpuart-routing-and-opensda.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](../curriculum/s32k144/uart/lpuart-clock-baud-oversampling-and-resynchronization.md)
- [LPUART TX/RX Data Path and Status Semantics](../curriculum/s32k144/uart/lpuart-tx-rx-data-path-and-status.md)
- [LPUART Polling, Super-Loop Limits and Error-Aware Receive](../curriculum/s32k144/uart/lpuart-polling-and-error-handling.md)
- [LPUART FIFO, Interrupt Service and Software Ring Buffers](../curriculum/s32k144/uart/lpuart-fifo-interrupt-and-ring-buffer.md)
- [LPUART DMA Integration, Fixed-Block Transfer and Ping-Pong Buffering](../curriculum/s32k144/uart/lpuart-dma-integration-and-buffering.md)
- [UART Command Layer and Fixed-Buffer Line Parser](../curriculum/s32k144/uart/uart-command-and-line-parser.md)

### Register Living Reference

- [LPUART BAUD and CTRL Registers](../curriculum/s32k144/register-reference/lpuart-baud-control-registers.md)
- [LPUART STAT, DATA, FIFO and WATER Registers](../curriculum/s32k144/register-reference/lpuart-status-data-fifo-registers.md)
- [eDMA / DMAMUX Registers](../curriculum/s32k144/register-reference/edma-dmamux-registers.md)
- [Register Master Index](../curriculum/s32k144/register-reference/register-index.md)
- [Register Open Issues](../curriculum/s32k144/register-reference/open-issues.md)

### Lab / Example

- [UART One-Character Command Board Control Lab](../labs/s32k144/uart-command-board-control.md)
- [UART One-Character Command Board Control Example](../examples/s32k144/uart-command-board-control/)

## 1. 입력 학습 패키지 처리

Day 7 원본 패키지의 Stage 구조는 대화 학습 순서이므로 GitHub 정본 파일명으로
그대로 사용하지 않았다.

| 원본 범위 | GitHub 반영 |
|---|---|
| Stage 1 | UART frame/signal/timing concept |
| Stage 2 | EVB/OpenSDA routing concept |
| Stage 3~4 | Clock/Baud/OSR/Resynchronization concept |
| Stage 5~6 | TX/RX internal data-path concept |
| Stage 7A~7B | LPUART register reference |
| Stage 8A~9B | Polling/non-blocking/error-aware concept |
| Stage 10A~10C | Lab/Example/RTD compatibility |
| Stage 11A~11C | FIFO/interrupt/ring-buffer concept |
| Stage 12A~12D | UART-DMA integration concept |
| Stage 13 | Line-command parser concept / additional challenge |
| Stage 14 | 이번 GitHub 반영에서 제외 |
| Audit/Recovery/Stage bookkeeping | 저장소 정본으로 올리지 않음 |

## 2. 현재 개발 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| UART | LPUART1 |
| RX | PTC6 / ALT2 |
| TX | PTC7 / ALT2 |
| Blue LED | PTD0 / Active-Low |
| Target Baud | 9600 |
| Format | 8-N-1 |
| Current verified service | Blocking Polling |

## 3. 자료 적용 우선순위

```text
실제 S32K144 Part / Mask Set
→ 최신 공식 Reference Manual
→ 최신 Data Sheet
→ 해당 Mask Set Errata
→ 현재 RTD/device header
→ EVB Schematic / User Manual
→ NXP Cookbook/Application Note
→ 기존 학습 package와 분석 자료
```

Cookbook과 구 Reference Manual 설명을 현재 RTD C interface의 정본으로 사용하지 않는다.

## 4. 입력 자료와 역할

| 자료 | 역할 |
|---|---|
| S32K1xx MCU Family Reference Manual | Register/Peripheral 동작 재검증 기준 |
| S32K1xx Data Sheet | Electrical/clock operating condition |
| S32K144EVB-Q100 Schematic Rev.C1 | OpenSDA/PTC6/PTC7 board routing source |
| S32K1xx Series Cookbook AN5413 Rev.5 | legacy example flow |
| 현재 RTD Header | 실제 `IP_*`, field macro, member 기준 |
| Day 7 Stage package | 학습 설명/질문/설계 source |
| 실제 `main.c` 기준 코드 | Target Build/Board Runtime evidence |
| Stage 13 Host Test | Hardware-independent parser evidence |

## 5. 실제 Target에서 확인된 범위

```text
LPUART1 / PTC6 RX / PTC7 TX
9600 target / 8-N-1
SOSC 8 MHz → SOSCDIV2 /1 → LPUART1
OSR field 15 → actual 16x
SBR 52

Blocking TX/RX Polling
1 / 0 / t / s / h command
PTD0 Active-Low Blue LED control

Compile / Link PASS
Flash / Run PASS
Board functional PASS
```

## 6. 현재 Target에서 확인하지 않은 범위

```text
FIFO Runtime
RX/TX Interrupt Runtime
Software Ring Buffer Target Runtime
LPUART1 exact IRQ/vector/handler
UART DMA Runtime
LPUART1 RX/TX exact DMAMUX request source
DMA IRQ/vector/handler
RIDMAE EOP runtime
Stage 13 line parser Target integration
Register snapshot
Oscilloscope / Logic Analyzer measurement
Fault Injection
```

## 7. Stage 13 Parser 검증 경계

원본 package 기록:

```text
Hardware-independent parser
Compiler : GCC
Mode     : C11
Warnings : -Wall -Wextra -Werror
Result   : PASS
```

이 결과는 parser core에만 적용한다.

```text
Host parser PASS
≠
S32K144 Target integration PASS
```

따라서 verified Example `main.c`에는 Stage 13 integration candidate를 합치지 않았다.

## 8. UART Register Reference 추적

신규 Register 정본:

```text
lpuart-baud-control-registers.md
lpuart-status-data-fifo-registers.md
```

Tracking origin:

```text
2026-08-12 / Day 7 UART source
```

현재 verified source에서 직접 사용:

```text
PCC LPUART1 PCS/CGC
PORTC PCR6/PCR7 MUX
BAUD OSR/SBR
CTRL TE/RE
STAT TDRE/RDRF/OR
DATA read/write
```

## 9. OPEN-009

UART의 current-Revision/RTD 검증은
[OPEN-009](../curriculum/s32k144/register-reference/open-issues.md)로 추적한다.

핵심:

```text
최신 RM field-by-field 대조
현재 S32K144_LPUART.h exact macro
STAT mixed W1C/RW access
FIFO/Watermark exact rule
LPUART1 IRQ/vector
DMAMUX RX/TX source
DMA access width
RIDMAE EOP behavior
```

## 10. 측정/디버깅 제외 경계

이번 Day 7 GitHub 반영에서 다음 자료는 정식 산출물로 만들지 않는다.

```text
Oscilloscope waveform
Logic Analyzer decode
Hardware Debugging checklist
Debugger Watch procedure
Fault Injection
Stage 14 measurement/debugging
```

따라서 `measured=false`, `fault_tested=false`를 유지한다.

## 11. 후속 검증 시 갱신할 파일

UART 관련 Target 확장이 실제 검증되면 최소 다음을 함께 갱신한다.

```text
관련 UART Concept
Lab / Example
Register Reference
Register Master Index
Open Issues
UART Document Index
Root/Curriculum/Labs/Examples README
ROADMAP
```
