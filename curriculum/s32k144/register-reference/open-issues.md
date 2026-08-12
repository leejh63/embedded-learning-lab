---
title: S32K144 Register Reference Open Issues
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
# S32K144 Register Reference Open Issues

Reference를 확정값으로 만들기 전에 해결해야 할 충돌, 프로젝트 전용 관찰과
이미 확인된 교정사항을 추적한다.

## 상태 정의

| 상태 | 의미 |
|---|---|
| `OPEN` | 추가 자료 확인 전에는 결론 금지 |
| `CORRECTION` | 기존 설명의 표현/기술 교정 |
| `PROJECT` | 특정 build/startup/linker에서만 관찰 |
| `CLOSED` | 근거 확보 후 결론 정리 |

## OPEN-001 — `SOSCCFG[RANGE]` at 8 MHz with SPLL

Cookbook baseline은 `SOSCCFG=0x24`, `RANGE=2`를 사용한다.
Data Sheet Rev.15와 후속 SPLL guideline의 경계 때문에 `0x34`가 correction candidate다.

```text
0x24 = 현재/legacy 사용값
0x34 = correction candidate
결론 = OPEN
```

종료 조건: Rev.14.2 RM, 현재 RTD Clock 설정, 실제 Mask Set/Errata 직접 확인.

## OPEN-002 — Current RTD Register Header exact definitions

다음 symbol/macro의 실제 typedef/base/access qualifier를 현재 설치 Header에서 직접 대조한다.

```text
IP_SCG
IP_PCC
IP_PORTC / IP_PORTD
IP_PTC / IP_PTD
IP_LPIT0
IP_WDOG
IP_DMA / IP_DMA_0 / DMA
DMAMUX instance symbol
__NVIC_PRIO_BITS
project-bundled CMSIS/device header
```

## OPEN-003 — Actual MCU Mask Set

실제 S32K144 Silicon Mask Set을 확인해 적용 Errata를 선택한다.

## OPEN-004 — `SIM_CHIPCTL` and startup retention sequence

Startup source의:

```text
CHIPCTL  = 0x40048004
DISRAMRE = 0x00300000
SRAML_RETEN / SRAMU_RETEN
```

을 현재 source + RM에서 재확인한다.

## OPEN-005 — LPIT current-Revision access semantics

다음을 Rev.14.2/current Header에서 재확인한다.

```text
MCR[M_CEN] initialization
MSR[TIF] W1C
ISR flag clear/read-after-write
```

관련:
- [LPIT Register Reference](lpit-registers.md)
- [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md)

## OPEN-006 — eDMA / DMAMUX current-Revision and RTD verification

Day 4 eDMA source에서 추가된 eDMA/DMAMUX 범위의 최신 RM/Header 검증.

확인:

```text
TCD layout/spacing
command register semantics
SADDR/SOFF/ATTR/NBYTES/SLAST
DADDR/DOFF/CITER/DLASTSGA/CSR/BITER
START/ACTIVE/DONE
Scatter-Gather/BWC
ES Error fields
DMAMUX SOURCE/TRIG/ENBL
Peripheral Request Source mapping
```

관련:
- [eDMA / DMAMUX Register Reference](edma-dmamux-registers.md)
- [eDMA Document Index](../../../references/s32k144-edma-document-index.md)

## OPEN-007 — FTM current-Revision, RTD mapping, and waveform verification

현재 Runtime evidence:

```text
Build PASS
Board functional PASS
IP_FTM0 usable
FTM0_CH1 / PTD16 PWM functional
```

Pending:

```text
Rev.14.2 field-by-field comparison
actual Mask Set/Errata
exact Header branch/member
Register snapshot
actual PWM waveform
advanced sync/fault/filter/quadrature runtime
```

관련:
- [FTM Core Registers](ftm-core-registers.md)
- [FTM PWM / Synchronization / Output Registers](ftm-pwm-sync-output-registers.md)
- [FTM Fault / Filter / Configuration Registers](ftm-fault-filter-config-registers.md)

## OPEN-009 — LPUART current-Revision, RTD mapping, IRQ/DMA and access-semantic verification

2026-08-12 Day 7 UART source에서 LPUART Register 범위를 Living Reference에 추가했다.

현재 확보된 Runtime evidence:

```text
S32K144_LPUART.h include → Build PASS
IP_LPUART1 → Build PASS
PCC_LPUART1_INDEX → Build PASS

PTC6 / ALT2 RX → Board functional PASS
PTC7 / ALT2 TX → Board functional PASS
9600 / 8-N-1 Polling → Board functional PASS

STAT.TDRE → code-used
STAT.RDRF → code-used
STAT.OR   → code-used
DATA Write/Read → code-used

1 / 0 / t / s / h command → Board functional PASS
```

현재 verified source가 직접 보존한 fallback:

```text
BAUD.OSR [28:24]
BAUD.SBR [12:0]
CTRL.TE bit19
CTRL.RE bit18
STAT.TDRE bit23
STAT.RDRF bit21
STAT.OR bit19
```

그러나 다음은 아직 확정하지 않는다.

```text
Rev.14.2 LPUART field-by-field direct comparison
BAUD/CTRL/STAT/DATA/FIFO/WATER numeric reset/current field layout
STAT mixed W1C + R/W safe-write rule
DATA exact access width / extended receive metadata
FIFO capability/enable encoding
RX/TX watermark exact condition
RXIDEN exact semantics

LPUART1 exact IRQ number
exact Handler symbol
current VTOR/vector registration method
RIE/TIE/TCIE and error IRQ current semantic

LPUART1 RX exact DMAMUX SOURCE
LPUART1 TX exact DMAMUX SOURCE
current DMAMUX/eDMA symbols
exact DMA IRQ/vector/handler
LPUART DATA DMA access width
RIDMAE EOP `0x000033FF`와 eDMA CITER/DONE/ERQ/DADDR 상호작용

Stage 13 line parser Target integration
actual Register snapshot
actual UART waveform/bit-time
```

현재 판정:

```text
One-character Polling code/build/board = verified Runtime evidence
FIFO/IRQ/Ring = concept/reference only
DMA = concept/candidate only
Stage 13 parser core = Host test evidence only
Target line-parser integration = pending
measurement/fault test = not performed in current scope
```

관련:
- [LPUART BAUD / CTRL Registers](lpuart-baud-control-registers.md)
- [LPUART STAT / DATA / FIFO / WATER Registers](lpuart-status-data-fifo-registers.md)
- [UART Document Index](../../../references/s32k144-uart-document-index.md)
- [UART Lab](../../../labs/s32k144/uart-command-board-control.md)
- [UART Example](../../../examples/s32k144/uart-command-board-control/)

## PROJECT-001 — RAM Vector Table and runtime IRQ48 installation

현재 LPIT IRQ example project에서 관찰된 RAM Vector Table 구조는
S32K144 전체가 강제하는 유일한 방식이 아니다.

`VTOR value` 같은 값은 project-observed로만 기록한다.

## CORRECTION-001 — DSB/ISB after vector entry write

RAM Vector entry 수정 뒤 DSB/ISB를 모든 Cortex-M4에서 필수인 universal rule로 쓰지 않는다.
해당 project의 보수적 synchronization 조치로 기록한다.

## CORRECTION-002 — Manual `handler_address | 1UL`

정상 함수 포인터/ABI/CMSIS가 제공하는 handler address 표현과 별개로,
특정 example의 수동 `|1UL`을 universal rule로 가르치지 않는다.

## CLOSED-001 — SPLLCFG MULT decode

```text
MULT raw 24 → actual factor = 24 + 16 = 40
```

## CLOSED-002 — DIVSLOW and Flash clock calculation

현재 RCCR 기준:

```text
SPLL 160 MHz
DIVCORE /2 → 80 MHz
DIVSLOW raw2 → /3
FLASH ≈ 26.67 MHz
```
