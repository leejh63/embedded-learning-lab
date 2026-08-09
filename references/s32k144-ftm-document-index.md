---
title: S32K144 FTM Document Index
document_type: reference
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
last_verified: 2026-08-09
---

# S32K144 FTM Document Index

S32K144 FTM counter, PWM, Input Capture, Output Compare, synchronization, output control, fault/filter 기능과 Day 5 PWM 실습에 사용한 자료의 역할, Revision 경계, source conflict와 검증 상태를 관리한다.

공식 PDF 원본은 저장소에 복사하지 않는다. Register와 Field의 정본은 최신 공식 Reference Manual과 현재 프로젝트의 RTD/device header를 기준으로 재검증한다.

## 관련 저장소 문서

### Concept

- [FTM Counter, Channel and PWM](../curriculum/s32k144/ftm/ftm-counter-channel-and-pwm.md)
- [FTM Input Capture, Output Compare and Events](../curriculum/s32k144/ftm/ftm-input-capture-output-compare-and-events.md)

### Register Living Reference

- [FTM Core Registers](../curriculum/s32k144/register-reference/ftm-core-registers.md)
- [FTM PWM, Synchronization and Output Registers](../curriculum/s32k144/register-reference/ftm-pwm-sync-output-registers.md)
- [FTM Fault, Filter and Configuration Registers](../curriculum/s32k144/register-reference/ftm-fault-filter-config-registers.md)
- [S32K144 Register Reference](../curriculum/s32k144/register-reference/README.md)
- [Register Master Index](../curriculum/s32k144/register-reference/register-index.md)
- [Register Reference Open Issues](../curriculum/s32k144/register-reference/open-issues.md)

### Lab / Example

- [FTM PWM Button Brightness Control Lab](../labs/s32k144/ftm-pwm-button-brightness-control.md)
- [FTM PWM Button Brightness Control Example](../examples/s32k144/ftm-pwm-button-brightness-control/)

## 1. 원본 학습 자료

GitHub 정식화의 직접 입력은 Day 5 FTM 학습 자료 세트다.

```text
day05_ftm_pwm_stage1_concepts_v0.1.md
day05_ftm_pwm_stage1_3_capture_compare_v0.1.md
day05_ftm_pwm_practice_v0.1.md
day05_ftm_pwm_main_verified_v1.0.c
s32k144_ftm_register_reference_stage3a_core_v0.1.md
s32k144_ftm_register_reference_stage3b_pwm_sync_output_v0.1.md
s32k144_ftm_register_reference_stage3c_fault_filter_config_v0.1.md
s32k144_ftm_source_revision_and_conflicts_v0.1.md
s32k144_ftm_stage4_rtd_mapping_precheck_v0.1.md
s32k144_ftm_stage4_build_board_verification_v0.1.md
```

후보 코드와 Build Probe는 최종 Example 정본으로 사용하지 않는다.

```text
day05_ftm_pwm_main_candidate_v0.1.c
day05_ftm_pwm_main_build_probe_v0.2.c
```

최종 Example은 실제 Build와 Board Run이 확인된 `day05_ftm_pwm_main_verified_v1.0.c`를 기준으로 한다.

## 2. 현재 문서 기준과 Revision 경계

현재 저장소의 S32K144 공식 문서 기준선은 다음과 같다.

| 자료 | 식별 정보 | 역할 |
|---|---|---|
| S32K1xx MCU Family Reference Manual | Rev.14.2, 2026-02-10 | 현재 Register/동작 재검증 기준 |
| S32K1xx Data Sheet | Rev.15, 2026-03-05 | 전기적 특성과 한계 |
| S32K1xx Series Cookbook | AN5413 Rev.5, 2020-12 | 예제 흐름과 legacy implementation 비교 |
| 현재 RTD/device header | R21-11 3.0.0 QLP06 프로젝트 | 현재 `IP_*`, typedef, field macro 확인 |
| S32K144EVB Schematic | Rev. C1 | Board 연결과 Pin 경로 확인 |

Day 5 입력 자료에는 서로 다른 Revision을 기준으로 작성된 분석이 혼재한다.

```text
초기 Core / PWM-Synchronization Register 분석
→ S32K144 RM Rev.1 Draft H, 2016-02 기반 내용 포함

Fault/Filter 및 conflict 재대조 자료
→ S32K1xx RM Rev.13, 2020-04 직접 대조

현재 Repository baseline
→ Rev.14.2
```

따라서 Rev.13에서 재확인한 내용을 유효한 직접 근거로 보존하되, Rev.14.2 본문과 문자 단위로 동일하다고 자동 가정하지 않는다.

관련 추적 Issue:

```text
OPEN-007 — FTM current-Revision, RTD mapping, and waveform verification
```

## 3. 자료 적용 우선순위

```text
실제 S32K144 Part / Mask Set
→ 최신 공식 Reference Manual
→ 최신 공식 Data Sheet
→ 해당 Mask Set Errata
→ 현재 RTD/device header와 공식 driver
→ EVB schematic / user manual
→ Cookbook
→ 기존 학습 코드
```

Cookbook 주석 또는 구 Draft 설명이 최신 공식 정의와 충돌하면 기존 내용을 삭제해서 흔적을 없애지 않고 이 문서에 conflict를 남긴다.

## 4. Source Conflict / Revision Decision

### C-FTM-001 — `CnSC = 0x28` PWM polarity

Cookbook Rev.5 주석은 `0x28`을 low-true pulse로 설명하지만, RM Rev.13의 EPWM Encoding에서는:

```text
MSB:MSA   = 10
ELSB:ELSA = 10
→ High-true edge-aligned PWM
```

으로 정의한다.

현재 Day 5 Board 동작도 다음 관계와 일치했다.

```text
C1V 감소
→ FTM logical HIGH time 감소
→ Active-Low Green LED의 LOW time 증가
→ LED 밝기 증가
```

현재 판정:

```text
RM definition adopted
Cookbook comment conflict retained
Oscilloscope polarity/duty measurement pending
```

### C-FTM-002 — Draft H의 `FTMEN=0` write 경고

2016 Draft H에는 `FTMEN=0` 상태의 특정 Register write를 제한하는 문구가 있으나, 같은 계열의 Functional Description과 이후 Rev.13은 `FTMEN=0` 상태에서의 MOD/CnV/CNTIN update timing을 구체적으로 설명한다.

현재 판정:

```text
Historical Draft inconsistency
Rev.13 behavior used as direct checked evidence
Rev.14.2 recheck pending
```

### C-FTM-003 — Generic `QDCTRL`과 S32K144 FTM instance 차이

Generic FTM chapter에 `QDCTRL`이 존재한다고 해서 모든 FTM instance가 Quadrature Decoder를 지원하는 것은 아니다.

Rev.13 chip-specific table 기준:

```text
FTM0 → QD No
FTM1 → QD Yes
FTM2 → QD Yes
FTM3 → QD No
```

Day 5는 FTM0를 사용하므로 Quadrature 기능에 의존하지 않는다.

현재 판정:

```text
RESOLVED for Day 5 scope
```

Quadrature 실습은 FTM1/FTM2 대상에서 별도 확인한다.

### C-FTM-004 — 초기 Register source baseline 차이

초기 Register 상세 문서는 Draft H 중심으로 작성되었고, 이후 Rev.13에서 핵심 항목을 재대조했다.

재대조 범위 예:

```text
EPWM High-true ELS encoding
FTMEN 의미
Write Buffer Update
Complementary Mode
Fault Pair Enable
Input Capture Filter
```

현재 GitHub 문서는 Draft H를 최종 기준으로 선언하지 않고, Rev.13 직접 확인 범위와 Rev.14.2 pending 범위를 분리한다.

### C-FTM-005 — 최신 공식 RM Rev.14.2 본문 대조

현재 저장소 기준선은 Rev.14.2이지만 Day 5 입력 자료만으로 모든 FTM Field를 Rev.14.2 본문에서 다시 대조한 것은 아니다.

현재 판정:

```text
OPEN — Rev.14.2 FTM chapter body comparison required
```

`Detailed` Coverage를 `document verified`와 동일한 의미로 사용하지 않는다.

## 5. 현재 RTD / Header Mapping에서 확인된 것

실제 Build에 성공한 Day 5 코드에서 다음 Header 이름과 instance symbol은 현재 프로젝트에서 유효했다.

```text
S32K144_GPIO.h
S32K144_PORT.h
S32K144_PCC.h
S32K144_SCG.h
S32K144_FTM.h
S32K144_WDOG.h

IP_WDOG
IP_SCG
IP_PCC
IP_PORTC
IP_PORTD
IP_PTC
IP_FTM0
```

또한 다음 FTM macro는 Build된 코드에서 사용되었다.

```text
FTM_MODE_WPDIS_MASK
FTM_SC_PWMEN1_MASK
FTM_SC_PS(...)
FTM_SC_CLKS(...)
```

Channel 1은 exact struct member 이름 대신 Register offset으로 접근했다.

```text
IP_FTM0 + 0x14 → C1SC
IP_FTM0 + 0x18 → C1V
```

이 접근은 실제 Board 동작까지 확인되었다.

## 6. 아직 exact mapping이 남은 항목

Compatibility wrapper가 Build되었다는 것과 어떤 branch가 선택되었는지는 구분한다.

### PCC FTM0 index

```c
#if defined(PCC_FTM0_INDEX)
#elif defined(PCC_FLEXTMR0_INDEX)
#endif
```

판정:

```text
Compatibility wrapper = build verified
Exact selected macro   = not observed
```

### Channel PWM field macro

```c
#if defined(FTM_CSC_MSB_MASK) && defined(FTM_CSC_ELSB_MASK)
#else
    0x00000028u
#endif
```

판정:

```text
C1SC setting corresponding to 0x28 = functionally verified
Exact selected preprocessor branch = not observed
```

현재 프로젝트의 preprocessed source 또는 실제 Header 원문으로 확인한다.

## 7. Day 5 Runtime 검증 상태

### 확인됨

```text
Compile / Link                   PASS
Flash / Run                      PASS
SW2 PTC12 input                  PASS
PTD16 ALT2 / FTM0_CH1 output     PASS
5-step PWM brightness behavior   PASS
FTM hardware continues PWM while CPU waits for button release
```

### 아직 기록되지 않음

```text
FTM SC/CNT/MOD/C1SC/C1V Register Snapshot
Oscilloscope/Logic Analyzer waveform
1.000 kHz frequency measurement
0/25/50/75/100% electrical duty measurement
Rise/Fall Time
Fault input behavior
Input Capture runtime
Output Compare runtime
Synchronization runtime
Quadrature runtime
```

따라서 `code-tested`와 `hardware-tested`는 해당 Lab/Example에서 사용할 수 있지만 `register-checked`, `measured`, `fault-tested`는 아직 올리지 않는다.

## 8. GitHub 분해 기준

### Concept로 분리한 범위

```text
FTM module / counter / channel architecture
Clock source / prescaler
CNT / CNTIN / MOD
Edge-aligned / center-aligned PWM
CnV와 Duty 관계
Pin MUX / Active-Low LED
Input Capture / Output Compare
CHF / CHIE / DMA event
Counter wrap-around와 event timing
```

### Register Living Reference로 분리한 범위

```text
SC / CNT / MOD / CnSC / CnV / CNTIN / STATUS / MODE
SYNC / OUTINIT / OUTMASK / COMBINE / DEADTIME / EXTTRIG / POL
FMS / FILTER / FLTCTRL / QDCTRL / CONF / FLTPOL
SYNCONF / INVCTRL / SWOCTRL / PWMLOAD / HCR
Raw values / revision conflict / open issue
```

Tracking origin:

```text
2026-08-09 / Day 5 FTM source
```

### Lab / Example로 분리한 범위

```text
FTM0_CH1
PTD16 Green LED
PTC12 SW2
1 kHz 설계값
5-step brightness control
Build/Run result
Debugger 확인 계획
검증 코드
```

## 9. 현재 생성하지 않은 문서

### Results

실제 Board 기능 동작은 확인했지만 파형, Register 캡처, 계측 수치가 아직 기록되지 않았다.

따라서 현재는 별도 FTM `results/` 문서를 만들지 않는다.

추후 최소 다음 값이 확보되면 분리한다.

```text
PWM frequency
Duty cycle
High/Low pulse width
Rise/Fall time
Register snapshot
```

### Debugging

Build preparation 과정에서 Header naming 불확실성을 다뤘지만, 최종 검증 코드는 정상 Build/Run되었고 재현 가능한 고장 현상과 root cause가 별도 사례로 남아 있지 않다.

따라서 현재는 FTM debugging 문서를 만들지 않는다.

실제 오류가 재현되고 원인/해결이 검증되면 `debugging/s32k144/`에 별도로 추가한다.

## 10. 후속 FTM 학습 연결

현재 Day 5는 PWM output을 중심으로 한다. 다음 확장은 기존 Concept와 Living Reference를 복제하지 않고 실제 Hardware event를 추가 검증하는 방향으로 진행한다.

```text
Input Capture
→ external edge
→ CnV captured timestamp
→ CHF
→ polling / interrupt / DMA

Output Compare
→ CNT == CnV
→ channel event/output action

FTM + eDMA
→ channel/overflow event
→ DMA request
→ DMAMUX/eDMA transfer

Motor-control PWM
→ complementary output
→ deadtime
→ synchronization
→ fault safe output
```

후속 실습에서 새 Register/Field가 등장하면 [Register Master Index](../curriculum/s32k144/register-reference/register-index.md)와 `OPEN-007`을 함께 갱신한다.
