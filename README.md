# Embedded Learning Lab

S32K144를 중심으로 임베디드 시스템의 전기적 동작, MCU 내부 구조,
레지스터, RTD 드라이버, 애플리케이션 코드 및 실제 측정 결과를 연결하여
학습하고 기록하는 저장소입니다.

This repository contains register-level embedded learning notes, hardware
experiments, measurements, and debugging records centered on NXP S32K144 and
S32K344.

## 학습 목표

특정 MCU나 SDK의 사용법을 암기하는 데 그치지 않고 다음 계층을 연결하여
이해하는 것을 목표로 합니다.

```text
전기적 동작
    ↓
외부 회로와 보드
    ↓
MCU 내부 하드웨어
    ↓
레지스터 설정
    ↓
RTD 또는 SDK 드라이버
    ↓
애플리케이션 코드
    ↓
측정과 디버깅
```

## 기본 개발 환경

### S32K144

- MCU: NXP S32K144
- Board: S32K144EVB-Q100
- IDE: S32 Design Studio 3.6.6
- RTD: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
- 역할: 주요 학습 및 실습 대상

### S32K344

- MCU: NXP S32K344
- 역할: 보조 학습 및 구조 비교 대상
- IDE 및 RTD: 추가 확인 필요

S32K344는 S32K3 계열이므로 S32K144용 S32K1 RTD 설정과 API를 그대로
적용하지 않습니다.

상세 환경은 [ENVIRONMENT.md](ENVIRONMENT.md)를 참고합니다.

## 저장소 구조

| 경로 | 내용 |
|---|---|
| [`curriculum/`](curriculum/) | 일반 이론과 레지스터 분석 |
| [`labs/`](labs/) | 실습 절차와 검증 계획 |
| [`examples/`](examples/) | 직접 작성한 예제 코드 |
| [`results/`](results/) | 측정값, 파형 및 실험 결과 |
| [`debugging/`](debugging/) | 오류 분석과 해결 과정 |
| [`references/`](references/) | 공식 문서, Revision 및 Errata 기록 |
| [`assets/`](assets/) | 이미지, 파형 및 다이어그램 |
| [`templates/`](templates/) | 문서 유형별 작성 템플릿 |

## 현재 학습 문서

### GPIO

- 개념: [S32K144 GPIO Pin Control과 Register 구조](curriculum/s32k144/gpio/gpio-registers-and-pin-control.md)
- 실습: [GPIO Input and Output Polling Lab](labs/s32k144/gpio-input-output-polling.md)
- 코드: [GPIO Polling and Rising Edge Toggle](examples/s32k144/gpio-polling-edge-toggle/)
- 자료: [S32K144 GPIO Document Index](references/s32k144-gpio-document-index.md)

### Clock와 LPIT Polling

- Clock Source: [S32K144 Clock Sources and Oscillators](curriculum/s32k144/clock/clock-sources-and-oscillators.md)
- Clock Tree: [S32K144 SPLL, Clock Tree and Clock Domains](curriculum/s32k144/clock/spll-clock-tree-and-clock-domains.md)
- LPIT: [S32K144 LPIT Architecture, Registers and Modes](curriculum/s32k144/lpit/lpit-architecture-registers-and-modes.md)
- Polling: [Polling, Super Loop and Software Debounce](curriculum/s32k144/lpit/polling-super-loop-and-debounce.md)
- 실습: [Clock and LPIT Polling RGB Mode](labs/s32k144/clock-lpit-polling-rgb-mode.md)
- 코드: [Clock and LPIT Polling RGB Mode Example](examples/s32k144/clock-lpit-polling-rgb-mode/)
- 자료: [S32K144 Clock and LPIT Document Index](references/s32k144-clock-lpit-document-index.md)

### Interrupt와 LPIT IRQ

- 개념: [Interrupt Routing, NVIC and Vector Table](curriculum/s32k144/interrupts/interrupt-routing-nvic-and-vector-table.md)
- 실습: [LPIT Interrupt Lab](labs/s32k144/lpit-interrupt.md)
- 코드: [LPIT Interrupt Example](examples/s32k144/lpit-interrupt/)
- 디버깅: [LPIT Interrupt Vector Table Debugging](debugging/s32k144/lpit-interrupt-vector-table.md)
- 자료: [S32K144 Interrupt Document Index](references/s32k144-interrupt-document-index.md)

### eDMA

- 구조: [eDMA Architecture, TCD and Transfer Flow](curriculum/s32k144/edma/edma-architecture-tcd-and-transfer-flow.md)
- 주소/심화: [eDMA Addressing, Modulo, Scatter-Gather and BWC](curriculum/s32k144/edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- Peripheral 연결: [DMAMUX and Peripheral DMA Requests](curriculum/s32k144/edma/dmamux-and-peripheral-dma-requests.md)
- 실습: [eDMA Software-Triggered Memory Copy Lab](labs/s32k144/edma-software-trigger-memory-copy.md)
- 코드: [eDMA Software-Triggered Memory Copy Example](examples/s32k144/edma-software-trigger-memory-copy/)
- 레지스터: [eDMA / DMAMUX Register Reference](curriculum/s32k144/register-reference/edma-dmamux-registers.md)
- 자료: [S32K144 eDMA Document Index](references/s32k144-edma-document-index.md)

현재 eDMA 학습은 Software-triggered Memory-to-Memory를 중심으로 한다.
Peripheral-triggered DMA는 UART/ADC 학습에서 구조를 확장해 다루지만
실제 Peripheral Request Source와 DMA Runtime 검증은 별도 상태로 관리한다.

### FTM / PWM

- 기본 구조/PWM: [FTM Counter, Channel and PWM](curriculum/s32k144/ftm/ftm-counter-channel-and-pwm.md)
- Capture/Compare: [FTM Input Capture, Output Compare and Events](curriculum/s32k144/ftm/ftm-input-capture-output-compare-and-events.md)
- 실습: [FTM PWM Button Brightness Control Lab](labs/s32k144/ftm-pwm-button-brightness-control.md)
- 코드: [FTM PWM Button Brightness Control Example](examples/s32k144/ftm-pwm-button-brightness-control/)
- Core Register: [FTM Core Registers](curriculum/s32k144/register-reference/ftm-core-registers.md)
- PWM/Sync Register: [FTM PWM, Synchronization and Output Registers](curriculum/s32k144/register-reference/ftm-pwm-sync-output-registers.md)
- Fault/Filter Register: [FTM Fault, Filter and Configuration Registers](curriculum/s32k144/register-reference/ftm-fault-filter-config-registers.md)
- 자료: [S32K144 FTM Document Index](references/s32k144-ftm-document-index.md)

현재 Day 5 FTM 학습은 FTM0_CH1을 이용한 PTD16 PWM 출력과 SW2 기반
5단계 밝기 제어까지 Build/Board 동작을 확인했다. Register Snapshot과 실제
1 kHz/Duty 파형 계측, Input Capture/Output Compare/Fault/Synchronization
Runtime 검증은 후속 범위다.

### ADC / PWM

- Hardware: [ADC Hardware Fundamentals](curriculum/s32k144/adc/adc-hardware-fundamentals.md)
- Core Register: [ADC Core Conversion Registers](curriculum/s32k144/register-reference/adc-core-conversion-registers.md)
- Control/Calibration: [ADC Control, Compare and Calibration Registers](curriculum/s32k144/register-reference/adc-control-calibration-registers.md)
- Trigger/Interrupt: [ADC Trigger, Polling and Interrupt](curriculum/s32k144/adc/adc-trigger-polling-and-interrupt.md)
- DMA: [ADC DMAMUX and eDMA Pipeline](curriculum/s32k144/adc/adc-dmamux-edma-pipeline.md)
- Scaling/Filter: [ADC to PWM Scaling and Moving Average](curriculum/s32k144/adc/adc-pwm-scaling-and-moving-average.md)
- 실습: [ADC to PWM Potentiometer Brightness Control Lab](labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
- 코드: [ADC to PWM Potentiometer Brightness Control Example](examples/s32k144/adc-pwm-potentiometer-brightness-control/)
- 자료: [S32K144 ADC Document Index](references/s32k144-adc-document-index.md)

현재 ADC 학습은 PTC14 Potentiometer → ADC0 → FTM0_CH1 PWM → PTD16 LED
기능 동작까지 확인했다. 실제 VREFH와 PWM 파형, ADC 정확도,
Interrupt/DMA/Hardware Trigger는 후속 검증 범위다.

### UART / LPUART

- Frame/Signal: [UART Frame, Signal and Timing Fundamentals](curriculum/s32k144/uart/uart-frame-signal-and-timing.md)
- EVB 경로: [S32K144 EVB LPUART Routing and OpenSDA](curriculum/s32k144/uart/s32k144-evb-lpuart-routing-and-opensda.md)
- Clock/Baud: [LPUART Clock, Baud, Oversampling and Resynchronization](curriculum/s32k144/uart/lpuart-clock-baud-oversampling-and-resynchronization.md)
- TX/RX 내부: [LPUART TX/RX Data Path and Status Semantics](curriculum/s32k144/uart/lpuart-tx-rx-data-path-and-status.md)
- Polling: [LPUART Polling, Super-Loop Limits and Error-Aware Receive](curriculum/s32k144/uart/lpuart-polling-and-error-handling.md)
- FIFO/IRQ/Ring: [LPUART FIFO, Interrupt Service and Software Ring Buffers](curriculum/s32k144/uart/lpuart-fifo-interrupt-and-ring-buffer.md)
- DMA: [LPUART DMA Integration, Fixed-Block Transfer and Ping-Pong Buffering](curriculum/s32k144/uart/lpuart-dma-integration-and-buffering.md)
- Command/Parser: [UART Command Layer and Fixed-Buffer Line Parser](curriculum/s32k144/uart/uart-command-and-line-parser.md)
- BAUD/CTRL Register: [LPUART BAUD and CTRL Registers](curriculum/s32k144/register-reference/lpuart-baud-control-registers.md)
- STAT/DATA/FIFO/WATER Register: [LPUART STAT, DATA, FIFO and WATER Registers](curriculum/s32k144/register-reference/lpuart-status-data-fifo-registers.md)
- 실습: [UART One-Character Command Board Control Lab](labs/s32k144/uart-command-board-control.md)
- 코드: [UART One-Character Command Board Control Example](examples/s32k144/uart-command-board-control/)
- 자료: [S32K144 UART Document Index](references/s32k144-uart-document-index.md)

현재 Day 7 UART 기준 코드는 `LPUART1`, `PTC6 RX`, `PTC7 TX`,
9600 baud, 8-N-1, Blocking Polling으로 `1/0/t/s/h` Blue LED 제어까지
Build/Board 기능 동작을 확인했다.

FIFO/Interrupt/Ring Buffer와 UART DMA는 학습 설계 문서까지 정리했지만
Target Runtime 검증은 아직 수행하지 않았다. Stage 13 line parser core는
Host GCC test PASS 기록이 있으나 S32K144 Target integration은 미검증이다.
Oscilloscope/Logic Analyzer 측정과 Hardware Debugging은 이번 Day 7
GitHub 반영 범위에서 제외했다.

### S32K144 Register Reference

실습과 독립적으로 누적 관리하는 Register/Field/Raw Value 기준선입니다.

- [Register Reference 시작](curriculum/s32k144/register-reference/README.md)
- [Register Master Index](curriculum/s32k144/register-reference/register-index.md)
- [Open Issues](curriculum/s32k144/register-reference/open-issues.md)
- [Register Document Index](references/s32k144-register-document-index.md)

기존 항목은 `baseline-import`로 관리하며, 새 학습에서 기존 항목이 재사용되어도
최초 추적점을 과거 Day/과제 번호로 소급 변경하지 않습니다.

## 주요 학습 범위

- 전기·전자 기초와 회로 분석
- MCU Boot, Reset, Clock 및 Memory
- GPIO, Interrupt, Timer, PWM, ADC, UART, SPI 및 CAN
- Polling, Interrupt 및 DMA
- Bare-metal과 FreeRTOS
- Watchdog, 오류 복구 및 Fail-Safe
- S32K144와 S32K344 비교
- 멀티미터, 오실로스코프 및 로직 애널라이저 활용

## 문서 작성 원칙

- RTD 또는 SDK 함수만 나열하지 않습니다.
- 레지스터와 실제 하드웨어 동작을 연결합니다.
- 계산 가능한 값은 계산 과정과 단위를 기록합니다.
- 예상 결과와 실제 측정 결과를 구분합니다.
- 확인되지 않은 값은 추측하지 않습니다.
- 공식 문서의 이름과 Revision을 기록합니다.
- 로컬 절대경로 대신 GitHub 상대경로를 사용합니다.
- 비공개 자료와 저작권이 불명확한 자료는 포함하지 않습니다.

## 문서 검증 상태

| 상태 | 의미 |
|---|---|
| `draft` | 작성 중 |
| `document-checked` | 공식 문서와 대조 |
| `code-tested` | 코드 실행 확인 |
| `register-checked` | 디버거로 레지스터 확인 |
| `hardware-tested` | 실제 보드 동작 확인 |
| `measured` | 전압, 파형 또는 시간 측정 |
| `fault-tested` | 오류 조건 재현 |
| `cross-checked` | 다른 MCU 또는 드라이버와 비교 |

코드가 빌드되거나 실행된 것만으로 모든 검증이 완료된 것으로 표현하지 않습니다.

## 시작 문서

- [개발 환경](ENVIRONMENT.md)
- [학습 로드맵](ROADMAP.md)
- [개념 문서 템플릿](templates/concept-template.md)
- [실습 문서 템플릿](templates/lab-template.md)
- [Register Entry 템플릿](templates/register-entry-template.md)
- [측정 결과 템플릿](templates/result-template.md)
- [디버깅 기록 템플릿](templates/debugging-template.md)

## 주의사항

이 저장소는 개인 학습 과정에 따라 지속적으로 갱신됩니다. 실제 제품 또는
안전 관련 시스템에 적용하기 전에는 최신 공식 Reference Manual, Data Sheet,
Errata 및 사용 중인 RTD 문서를 다시 확인해야 합니다.
