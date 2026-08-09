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
last_verified: 2026-08-09
---
# S32K144 Register Reference Open Issues

Reference를 확정값으로 만들기 전에 해결해야 할 충돌, 현재 프로젝트 전용 관찰과 이미 확인된 교정사항을 추적한다.

## 상태 정의

| 상태 | 의미 |
|---|---|
| `OPEN` | 추가 자료 확인 전에는 결론 금지 |
| `CORRECTION` | 기존 설명에서 표현 또는 기술 교정이 확인됨 |
| `PROJECT` | 특정 build/startup/linker에서만 관찰된 사실 |
| `CLOSED` | 근거가 확보되어 결론이 정리됨 |

## OPEN-001 — `SOSCCFG[RANGE]` at 8 MHz with SPLL

**현재 코드/Cookbook**

```c
IP_SCG->SOSCCFG = 0x00000024u;
```

```text
RANGE=2, HGO=0, EREFS=1
```

**충돌/경계**

- Cookbook은 8 MHz EVB에서 `RANGE=2`를 사용한다.
- Data Sheet Rev.15의 oscillator range 표에서는 8 MHz가 `RANGE=2`의 상한과 `RANGE=3`의 하한에 걸린다.
- Rev.13의 SPLL 관련 guideline에는 high-range 사용을 지시하는 내용이 있어 `0x34`가 correction candidate가 된다.

**현재 판정**

```text
0x24 = 현재 사용값
0x34 = correction candidate
결론 = OPEN
```

**종료 조건**

1. Rev.14.2 RM 해당 절 직접 확인
2. 현재 RTD Clock Configurator/Header의 RANGE 설정 확인
3. 실제 MCU Mask Set 확인
4. 해당 Mask Set Errata 확인
5. 필요 시 관련 Clock 코드와 Concept/Lab 문서 동시 수정

## OPEN-002 — Current RTD Register Header exact definitions

현재 프로젝트에서 다음 symbol을 사용하지만 exact macro/typedef/base expansion은 입력 자료에 포함되어 있지 않다.

```text
IP_SCG
IP_PCC
IP_PORTC / IP_PORTD
IP_PTC / IP_PTD
IP_LPIT0
IP_WDOG
IP_DMA / IP_DMA_0 / DMA
현재 DMAMUX peripheral instance symbol
__NVIC_PRIO_BITS
현재 project-bundled CMSIS/device header version
```

현재 설치된 RTD/CMSIS Header 원문을 확보해 Base Address, Type, Field Macro, Access Qualifier와 priority-bit 정의를 대조한다. 최신 Arm CMSIS 문서는 Core architecture 교차검증 근거로 사용하되, 그것을 현재 프로젝트에 포함된 Header 버전과 동일하다고 가정하지 않는다.

## OPEN-003 — Actual MCU Mask Set

Errata 선택을 위해 실제 S32K144 Silicon Mask Set 확인이 필요하다.

확인 후보:

- MCU package top marking
- SIM/SDID revision 관련 field
- Debugger device information

확인 전에는 특정 Mask Set Errata를 현재 보드에 적용된 사실로 쓰지 않는다.

## OPEN-004 — `SIM_CHIPCTL` and startup retention sequence

현재 Dictionary 원본은 `startup_cm4.s` 분석을 바탕으로 다음을 기록한다.

```text
CHIPCTL  = 0x40048004
DISRAMRE = 0x00300000
SRAML_RETEN / SRAMU_RETEN
```

그러나 전체 startup source와 현재 RTD Header가 기준 자료 세트에 포함되지 않았다. 실제 `ORR/BIC/STR` sequence, field encoding과 적용 시점을 원본 source + RM에서 재확인해야 한다.

## OPEN-005 — LPIT current-Revision access semantics

현재 Reference는 기존 RM/Cookbook을 바탕으로 다음을 설명한다.

- `MCR[M_CEN]=1` 후 peripheral clock 동기화 대기
- `MSR[TIF]`의 W1C clear semantic
- ISR에서 flag clear 이후 read-after-write를 사용하는 예

이 항목들은 학습상 유효한 기준선이지만 최신 Rev.14.2 RM에서 **Access Type, 적용 조건, 필요한 동기화 조건을 다시 직접 대조**해야 한다. 확인 전에는 기존 설명을 삭제하지 않되 최종 검증 완료로 표시하지 않는다.

종료 조건:

1. Rev.14.2 LPIT initialization/access section 직접 확인
2. 현재 RTD Header의 `MSR`, `MCR` access qualifier/field macro 확인
3. 필요 시 [LPIT Register Reference](lpit-registers.md), [LPIT Interrupt Lab](../../../labs/s32k144/lpit-interrupt.md), [Vector Debugging](../../../debugging/s32k144/lpit-interrupt-vector-table.md) 동시 수정

## OPEN-006 — eDMA / DMAMUX current-Revision and RTD verification

2026-08-08 Day 4 eDMA 자료에서 eDMA/DMAMUX Register와 Field를 처음 Living Reference에 등록했다.

현재 입력 자료는 다음을 기준으로 작성되어 있다.

```text
S32K1xx Series Cookbook AN5413 Rev.5
S32K144 Reference Manual Rev.1 Draft H, 2016-02
현재 프로젝트 RTD macro를 사용한 source code
```

그러나 Register Reference의 현재 정책은 S32K1xx RM Rev.14.2와 실제 설치 RTD Header 직접 대조를 요구한다.

따라서 다음 항목은 현재 `pending`이다.

```text
eDMA Channel 수와 TCD 32-byte 구조
TCD memory spacing / offset
Command Register WORZ와 field layout
SSRT/CDNE/CERR/CINT exact semantic
SADDR/SOFF/ATTR/NBYTES/SLAST
DADDR/DOFF/CITER/DLASTSGA/CSR/BITER
SMOD/DMOD Encoding와 alignment
CITER reload timing
START/ACTIVE/DONE access/status semantic
Scatter-Gather next TCD alignment/error
BWC exact Encoding와 적용 예외
ES Error field와 assertion condition
DMAMUX CHCFG SOURCE/TRIG/ENBL layout
Periodic Trigger 지원 Channel
실제 Peripheral Request Source mapping
```

현재 RTD Header 확인 대상:

```text
IP_DMA / IP_DMA_0 / DMA 중 실제 instance symbol
DMAMUX instance symbol
DMA register typedef
TCD struct/union layout
DMA_TCD_* field macro
DMAMUX field macro
```

Runtime 종료 조건:

1. GitHub 후보 코드로 Cookbook 문자열 전송 재현
2. `uint8_t[16]` 배열 복사 재현
3. CITER 감소, START/ACTIVE/DONE, ES/ERR를 Debugger에서 기록
4. 후속 Peripheral-trigger 실습에서 DMAMUX/ERQ 경로 확인

현재 제공 자료의 "동작 확인 완료" 기록은 삭제하지 않고 `Runtime=supplied` evidence로 유지한다.

관련 문서:

- [eDMA / DMAMUX Register Reference](edma-dmamux-registers.md)
- [eDMA Document Index](../../../references/s32k144-edma-document-index.md)

## OPEN-007 — FTM current-Revision, RTD mapping, and waveform verification

2026-08-09 Day 5 FTM/PWM 자료에서 FTM Register 범위를 Living Reference에 처음 등록했다.

현재 확보된 Runtime evidence:

```text
S32K144_FTM.h include → Build PASS
IP_FTM0 → Build PASS
FTM_MODE_WPDIS_MASK → Build PASS
FTM_SC_PWMEN1_MASK → Build PASS
FTM_SC_PS(...) / FTM_SC_CLKS(...) → Build PASS
IP_FTM0 + 0x14 → C1SC access → Board functional PASS
IP_FTM0 + 0x18 → C1V access → Board functional PASS
PTD16 / FTM0_CH1 PWM brightness control → Board functional PASS
```

그러나 다음은 아직 확정하지 않는다.

```text
Rev.14.2 FTM chapter field-by-field comparison
실제 MCU Mask Set과 해당 Errata
PCC_FTM0_INDEX vs PCC_FLEXTMR0_INDEX 중 실제 선택 branch
FTM_CSC_MSB_MASK / ELSB_MASK branch vs raw 0x28 fallback 중 실제 선택 branch
현재 Header의 exact Channel struct/member 이름
SC/CNT/MOD/C1SC/C1V/MODE Debugger snapshot
PTD16 PWM actual frequency
0/25/50/75/100% duty waveform
rise/fall time
Fault/Filter/Quadrature/Enhanced Synchronization runtime behavior
```

Source conflict도 별도로 유지한다.

```text
Cookbook의 CnSC=0x28 polarity comment와 RM EPWM encoding 차이
2016 Draft H의 FTMEN=0 write 관련 경고와 후속 RM/Cookbook 동작 설명의 불일치
QDCTRL의 instance별 지원 범위는 source analysis에 차이가 있으므로 Rev.14.2 직접 확인 전 FTM0 지원 여부를 확정하지 않음
```

현재 판정:

```text
Core PWM code/build/board evidence = available
Register readback / waveform measurement = pending
Advanced FTM features = reference-only, runtime pending
Current Revision closure = OPEN
```

관련 문서:

- [FTM Core Registers](ftm-core-registers.md)
- [FTM PWM / Synchronization / Output Registers](ftm-pwm-sync-output-registers.md)
- [FTM Fault / Filter / Configuration Registers](ftm-fault-filter-config-registers.md)
- [FTM PWM Lab](../../../labs/s32k144/ftm-pwm-button-brightness-control.md)
- [FTM PWM Example](../../../examples/s32k144/ftm-pwm-button-brightness-control/)
- [FTM Document Index](../../../references/s32k144-ftm-document-index.md)

## PROJECT-001 — RAM Vector Table and runtime IRQ48 installation

현재 LPIT IRQ 예제 프로젝트에서 관찰/분석된 구조:

```text
startup → RAM vector table 구성
VTOR → RAM vector base
Vector[64] → 초기 undefined_handler 관찰
runtime → LPIT0_Ch0_IRQHandler 설치
```

이것은 S32K144 하드웨어가 강제하는 유일한 방법이 아니다. 다른 project는 static vector, weak override, RTD IntCtrl 또는 RTOS vector management를 사용할 수 있다.

`VTOR value = 0x1FFF8800`과 같은 값도 architecture constant가 아니라 build 관찰값으로만 기록한다.

관련 사례: [LPIT Interrupt Vector Table Debugging](../../../debugging/s32k144/lpit-interrupt-vector-table.md)

## CORRECTION-001 — DSB/ISB after vector entry write

기존 설명은 RAM Vector Table 수정 뒤 `DSB/ISB`를 Cortex-M4의 필수 절차처럼 읽힐 수 있었다.

교정:

- DSB/ISB의 일반 barrier 의미는 유지한다.
- Arm CMSIS Cortex-M4 `NVIC_SetVector()`는 vector entry write 뒤 barrier를 필수 architectural sequence로 넣지 않는다.
- 해당 IRQ 예제 코드의 DSB/ISB는 보수적 project synchronization 조치로 기록한다.

## CORRECTION-002 — Manual `handler_address | 1UL`

Cortex-M exception vector는 올바른 Thumb-state handler address를 필요로 하지만, 정상적인 함수 포인터/ABI와 CMSIS API에서는 toolchain/API가 적절한 address 표현을 제공한다.

해당 IRQ 예제의 `| 1UL`은 defensive implementation으로 남길 수 있으나 universal rule로 가르치지 않는다.

## CLOSED-001 — SPLLCFG MULT decode

```text
MULT raw 24 → actual multiply factor = 24 + 16 = 40
```

Cookbook 일부 주석의 `4+24=40` 형태는 계산 설명 오기로 취급한다.

## CLOSED-002 — DIVSLOW and Flash clock calculation

현재 설정을 기준으로:

```text
SPLL 160 MHz
DIVCORE /2 → 80 MHz
DIVSLOW raw 2 → /3
FLASH ≈ 26.67 MHz
```

특정 Cookbook 주석의 20 MHz 설명을 현재 raw RCCR 설정의 계산값으로 사용하지 않는다.
