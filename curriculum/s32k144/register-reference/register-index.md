---
title: S32K144 Register Master Index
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
last_verified: 2026-08-09
---
# S32K144 Register Master Index

이 Index는 **설명 깊이(Coverage)** 와 **검증 상태(Verification)** 를 분리해 추적한다. `Detailed`는 검증 완료를 뜻하지 않는다.

현재 Dictionary에서 이관한 모든 기존 항목의 `Tracking origin`은 `baseline-import`다. 과거 Day 실습 번호를 소급하여 최초 출처로 지정하지 않는다. 앞으로 새 항목이 추가될 때부터 날짜와 실제 출처를 기록한다.

## 상태 값

| 축 | 허용 값 | 의미 |
|---|---|---|
| Coverage | `Detailed`, `Partial` | 설명 깊이 |
| Document | `verified`, `partial`, `pending`, `n/a` | 공식 문서 직접 대조 상태 |
| Header | `verified`, `partial`, `pending`, `n/a` | 현재 RTD/CMSIS Header 직접 확인 상태 |
| Runtime | `observed`, `code-used`, `supplied`, `not-used`, `n/a` | 코드/Debugger/입력 자료에서의 관찰 상태 |
| Scope | `generic`, `core`, `device`, `project`, `mixed` | 설명이 적용되는 범위 |
| Tracking origin | `baseline-import` 또는 `YYYY-MM-DD / source` | Reference에 들어온 추적 시작점 |

Issue 칸에는 `OPEN-*`, `PROJECT-*`, `CORRECTION-*` ID만 기록한다. 단순 메모는 해당 문서나 Issue 본문으로 이동한다.

## SCG

| Item | Coverage | Document | Header | Runtime | Scope | Tracking origin | Issue |
|---|---|---|---|---|---|---|---|
| `SOSCDIV` | Detailed | pending | pending | code-used | device | baseline-import | - |
| `SOSCCFG` | Detailed | partial | pending | code-used | device | baseline-import | `OPEN-001` |
| `SOSCCSR` | Detailed | pending | pending | code-used | device | baseline-import | - |
| `SPLLDIV` | Detailed | pending | pending | code-used | device | baseline-import | - |
| `SPLLCFG` | Detailed | partial | pending | code-used | device | baseline-import | - |
| `SPLLCSR` | Detailed | pending | pending | code-used | device | baseline-import | - |
| `RCCR` | Detailed | partial | pending | code-used | device | baseline-import | - |
| `CSR` | Detailed | pending | pending | code-used | device | baseline-import | - |

## PCC / PORT / GPIO

| Item | Coverage | Document | Header | Runtime | Scope | Tracking origin | Issue |
|---|---|---|---|---|---|---|---|
| PCC PORTC/PORTD `CGC` | Detailed | partial | pending | code-used | device | baseline-import | `OPEN-002` |
| PCC LPIT `PCS/CGC` | Detailed | pending | pending | code-used | device | baseline-import | `OPEN-002` |
| `PORTC_PCR12` | Detailed | partial | pending | code-used | device | baseline-import | - |
| `PORTC_PCR13` | Detailed | partial | pending | code-used | device | baseline-import | - |
| `PORTD_PCR0/15/16` | Detailed | partial | pending | code-used | device | baseline-import | - |
| GPIO `PDDR` | Detailed | partial | pending | code-used | device | baseline-import | - |
| GPIO `PDIR` | Detailed | partial | pending | code-used | device | baseline-import | - |
| GPIO `PDOR` | Detailed | partial | pending | code-used | device | baseline-import | - |
| GPIO `PSOR/PCOR/PTOR` | Detailed | partial | pending | code-used | device | baseline-import | - |
| GPIO `PIDR` | Partial | pending | pending | not-used | device | baseline-import | - |

## WDOG

| Item | Coverage | Document | Header | Runtime | Scope | Tracking origin | Issue |
|---|---|---|---|---|---|---|---|
| `CNT` unlock/refresh commands | Detailed | partial | pending | code-used | device | baseline-import | `OPEN-002` |
| `TOVAL` | Detailed | partial | pending | code-used | device | baseline-import | - |
| `CS` | Detailed | partial | pending | code-used | device | baseline-import | `OPEN-002` |
| `WIN` | Partial | pending | pending | not-used | device | baseline-import | - |

## LPIT

| Item | Coverage | Document | Header | Runtime | Scope | Tracking origin | Issue |
|---|---|---|---|---|---|---|---|
| `MCR` | Detailed | partial | pending | code-used | device | baseline-import | `OPEN-005` |
| `MSR/TIF` | Detailed | pending | pending | code-used | device | baseline-import | `OPEN-005` |
| `MIER/TIE` | Detailed | partial | pending | code-used | device | baseline-import | - |
| `TVAL` | Detailed | partial | pending | code-used | device | baseline-import | - |
| `CVAL` | Detailed | partial | pending | supplied | device | baseline-import | - |
| `TCTRL` | Detailed | partial | pending | code-used | device | baseline-import | - |
| `SETTEN/CLRTEN` | Partial | pending | pending | not-used | device | baseline-import | - |

## eDMA / DMAMUX

| Item | Coverage | Document | Header | Runtime | Scope | Tracking origin | Issue |
|---|---|---|---|---|---|---|---|
| eDMA `CDNE/SSRT/CERR/CINT` command semantics | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| eDMA `ES/ERQ/INT/ERR/HRS` | Partial | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `SADDR/SOFF` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `ATTR.SMOD/SSIZE/DMOD/DSIZE` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `NBYTES` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `SLAST` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `DADDR/DOFF` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `CITER/BITER/ELINK` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `DLASTSGA` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `CSR.START/ACTIVE/DONE` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `CSR.DREQ/INTMAJOR/INTHALF` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| TCD `CSR.ESG/MAJORELINK/BWC` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |
| DMAMUX `CHCFG.SOURCE/TRIG/ENBL` | Detailed | pending | pending | supplied | device | 2026-08-08 / Day 4 eDMA source | `OPEN-006` |

## FTM

| Item | Coverage | Document | Header | Runtime | Scope | Tracking origin | Issue |
|---|---|---|---|---|---|---|---|
| `FTM_SC` (`PWMEN1/CPWMS/CLKS/PS`) | Detailed | partial | verified | code-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_SC` (`TOF/TOIE/RF/RIE/FLTPS`) | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_CNT` | Detailed | partial | partial | code-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_MOD` | Detailed | partial | partial | code-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_CnSC` (`MS/ELS`) | Detailed | partial | partial | code-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_CnSC` (`CHF/CHIE/DMA/TRIGMODE/ICRST`) | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_CnV` | Detailed | partial | partial | code-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_CNTIN` | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_STATUS` | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_MODE.WPDIS` | Detailed | partial | verified | code-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_MODE` other fields | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_SYNC/OUTINIT/OUTMASK/COMBINE/DEADTIME/EXTTRIG/POL` | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_SYNCONF/INVCTRL/SWOCTRL/PWMLOAD/HCR` | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_FMS/FILTER/FLTCTRL/CONF/FLTPOL` | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `FTM_QDCTRL` / instance-specific QD support | Detailed | partial | pending | not-used | device | 2026-08-09 / Day 5 FTM source | `OPEN-007` |
| `IP_FTM0` instance symbol | Partial | n/a | verified | code-used | project | 2026-08-09 / Day 5 verified code | `OPEN-007` |
| `C1SC @ +0x14`, `C1V @ +0x18` offset access | Detailed | partial | n/a | observed | device | 2026-08-09 / Day 5 verified code | `OPEN-007` |
| `FTM_MODE_WPDIS_MASK`, `FTM_SC_PWMEN1_MASK`, `FTM_SC_PS()`, `FTM_SC_CLKS()` | Partial | n/a | verified | code-used | project | 2026-08-09 / Day 5 verified code | `OPEN-007` |

## NVIC / SCB / Vector

| Item | Coverage | Document | Header | Runtime | Scope | Tracking origin | Issue |
|---|---|---|---|---|---|---|---|
| NVIC ISER/ICER | Detailed | verified | pending | code-used | core | baseline-import | `OPEN-002` |
| NVIC ISPR/ICPR | Detailed | verified | pending | code-used | core | baseline-import | `OPEN-002` |
| NVIC IABR | Detailed | verified | pending | not-used | core | baseline-import | `OPEN-002` |
| NVIC IPR structure | Detailed | verified | partial | code-used | mixed | baseline-import | `OPEN-002` |
| `IRQ48 → ISER[1].bit16` | Detailed | partial | n/a | code-used | mixed | baseline-import | - |
| `IRQ48 → Vector[64]` | Detailed | partial | n/a | code-used | mixed | baseline-import | - |
| `SCB.VTOR @ 0xE000ED08` | Detailed | verified | pending | observed | core | baseline-import | `OPEN-002` |
| VTOR runtime value | Detailed | n/a | n/a | observed | project | baseline-import | `PROJECT-001` |
| Runtime Vector[64] install | Detailed | n/a | n/a | code-used | project | baseline-import | `PROJECT-001` |
| `DSB/ISB` after install | Detailed | verified | n/a | code-used | project | baseline-import | `CORRECTION-001` |
| manual `| 1UL` | Detailed | verified | n/a | code-used | project | baseline-import | `CORRECTION-002` |

## SIM / Startup

| Item | Coverage | Document | Header | Runtime | Scope | Tracking origin | Issue |
|---|---|---|---|---|---|---|---|
| `SIM_CHIPCTL` | Partial | pending | pending | supplied | mixed | baseline-import | `OPEN-004` |
| `SRAML_RETEN/SRAMU_RETEN` | Partial | pending | pending | supplied | device | baseline-import | `OPEN-004` |
| `DISRAMRE=0x00300000` | Partial | n/a | n/a | supplied | project | baseline-import | `OPEN-004` |
| `.thumb/.thumb_func/.globl` | Detailed | partial | n/a | supplied | generic | baseline-import | - |

## General Concepts

| Concept | Coverage | Scope | Reference |
|---|---|---|---|
| MMIO / Base + Offset | Detailed | generic | [Fundamentals](register-access-fundamentals.md) |
| Bit / Field / Mask / Shift | Detailed | generic | [Fundamentals](register-access-fundamentals.md) |
| Encoding | Detailed | generic | [Fundamentals](register-access-fundamentals.md) |
| RW/RO/WO/WORZ/W1C | Detailed | generic | [Fundamentals](register-access-fundamentals.md), [Glossary](glossary.md) |
| RMW / `volatile` | Detailed | generic | [Fundamentals](register-access-fundamentals.md) |
| Interface vs Functional Clock | Detailed | mixed | [Fundamentals](register-access-fundamentals.md) |
| IRQ/Pending/Active/Priority | Detailed | mixed | [NVIC/SCB](nvic-scb-vector-table.md) |
| Vector/VTOR | Detailed | mixed | [NVIC/SCB](nvic-scb-vector-table.md) |
| eDMA/TCD/Minor/Major Loop | Detailed | device | [eDMA/DMAMUX](edma-dmamux-registers.md), [Glossary](glossary.md) |
| Address Modulo/Scatter-Gather/Channel Linking/BWC | Detailed | mixed | [eDMA/DMAMUX](edma-dmamux-registers.md), [Glossary](glossary.md) |
| DMAMUX Request Routing | Detailed | device | [eDMA/DMAMUX](edma-dmamux-registers.md) |
| FTM Counter/PWM/Input Capture/Output Compare | Detailed | mixed | [FTM Core](ftm-core-registers.md), [Concept](../ftm/ftm-counter-channel-and-pwm.md) |
| FTM Write Buffer/Synchronization/Loading Point/Deadtime | Detailed | mixed | [FTM PWM/Sync](ftm-pwm-sync-output-registers.md) |
| FTM Fault/Filter/Quadrature/Debug | Detailed | device | [FTM Fault/Filter](ftm-fault-filter-config-registers.md) |

## 향후 추가 대상

새 학습 범위에서 실제로 등장할 때 같은 구조로 추가한다.

```text
ADC
LPUART
LPSPI
FlexCAN
LPTMR
RTC
Flash/FTFC
RCM/Reset
```

사용하지 않은 Peripheral을 미리 수백 개 나열하지 않는다. 신규 항목은 **Reference에 처음 추가된 날짜/출처와 검증 근거**를 함께 기록한다. 관련 Lab이 있으면 별도 링크로 연결하지만 Lab 순서를 Reference의 버전 체계로 사용하지 않는다.

## Related Evidence Index

기존 baseline 항목의 `Tracking origin`은 변경하지 않고 새 실습/디버깅 자료를 **관련 증거**로 연결한다.

| Item | Related evidence |
|---|---|
| `LPIT.MSR` | [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md), [Example](../../../examples/s32k144/lpit-interrupt/) |
| `LPIT.MIER` | [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md) |
| `LPIT.TVAL/CVAL/TCTRL` | [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md) |
| `NVIC.ISER/ICPR/IPR` | [Interrupt Concept](../interrupts/interrupt-routing-nvic-and-vector-table.md), [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md) |
| `IRQ48 → Vector[64]` | [Interrupt Concept](../interrupts/interrupt-routing-nvic-and-vector-table.md) |
| `SCB.VTOR` | [Interrupt Concept](../interrupts/interrupt-routing-nvic-and-vector-table.md), [Vector Debugging](../../../debugging/s32k144/lpit-interrupt-vector-table.md) |
| Project RAM Vector install | [Vector Debugging](../../../debugging/s32k144/lpit-interrupt-vector-table.md), `PROJECT-001` |
| eDMA command/TCD/DMAMUX baseline | [eDMA Architecture](../edma/edma-architecture-tcd-and-transfer-flow.md), [Addressing/SG/BWC](../edma/edma-addressing-modulo-scatter-gather-and-bwc.md), [DMAMUX Concept](../edma/dmamux-and-peripheral-dma-requests.md), [Software-trigger Lab](../../../labs/s32k144/edma-software-trigger-memory-copy.md), [Example](../../../examples/s32k144/edma-software-trigger-memory-copy/), [eDMA Source Index](../../../references/s32k144-edma-document-index.md) |
| eDMA current RM/Header verification | [eDMA / DMAMUX Registers](edma-dmamux-registers.md), `OPEN-006` |
| FTM core PWM register use | [FTM Core Registers](ftm-core-registers.md), [PWM Lab](../../../labs/s32k144/ftm-pwm-button-brightness-control.md), [Example](../../../examples/s32k144/ftm-pwm-button-brightness-control/), `OPEN-007` |
| FTM advanced synchronization/output | [FTM PWM / Synchronization / Output Registers](ftm-pwm-sync-output-registers.md), `OPEN-007` |
| FTM fault/filter/quadrature | [FTM Fault / Filter / Configuration Registers](ftm-fault-filter-config-registers.md), `OPEN-007` |
