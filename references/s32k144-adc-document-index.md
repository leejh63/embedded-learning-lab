---
title: S32K144 ADC Document Index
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
last_verified: 2026-08-10
---

# S32K144 ADC Document Index

S32K144 ADC analog input, conversion control, trigger, calibration, DMA 연계,
ADC→PWM scaling과 현재 Potentiometer 실습에 사용한 자료의 역할과 검증 경계를 관리한다.

공식 PDF 원본은 저장소에 복사하지 않는다.
Register/Field의 정본은 현재 NXP S32K1xx Reference Manual과 사용 중인 RTD/device header,
전기적 한계는 최신 Data Sheet, silicon 예외는 실제 Mask Set Errata를 기준으로 재검증한다.

## 관련 저장소 문서

### Concept

- [ADC Hardware Fundamentals](../curriculum/s32k144/adc/adc-hardware-fundamentals.md)
- [ADC Trigger, Polling and Interrupt](../curriculum/s32k144/adc/adc-trigger-polling-and-interrupt.md)
- [ADC DMAMUX and eDMA Pipeline](../curriculum/s32k144/adc/adc-dmamux-edma-pipeline.md)
- [ADC to PWM Scaling and Moving Average](../curriculum/s32k144/adc/adc-pwm-scaling-and-moving-average.md)
- [ADC Verification and Troubleshooting](../curriculum/s32k144/adc/adc-verification-and-troubleshooting.md)

### Register Living Reference

- [ADC Core Conversion Registers](../curriculum/s32k144/register-reference/adc-core-conversion-registers.md)
- [ADC Control, Compare and Calibration Registers](../curriculum/s32k144/register-reference/adc-control-calibration-registers.md)
- [S32K144 Register Reference](../curriculum/s32k144/register-reference/README.md)
- [Register Master Index](../curriculum/s32k144/register-reference/register-index.md)
- [Register Open Issues](../curriculum/s32k144/register-reference/open-issues.md)

### Lab / Example

- [ADC to PWM Potentiometer Brightness Control Lab](../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
- [ADC to PWM Potentiometer Brightness Control Example](../examples/s32k144/adc-pwm-potentiometer-brightness-control/)

---

## 1. GitHub 정식화에 사용한 입력 자료

입력 ZIP의 학습 자료는 다음 역할로 사용했다.

| 입력 자료 | GitHub 반영 방식 |
|---|---|
| `01_ADC_Hardware_Fundamentals_v0.1.md` | Hardware concept 문서로 정식화 |
| `02A_ADC_SC1_CFG1_CFG2_Rn_Current_Code_v0.1.md` | ADC core register reference로 정식화 |
| `02B_ADC_SC2_SC3_Compare_Calibration_v0.1.md` | Control/calibration register reference로 정식화 |
| `03A_ADC_Trigger_Polling_Interrupt_v0.1.md` | Trigger/notification concept로 정식화 |
| `03B_ADC_DMAMUX_eDMA_Pipeline_v0.1.md` | ADC-DMA pipeline concept로 정식화 |
| `04A_ADC_PWM_Scaling_Moving_Average_v0.1.md` | Scaling/filter concept로 정식화 |
| `04B_ADC_PWM_Debug_Verification_Troubleshooting_v0.1.md` | Verification/troubleshooting concept로 정식화 |
| `current_adc_pwm_reference_code.txt` | 실제 동작 Example `main.c`로 내용 그대로 보존 |
| Master/Roadmap/Validation/Audit/Stage files | 독립 정본으로 올리지 않고 검증 경계와 이 Index에 흡수 |

내부 패키징·Stage 진행상태·Final Audit 문서는 학습 저장소의 장기 정본이 아니므로
그대로 복제하지 않는다.

---

## 2. 현재 개발 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| 기준 코드 SHA-256 | `679987b958b6b0fc7d1d0cebf839b8ebbc18b8ece2671aac066770f2e239eb31` |

---

## 3. 현재 공식 기준선과 Revision 경계

저장소의 현재 S32K144 기준선:

| 자료 | 식별 정보 | 역할 |
|---|---|---|
| S32K1xx MCU Family Reference Manual | Rev.14.2, 2026-02-10 | 현재 Register/동작 재검증 기준 |
| S32K1xx Data Sheet | Rev.15, 2026-03-05 | 전기적 조건과 ADC limits |
| S32K144EVB-Q100 Schematic | Rev.C1 | Board analog/PWM 연결 확인 |
| 현재 RTD/device header | R21-11 3.0.0 QLP06 project | 실제 `IP_*`, typedef, field macro 확인 |
| 실제 MCU Mask Set | 추가 확인 필요 | Errata와 DMAMUX mapping 결정 |

입력 상세 학습 문서에는 standalone S32K144 자료와 Rev.13 교차검수 section 번호가 섞여 있다.
따라서 상세 설명을 보존하되 Rev.14.2 본문과 자동으로 동일하다고 간주하지 않는다.

---

## 4. 자료 적용 우선순위

```text
실제 S32K144 Part / Mask Set
→ 최신 공식 Reference Manual
→ 최신 공식 Data Sheet
→ 해당 Mask Set Errata
→ 현재 RTD/device header 및 driver
→ EVB schematic / user manual
→ 공식 Application Note / Cookbook
→ 기존 학습 코드와 분석 자료
```

---

## 5. 현재 Board/Code에서 확인된 것

현재 기준 코드와 보드 기능 확인으로 확보된 evidence:

```text
S32K144_ADC.h include             → Build PASS
IP_ADC0                            → Build PASS
PCC_ADC0_INDEX                     → Build PASS
ADC_SC1_ADCH / COCO                → Build PASS
ADC_CFG1_MODE / ADIV               → Build PASS
ADC_CFG2_SMPLTS                    → Build PASS
ADC_SC2_ADTRG                      → Build PASS
ADC_SC3_CAL / AVGE / AVGS          → Build PASS

PTC14 / ADC0_SE12 POT input        → Board functional PASS
ADC raw 변화                       → Board functional PASS
ADC raw → PWM scaling              → Board functional PASS
FTM0_CH1 / PTD16 LED brightness    → Board functional PASS
```

이 evidence는 **정확도, 실제 전압, 실제 PWM 파형, 모든 Register field 정의의 최신 문서 검증**을 뜻하지 않는다.

---

## 6. Source / Revision Decision

### C-ADC-001 — Functional Calibration과 Accuracy Calibration 절차

현재 실제 동작 코드는:

```text
CAL=1
AVGE=1
AVGS=32
```

로 Startup Calibration을 수행하고 기능 동작이 확인됐다.

하지만 입력 자료의 Rev.13 최종 교차검수에서는 정확도 절차에 다음 사전 Clear가 포함된다.

```text
CLPS / CLP3 / CLP2 / CLP1 / CLP0 / CLPX / CLP9 = 0
```

현재 baseline에는 이 단계가 없다.

판정:

```text
Functional behavior = PASS
Accuracy procedure  = correction/recheck required
Absolute accuracy   = not verified
Baseline source     = preserve unchanged
```

### C-ADC-002 — `ADC_VREF_MV = 5000`과 실제 VREFH

코드의 5000 mV는 환산 상수다.
현재 실제 VREFH를 DMM으로 측정한 결과가 없으므로 `adc_mv_pot`을 실측 전압으로 확정하지 않는다.

### C-ADC-003 — ADC0 DMAMUX SOURCE mapping

정확한 `DMAMUX CHCFG[SOURCE]` 번호는 현재 문서에서 고정하지 않는다.

S32K144 ADC0 Conversion Complete DMA source는 silicon revision에 따라 mapping 값이 달라진
공식 지원 사례가 있으므로, 다음을 확인한 뒤 현재 보드 값을 확정한다.

```text
1. 실제 MCU Mask Set
2. 해당 Mask Set의 DMA Interrupt Mapping
3. 현재 RTD/device header 또는 generated configuration
4. 실제 DMAMUX Register readback
```

### C-ADC-004 — DMA Read와 COCO Clear

RM의 `Rn read → COCO clear` register side effect는 학습 근거로 유지한다.
그러나 eDMA bus read가 현재 ADC path에서 동일한 방식으로 상태를 정리하는지는
실제 ADC→DMA 실습과 Register snapshot 전까지 runtime-verified로 표시하지 않는다.

### C-ADC-005 — Rev.14.2 ADC 본문 전체 재대조

현재 공식 baseline은 Rev.14.2지만 입력 패키지만으로 모든 ADC field를
Rev.14.2 본문에서 다시 직접 대조한 것은 아니다.

판정:

```text
Coverage detailed
Document verification partial/pending
OPEN-008에서 추적
```

---

## 7. 현재 구현 범위와 확장 범위

### 실제 동작 baseline

```text
Software Trigger
+ One-shot
+ Polling
+ CPU Read
+ Integer ADC→PWM Scaling
```

### 아직 구현/검증하지 않은 확장

```text
8-sample Software Moving Average
ADC Interrupt
ADC DMA
Hardware Trigger
Hardware Trigger + DMA
DMA block acquisition + moving average
```

개념 문서가 존재해도 runtime PASS로 간주하지 않는다.

---

## 8. `results/`를 아직 만들지 않는 이유

현재 실제 측정 파일에 넣을 수 있는 다음 증거가 없다.

```text
Measured VREFH
Measured POT voltage
Measured ADC error
Oscilloscope PWM frequency
Oscilloscope duty
Rise/fall time
DMA timing
```

따라서 계산값과 예상값을 `results/`에 실측 결과처럼 저장하지 않는다.

---

## 9. 후속 검증 순서

```text
Actual MCU Mask Set
→ current RTD header exact mapping
→ VREFH / POT DMM measurement
→ ADC register snapshot
→ calibration correction candidate test
→ PWM oscilloscope measurement
→ software moving average
→ ADC interrupt
→ ADC + DMAMUX + eDMA
→ hardware trigger + DMA
```
