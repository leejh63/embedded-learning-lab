---
title: S32K144 Register Reference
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
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-12
---
# S32K144 Register Reference

이 디렉터리는 S32K144 학습 중 실제로 등장한 Register, Field, Encoding,
Access Semantic, Raw Value와 확인 이슈를 **지속적으로 누적하는 Living Reference**다.
Day 실습의 순서를 따라가는 문서가 아니라, 여러 실습이 공통으로 참조하는 조회 기준선이다.

## 역할 경계

```text
Concept 문서       → 왜 그런 구조인지, Hardware가 어떻게 동작하는지
Register Reference → Register/Field/Access/Encoding/Raw Decode의 기준 설명
Lab 문서           → 특정 실습에서 어떤 값과 순서로 사용했는지
Debugging 문서     → 실제 실패 현상, 원인, 관찰값과 해결 과정
```

동일 내용을 여러 파일에 완전히 복제하지 않는다. Reference는 스스로 해석 가능한
최소 설명을 유지하되, 장문의 원리 설명은 기존 Concept 문서로 연결한다.

## 현재 기준 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| 최신 RM 식별정보 | S32K1xx MCU Family Reference Manual Rev.14.2, 2026-02-10 |
| 최신 Data Sheet 식별정보 | S32K1xx Data Sheet Rev.15, 2026-03-05 |
| 실제 MCU Mask Set | 추가 확인 필요 |

## 문서 목록

| 문서 | 역할 |
|---|---|
| [Register Access Fundamentals](register-access-fundamentals.md) | MMIO, pointer syntax, Field, Mask, Access Type, RMW |
| [GPIO / PORT / PCC Registers](gpio-port-pcc-registers.md) | GPIO/PORT/PCC lookup |
| [WDOG Registers](wdog-registers.md) | Watchdog command/control lookup |
| [SCG Clock Registers](scg-clock-registers.md) | SOSC/SPLL/RCCR/CSR lookup |
| [LPIT Registers](lpit-registers.md) | LPIT module/channel/status/interrupt lookup |
| [eDMA / DMAMUX Registers](edma-dmamux-registers.md) | eDMA common/TCD/command/error와 DMAMUX lookup |
| [FTM Core Registers](ftm-core-registers.md) | Counter, Channel, PWM core register lookup |
| [FTM PWM / Synchronization / Output Registers](ftm-pwm-sync-output-registers.md) | Buffer, synchronization, complementary PWM, deadtime, output control |
| [FTM Fault / Filter / Configuration Registers](ftm-fault-filter-config-registers.md) | Fault, filter, quadrature, debug, global time base |
| [ADC Core Conversion Registers](adc-core-conversion-registers.md) | PCC ADC0, SC1n, CFG1, CFG2, Rn |
| [ADC Control / Compare / Calibration Registers](adc-control-calibration-registers.md) | SC2, SC3, compare, calibration |
| [LPUART BAUD / CTRL Registers](lpuart-baud-control-registers.md) | Baud, oversampling, TX/RX enable, IRQ/DMA enable lookup |
| [LPUART STAT / DATA / FIFO / WATER Registers](lpuart-status-data-fifo-registers.md) | Status/error, directional DATA, FIFO/watermark lookup |
| [NVIC / SCB / Vector Table](nvic-scb-vector-table.md) | Cortex-M interrupt controller와 VTOR lookup |
| [Startup / SIM / Assembly](startup-sim-and-assembly.md) | Startup에서 관찰된 symbol과 chip-specific 항목 |
| [Raw Value Catalog](raw-value-catalog.md) | Raw hexadecimal value 빠른 역조회 |
| [Glossary](glossary.md) | Register/MCU 용어 |
| [Register Index](register-index.md) | 전체 Coverage/Verification/출처/실습 추적 |
| [Open Issues](open-issues.md) | 미해결 충돌, 보정 필요 항목, 프로젝트 전용 관찰 |
| [Change Log](CHANGELOG.md) | Reference 의미 변경 이력 |

## 관련 Concept와 Lab

- [GPIO Pin Control과 Register 구조](../gpio/gpio-registers-and-pin-control.md)
- [Clock Sources and Oscillators](../clock/clock-sources-and-oscillators.md)
- [SPLL, Clock Tree and Clock Domains](../clock/spll-clock-tree-and-clock-domains.md)
- [LPIT Architecture, Registers and Modes](../lpit/lpit-architecture-registers-and-modes.md)
- [eDMA Architecture, TCD and Transfer Flow](../edma/edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing, Modulo, Scatter-Gather and BWC](../edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- [DMAMUX and Peripheral DMA Requests](../edma/dmamux-and-peripheral-dma-requests.md)
- [FTM Counter, Channel and PWM](../ftm/ftm-counter-channel-and-pwm.md)
- [FTM Input Capture, Output Compare and Events](../ftm/ftm-input-capture-output-compare-and-events.md)
- [ADC Hardware Fundamentals](../adc/adc-hardware-fundamentals.md)
- [ADC Trigger, Polling and Interrupt](../adc/adc-trigger-polling-and-interrupt.md)
- [ADC DMAMUX and eDMA Pipeline](../adc/adc-dmamux-edma-pipeline.md)
- [ADC to PWM Scaling and Moving Average](../adc/adc-pwm-scaling-and-moving-average.md)
- [ADC Verification and Troubleshooting](../adc/adc-verification-and-troubleshooting.md)
- [UART Frame, Signal and Timing](../uart/uart-frame-signal-and-timing.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](../uart/lpuart-clock-baud-oversampling-and-resynchronization.md)
- [LPUART TX/RX Data Path and Status](../uart/lpuart-tx-rx-data-path-and-status.md)
- [LPUART Polling and Error Handling](../uart/lpuart-polling-and-error-handling.md)
- [LPUART FIFO, Interrupt and Ring Buffer](../uart/lpuart-fifo-interrupt-and-ring-buffer.md)
- [LPUART DMA Integration](../uart/lpuart-dma-integration-and-buffering.md)
- [UART Command and Line Parser](../uart/uart-command-and-line-parser.md)
- [FTM PWM Button Brightness Control Lab](../../../labs/s32k144/ftm-pwm-button-brightness-control.md)
- [FTM PWM Example](../../../examples/s32k144/ftm-pwm-button-brightness-control/)
- [ADC to PWM Potentiometer Brightness Control Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
- [ADC to PWM Potentiometer Brightness Control Example](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/)
- [eDMA Software-Triggered Memory Copy Lab](../../../labs/s32k144/edma-software-trigger-memory-copy.md)
- [eDMA Software-Triggered Memory Copy Example](../../../examples/s32k144/edma-software-trigger-memory-copy/)
- [GPIO Input and Output Polling Lab](../../../labs/s32k144/gpio-input-output-polling.md)
- [Clock and LPIT Polling RGB Mode Lab](../../../labs/s32k144/clock-lpit-polling-rgb-mode.md)
- [UART Command Board Control Lab](../../../labs/s32k144/uart-command-board-control.md)
- [UART Command Board Control Example](../../../examples/s32k144/uart-command-board-control/)
- [공식 자료 인덱스](../../../references/s32k144-register-document-index.md)
- [eDMA 자료 인덱스](../../../references/s32k144-edma-document-index.md)
- [FTM 자료 인덱스](../../../references/s32k144-ftm-document-index.md)
- [ADC 자료 인덱스](../../../references/s32k144-adc-document-index.md)
- [UART 자료 인덱스](../../../references/s32k144-uart-document-index.md)

## 추적 규칙

이 Reference의 기존 baseline 항목은 과제/실습 순서와 무관한
초기 기준선(`baseline-import`)으로 취급한다. 새 Peripheral이 실제 학습에 등장한
시점부터는 날짜와 source를 `Tracking origin`으로 기록한다.

1. `register-index.md`에서 기존 항목을 검색한다.
2. 기존 항목이면 새 자료가 추가로 확인한 내용만 보강한다.
3. 신규 항목이면 해당 Module 문서와 Index에 추가한다.
4. Raw literal을 사용했다면 `raw-value-catalog.md`에 연결한다.
5. 최신 RM/Header/실측과 충돌하면 `open-issues.md`에 Issue를 만든다.
6. 신규 항목의 `Tracking origin`에 추가 날짜와 출처를 기록한다.
7. 관련 Lab은 근거 그 자체가 아니라 Runtime evidence로 연결한다.
8. 의미가 바뀌는 수정은 `CHANGELOG.md`에 기록한다.

### Register 항목 최소 기록 단위

- Module과 현재 Register Block Symbol
- Register 정식 이름, Offset/주소, Width
- Access Type과 Reset Value
- Field bit 위치와 Encoding
- Raw Value Decode
- 설정 순서와 Enable/Clock 의존성
- 잘못 설정했을 때의 현상
- Debugger 확인 방법
- RM/Data Sheet/Errata/RTD Header 근거
- 미검증 항목과 관련 Issue

### 자료 적용 원칙

Register 구조·Field·Access는 최신 Reference Manual, 전기적 한계는 최신 Data Sheet,
Silicon 예외는 실제 Mask Set Errata, 현재 Symbol/API는 사용 중인 RTD Header를
기준으로 판단한다.

Cookbook과 기존 학습 코드는 예제와 관찰 근거로 사용하며,
공식 정의와 충돌할 경우 자동으로 우선하지 않는다.

### 하지 않는 것

- Raw hex만 기록하고 Field 의미를 생략하지 않는다.
- `W1C`, `RO`, `WORZ` 같은 Access Type을 일반 변수처럼 취급하지 않는다.
- Reserved bit를 근거 없이 변경하지 않는다.
- RTD Header 원문을 확인하지 못한 typedef/base macro를 추측하지 않는다.
- 특정 프로젝트의 Vector/Startup 관찰값을 S32K144 전체 규칙으로 일반화하지 않는다.
- Host parser test 성공을 S32K144 Target UART integration 성공으로 과승격하지 않는다.
- 미검증 UART IRQ/DMAMUX source를 추측하지 않는다.

## Coverage와 Verification은 다르다

`Detailed`는 설명이 자세하다는 뜻이지 검증이 끝났다는 뜻이 아니다.

```text
Coverage     → 설명의 깊이
Verification → 공식 문서/Header/Runtime/실측으로 확인한 정도
```

공식 문서 본문을 직접 대조하지 못한 항목은 자세히 설명되어 있어도
`document_checked: false`를 유지한다.

## 공개 저장소 원칙

- NXP 공식 PDF 원본을 저장소에 복사하지 않는다.
- 로컬 절대경로를 기록하지 않는다.
- 구 Cookbook/Draft RM 내용은 현재 기준 문서와 구분한다.
- 현재 프로젝트에서 관찰된 Vector 주소나 Startup 구현을 S32K144 전체의 필수 구조로 일반화하지 않는다.
- 미검증값은 `추가 확인 필요`, `OPEN`, `project-observed` 등으로 표시한다.
