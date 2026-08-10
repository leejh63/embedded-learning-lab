# Curriculum

여러 MCU와 프로젝트에 재사용할 수 있는 임베디드 시스템의 일반 이론,
하드웨어 구조 및 레지스터 분석 문서를 관리합니다.

특정 보드의 실습 절차는 [`labs/`](../labs/), 실제 측정 결과는
[`results/`](../results/), 오류 해결 과정은 [`debugging/`](../debugging/)에서
관리합니다.

## 문서 목록

### S32K144

- GPIO
  - [GPIO Pin Control과 Register 구조](s32k144/gpio/gpio-registers-and-pin-control.md)
- Clock
  - [Clock Sources and Oscillators](s32k144/clock/clock-sources-and-oscillators.md)
  - [SPLL, Clock Tree and Clock Domains](s32k144/clock/spll-clock-tree-and-clock-domains.md)
- LPIT
  - [LPIT Architecture, Registers and Modes](s32k144/lpit/lpit-architecture-registers-and-modes.md)
  - [Polling, Super Loop and Software Debounce](s32k144/lpit/polling-super-loop-and-debounce.md)
- Interrupt
  - [Interrupt Routing, NVIC and Vector Table](s32k144/interrupts/interrupt-routing-nvic-and-vector-table.md)
- eDMA
  - [eDMA Architecture, TCD and Transfer Flow](s32k144/edma/edma-architecture-tcd-and-transfer-flow.md)
  - [eDMA Addressing, Modulo, Scatter-Gather and BWC](s32k144/edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
  - [DMAMUX and Peripheral DMA Requests](s32k144/edma/dmamux-and-peripheral-dma-requests.md)
- FTM
  - [FTM Counter, Channel and PWM](s32k144/ftm/ftm-counter-channel-and-pwm.md)
  - [FTM Input Capture, Output Compare and Events](s32k144/ftm/ftm-input-capture-output-compare-and-events.md)
- ADC
  - [ADC Hardware Fundamentals](s32k144/adc/adc-hardware-fundamentals.md)
  - [ADC Trigger, Polling and Interrupt](s32k144/adc/adc-trigger-polling-and-interrupt.md)
  - [ADC DMAMUX and eDMA Pipeline](s32k144/adc/adc-dmamux-edma-pipeline.md)
  - [ADC to PWM Scaling and Moving Average](s32k144/adc/adc-pwm-scaling-and-moving-average.md)
  - [ADC Verification and Troubleshooting](s32k144/adc/adc-verification-and-troubleshooting.md)
- Register Reference
  - [S32K144 Register Reference](s32k144/register-reference/README.md)
  - [Register Master Index](s32k144/register-reference/register-index.md)
  - [eDMA / DMAMUX Register Reference](s32k144/register-reference/edma-dmamux-registers.md)
  - [FTM Core Registers](s32k144/register-reference/ftm-core-registers.md)
  - [FTM PWM / Synchronization / Output Registers](s32k144/register-reference/ftm-pwm-sync-output-registers.md)
  - [FTM Fault / Filter / Configuration Registers](s32k144/register-reference/ftm-fault-filter-config-registers.md)
  - [ADC Core Conversion Registers](s32k144/register-reference/adc-core-conversion-registers.md)
  - [ADC Control, Compare and Calibration Registers](s32k144/register-reference/adc-control-calibration-registers.md)

주제가 실제로 추가될 때 필요한 하위 디렉터리를 생성합니다.
