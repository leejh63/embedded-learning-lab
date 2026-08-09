---
title: S32K144 FTM Fault, Filter and Configuration Registers
document_type: register-reference
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
scope: device
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-09
---
# FTM Fault / Filter / Configuration Register Reference


이 문서는 FTM Fault 보호, Input Filter, Quadrature Decoder, Debug Mode, Reload Frequency와 Global Time Base 관련 Register를 정리한다. 이 범위는 Day 5 LED PWM에서 대부분 직접 사용하지 않았으며, 후속 Motor/Input Capture/Encoder 실습을 위한 Reference다.

현재 검증 경계:

```text
Rev.13-based source analysis = available in the supplied study material
Rev.14.2 metadata = repository baseline
Rev.14.2 FTM chapter direct comparison = pending
Fault/filter/quadrature runtime tests = pending
S32K144 FTM0 quadrature support = do not assume; FTM1/FTM2 are the planned QD targets from supplied chip-specific analysis
```

관련 문서:

- [FTM Core Registers](ftm-core-registers.md)
- [FTM PWM / Synchronization / Output Registers](ftm-pwm-sync-output-registers.md)
- [FTM Input Capture, Output Compare and Events](../ftm/ftm-input-capture-output-compare-and-events.md)
- [Register Reference Open Issues](open-issues.md) — `OPEN-007`
- [FTM Document Index](../../../references/s32k144-ftm-document-index.md)

## 핵심 질문

1. FTM에 Fault 입력이 들어오면 PWM 출력은 어떻게 안전 상태로 이동하는가?
2. `FAULTF`, `FAULTIN`, `FAULTFn`은 무엇이 다른가?
3. Fault Flag는 왜 단순 `write 0`만으로 항상 지워지지 않는가?
4. `WPEN`과 `MODE.WPDIS`는 왜 서로 반대 의미인가?
5. Input Capture Filter는 Noise를 어떻게 제거하는가?
6. Filter를 강하게 하면 왜 Capture Latency가 커지는가?
7. `CHnFVAL`, `FFVAL`, `FLTPS`는 각각 어디에 적용되는가?
8. `FSTATE=0`의 Safe Value와 `FSTATE=1`의 High-Z는 어떤 차이인가?
9. `FLTPOL`과 `POL`은 서로 무엇이 다른가?
10. Quadrature Decoder가 Encoder의 A/B 신호로 방향과 위치를 어떻게 계산하는가?
11. Day 5의 FTM0에 QDCTRL 기능을 바로 적용하지 않는 이유는 무엇인가?
12. Breakpoint를 걸었을 때 PWM LED가 특정 상태로 멈추는 이유는 무엇인가?
13. `BDMMODE`는 Debug 중 Counter/Output에 어떤 영향을 주는가?
14. `LDFQ`는 Reload Opportunity와 Reload Point를 어떻게 구분하는가?
15. Global Time Base는 여러 FTM을 어떻게 맞추는가?

---

## 1. 문서 기준 변경 — 매우 중요

초기 Core/PWM-Synchronization source에는 2016 Draft H 기반 분석이 포함되어 있다.

Fault/Filter source에서는 직접 확인 가능한 더 최신 정본 계열 문서인:

```text
S32K1xx Series Reference Manual
Rev.13
04/2020
```

을 우선한다.

현재 NXP 제품 페이지에는 더 최신:

```text
S32K1XXRM
Rev.14.2
2026-02-10
```

가 게시되어 있다.

그러나 현재 확보된 학습 자료 세트에는 Rev.14.2 본문 전체가 포함되어 있지 않으므로
이번 문서의 **Field-Level 설명은 Rev.13을 직접 대조한 결과**를 사용한다.

따라서 현재 Reference 검증을 닫기 위한 조건:

```text
Rev.14.2 본문 확보
→ S32K144 Part-specific FTM 항목 대조
→ 현재 Mask Set Errata 대조
→ 현재 RTD Header 대조
→ 실제 Board 측정
```

이다.

---

## 2. 이 문서 Register Map

| Offset | Register | 역할 | Reset |
|---:|---|---|---:|
| `0x74` | `FTM_FMS` | Fault Flag / Fault Input Status / Write Protection | `0x00000000` |
| `0x78` | `FTM_FILTER` | CH0~CH3 Input Capture Filter 값 | `0x00000000` |
| `0x7C` | `FTM_FLTCTRL` | Fault Input Enable / Filter / Fault Output State | `0x00000000` |
| `0x80` | `FTM_QDCTRL` | Quadrature Decoder Control/Status | `0x00000000` |
| `0x84` | `FTM_CONF` | Reload Frequency / Debug / Global Time Base | `0x00000000` |
| `0x88` | `FTM_FLTPOL` | Fault Input Polarity | `0x00000000` |

### S32K144 Instance별 중요 차이

제공된 chip-specific source analysis는 FTM Instance별 기능 차이를 다음과 같이 정리하고 있다. 이 표의 Quadrature Decoder 지원 여부는 현재 Rev.14.2 본문과 실제 device header 직접 대조가 끝나기 전까지 `partial` evidence로 취급한다.

| Instance | Channels | Fault Inputs | Quadrature Decoder — source analysis |
|---|---:|---:|---|
| `FTM0` | 8 | 4 | No |
| `FTM1` | 8 | 4 | Yes |
| `FTM2` | 8 | 4 | Yes |
| `FTM3` | 8 | 4 | No |

따라서 현재 Day 5의 `FTM0_CH1 PWM` 문맥에서는 `FTM0_QDCTRL`에 의존하는 설계를 추가하지 않는다. 실제 QD 실습에 들어가기 전에 대상 Instance의 Rev.14.2 지원 여부와 Pin MUX를 다시 확인한다.

---

## 3. Fault Control 전체 구조부터 이해

FTM Fault는 단순한 "Error Flag"가 아니다.

Fault 조건이 들어오면 Hardware가 CPU 명령을 기다리지 않고
PWM Output을 Safe State로 보낼 수 있는 **출력 보호 경로**다.

개념:

```text
External Fault Pin / Internal Fault Source
                │
                ▼
             FLTPOL
         Active High / Low
                │
                ▼
          Synchronizer
                │
                ▼
        Optional Fault Filter
       FLTPS + FFVAL + FFLTRnEN
                │
                ▼
            FAULTnEN
                │
                ▼
          Fault Detection
        ├─ FAULTFn = 1
        ├─ FAULTF  = OR
        └─ FAULTIN = current OR
                │
                ▼
            MODE.FAULTM
                │
                ▼
        COMBINE.FAULTENm
                │
                ▼
           Output Pair
        CH(n), CH(n+1)
                │
          ┌─────┴─────┐
          ▼           ▼
     FSTATE = 0    FSTATE = 1
     Safe Value      High-Z
      via POL       Tri-state
```

이 구조의 핵심:

> Fault를 "감지하는 것"과 "어떤 Channel 출력에 Fault를 적용하는 것"은 별도 Enable 경로다.

---

## 4. Fault Control이 실제 출력에 적용되려면

대표적으로 다음 조건들이 연결된다.

```text
Fault Input 자체 Enable
→ FLTCTRL.FAULTnEN = 1
```

```text
Global Fault Control Mode
→ MODE.FAULTM != 00
```

```text
해당 Channel Pair Fault 적용
→ COMBINE.FAULTENm = 1
```

그리고 실제 Fault가 감지되어야 한다.

즉:

```text
FAULT0EN = 1
```

만 설정한다고 모든 PWM Channel이 자동 Safe State로 가는 것은 아니다.

---

## 5. Channel Pair와 Fault

FTM은 출력 보호를 Pair 기준으로 적용할 수 있다.

```text
Pair 0 → CH0 / CH1
Pair 1 → CH2 / CH3
Pair 2 → CH4 / CH5
Pair 3 → CH6 / CH7
```

예:

```text
COMBINE.FAULTEN0 = 1
```

이면 Fault Control이 Pair 0에 적용될 수 있다.

현재 Day 5 Green LED:

```text
CH1
→ Pair 0
```

이다.

하지만 현재 실습은 Fault 실습이 아니므로:

```text
FAULTEN0 = 0
FAULTM   = 00
```

이다.

---

## 6. `FTM_FMS` — Fault Mode Status

Offset:

```text
0x74
```

Reset:

```text
0x00000000
```

전체 Field:

```text
31:8 Reserved

7 FAULTF
6 WPEN
5 FAULTIN
4 Reserved
3 FAULTF3
2 FAULTF2
1 FAULTF1
0 FAULTF0
```

---

## 7. `FMS.FAULTF[7]`

**Fault Detection Flag**

개별:

```text
FAULTF0
FAULTF1
FAULTF2
FAULTF3
```

의 Logic OR 성격이다.

```text
FAULTF =
FAULTF0 OR FAULTF1 OR FAULTF2 OR FAULTF3
```

Encoding:

```text
0 → 감지된 Fault 없음
1 → 하나 이상의 Fault가 감지됨
```

---

## 8. `FAULTF`는 현재 입력 레벨 자체가 아니다

구분:

```text
FAULTIN
→ 현재 Enabled Fault Input들의 상태 OR
```

```text
FAULTF
→ Fault Event가 발생했다는 Flag
```

예:

```text
Fault Input 발생
    ↓
FAULTIN = 1
FAULTF  = 1
```

잠시 후 실제 Fault Pin이 정상으로 돌아와:

```text
FAULTIN = 0
```

이 되어도 Manual Clear Mode에서는:

```text
FAULTF = 1
```

이 남아 있을 수 있다.

따라서:

> `FAULTIN`은 "지금 Fault 조건이 살아 있는가?"에 가깝고,  
> `FAULTF`는 "Fault Event가 검출되었는가?"를 기억하는 Flag다.

---

## 9. `FAULTF` Clear Sequence

FTM Fault Flag는 단순 W1C가 아니다.

Clear 절차:

```text
1. FAULTF = 1인 상태에서 FMS Read
2. 실제 Enabled Fault Input이 정상 상태인지 확인
3. FAULTF에 0 Write
```

조건:

```text
Fault 조건이 아직 존재하면
→ Clear되지 않음
```

Read와 Write 사이에 새로운 Fault가 들어오면:

```text
Clear Sequence Reset
→ FAULTF 유지
```

이유:

> 이전 Fault를 Clear하는 과정에서 새 Fault Event를 잃지 않도록 하기 위해서다.

---

## 10. `FMS.WPEN[6]`

**Write Protection Enable**

```text
0 → Write Protection Disabled
1 → Write Protection Enabled
```

주의:

`MODE.WPDIS`와 반대 의미다.

```text
WPEN = NOT WPDIS
```

관계:

```text
FMS.WPEN = 0
MODE.WPDIS = 1
→ Write 가능
```

```text
FMS.WPEN = 1
MODE.WPDIS = 0
→ Write-Protected Field 변경 불가
```

---

## 11. Write Protection 활성화

RM 정의:

```text
WPEN에 1 Write
→ Write Protection Enable
→ MODE.WPDIS가 0 상태
```

단:

```text
WPEN에 0 Write
```

만으로 Protection이 해제되지 않는다.

---

## 12. Write Protection 해제

특수 Sequence:

```text
1. WPEN이 1인 상태를 Read
2. MODE.WPDIS에 1 Write
```

하면 Protection이 해제된다.

즉 단순 R/W Variable이 아니다.

Day 5 fresh reset에서는:

```text
WPEN = 0
WPDIS = 1
```

이 기본이다.

---

## 13. `FMS.FAULTIN[5]`

**Fault Inputs Status**

Enabled Fault Input들을 Filter 이후 Logic으로 OR한 현재 상태.

```text
0 → Enabled Fault Input들의 OR = 0
1 → 하나 이상의 Enabled Fault Input이 Active
```

Fault Control이 Enable된 상황에서 의미 있게 사용한다.

---

## 14. `FAULTF3:FAULTF0[3:0]`

개별 Fault Detection Flag.

각 `FAULTFn`:

```text
Fault Control Enabled
+
해당 FAULTn Input Enabled
+
Fault Condition 감지
↓
Hardware Set = 1
```

Clear:

```text
FMS Read while FAULTFn=1
→ 해당 실제 Fault Input 비활성 상태
→ FAULTFn에 0 Write
```

`FAULTF`를 성공적으로 Clear하면 개별 Flag도 연계 Clear될 수 있다.

---

## 15. `FTM_FILTER` — Input Capture Filter Control

Offset:

```text
0x78
```

Reset:

```text
0x00000000
```

전체 Field:

```text
31:16 Reserved

15:12 CH3FVAL
11:8  CH2FVAL
 7:4  CH1FVAL
 3:0  CH0FVAL
```

---

## 16. Filter 지원 Channel

S32K1xx FTM Channel Input Filter는:

```text
CH0
CH1
CH2
CH3
```

만 지원한다.

```text
CH4
CH5
CH6
CH7
→ Channel Input Filter 없음
```

중요:

Cookbook Input Capture는:

```text
FTM0_CH6 / PTE8
```

을 사용한다.

따라서 Cookbook의 CH6 Input Capture를 그대로 쓰면
**FTM_FILTER로 Input Filter를 적용할 수 없다.**

---

## 17. `CH3FVAL[15:12]`

Channel 3 Input Filter Value.

```text
0 → Filter Disabled
1~15 → Filter Stability Requirement 증가
```

---

## 18. `CH2FVAL[11:8]`

Channel 2 Input Filter Value.

동작은 CH3FVAL과 동일.

---

## 19. `CH1FVAL[7:4]`

Channel 1 Input Filter Value.

현재 Day 5에서는 CH1을:

```text
PWM Output
```

으로 사용하므로 Input Filter를 사용하지 않는다.

향후 FTM1/2 Quadrature Decoder에서는 이 Field가:

```text
Phase B Filter Value
```

로 재사용된다.

---

## 20. `CH0FVAL[3:0]`

Channel 0 Input Filter Value.

향후 Quadrature Decoder에서는:

```text
Phase A Filter Value
```

로 재사용된다.

---

## 21. FILTER Register Write 주의

RM은 `FILTER` Write가 즉시 효과를 가지므로:

```text
CH0~CH3이 Input Mode로 동작 중일 때
FILTER 값을 변경하지 말 것
```

을 요구한다.

이유:

```text
Filter 조건이 입력 검출 중간에 변경
→ 정상 Edge를 놓칠 수 있음
```

안전한 방법:

```text
Input Channel Disable/Mode 변경
↓
FILTER 설정
↓
Channel Input Mode 설정
↓
Input 시작
```

---

## 22. Channel Input Filter Hardware

단순화:

```text
Physical Channel Input
       │
       ▼
Synchronizer
       │
       ▼
FTM Filter Clock Sampling
       │
       ▼
Filter Counter
       │
       ├─ 너무 짧은 상태 변화 → Counter Reset → Glitch Reject
       │
       └─ 충분히 오래 유지   → Valid Edge
                                  │
                                  ▼
                              Edge Detector
                                  │
                                  ▼
                          Capture / CHF / CnV
```

---

## 23. Filter Clock과 `SC.FLTPS`

Core Register Reference의:

```text
FTM_SC.FLTPS[3:0]
```

는 Filter Clock Prescaler다.

구분:

```text
SC.PS
→ Main FTM Counter Clock Prescaler
```

```text
SC.FLTPS
→ Input/Fault/Quadrature Filter Clock Prescaler
```

같은 FTM 안에 있지만 역할이 완전히 다르다.

---

## 24. CHnFVAL이 0이면

```text
CHnFVAL = 0
→ Filter Disabled
```

하지만 Filter가 없다고 External Edge가 즉시 Capture되는 것은 아니다.

Input은 Synchronizer와 Edge Detector를 거치므로 기본 지연이 존재한다.

Rev.13 기준 Filter Disabled, `FLTPS=0`이면
선택 Edge부터 `CHF` Set까지 **3개의 FTM Input Clock Rising Edge** 지연이 정의된다.

---

## 25. Channel Input Filter Glitch Reject

Rev.13은 Filter 내부에서 새 상태가 충분히 오래 유지되는지를 검사한다.

Pulse가:

```text
CHnFVAL × 4
```

개의 연속 Filter Clock Rising Edge보다 짧게 Sampling되면
Glitch로 판단하여 Edge Detector에 전달하지 않는다.

예:

```text
CHnFVAL = 2
```

이면 최소 안정성 기준은 개념적으로:

```text
2 × 4 = 8 Filter Clock Sample 단위
```

와 연결된다.

실제 Event Detection Delay에는 Synchronizer/Filter Pipeline 지연이 더 포함된다.

---

## 26. Channel Input Filter 정확한 Delay

### Filter Disabled

### `FLTPS = 0`

```text
3 × FTM Input Clock Rising Edges
```

### `FLTPS != 0`

```text
3 × FTM Input Clock Rising Edges
+
1 × FTM Filter Clock Rising Edge
```

### Filter Enabled (`CHnFVAL != 0`)

### `FLTPS = 0`

```text
(4 + 4 × CHnFVAL)
× FTM Input Clock Rising Edges
```

### `FLTPS != 0`

```text
4 × FTM Input Clock Rising Edges
+
(1 + 4 × CHnFVAL)
× FTM Filter Clock Rising Edges
```

---

## 27. Filter를 강하게 할수록 생기는 Trade-off

```text
CHnFVAL 증가
        ↓
짧은 Noise 제거 능력 증가
        ↓
하지만 실제 Edge 인정 시간도 증가
        ↓
Capture Timestamp 지연 증가
```

즉:

```text
Noise Immunity ↑
Timing Latency ↑
Maximum Detectable Frequency ↓
```

Trade-off가 존재한다.

---

## 28. 최대 입력 주파수

Rev.13은 Channel Input Filter 경로에서 올바른 Detection을 위해:

```text
Maximum Channel Input Frequency
≈ FTM Filter Clock / 4
```

조건을 제시한다.

따라서 Filter Clock을 지나치게 낮추면
고주파 Input Capture를 놓칠 수 있다.

---

## 29. `FTM_FLTCTRL` — Fault Control

Offset:

```text
0x7C
```

Reset:

```text
0x00000000
```

전체 Field:

```text
31:16 Reserved

15    FSTATE
14:12 Reserved
11:8  FFVAL
7     FFLTR3EN
6     FFLTR2EN
5     FFLTR1EN
4     FFLTR0EN
3     FAULT3EN
2     FAULT2EN
1     FAULT1EN
0     FAULT0EN
```

---

## 30. `FLTCTRL.FSTATE[15]`

**Fault Output State**

Write Protected.

```text
0 → Fault 동안 Channel Output을 Safe Value로 강제
1 → Fault 동안 Channel Output을 Tri-state(High-Z)
```

---

## 31. `FSTATE=0` — Safe Value

Safe Value는 `FTM_POL`과 연결된다.

Fault가 Pair에 적용되면:

```text
CH(n)   Output → POL(n) 값
CH(n+1) Output → POL(n+1) 값
```

즉 `POL`은 평상시 PWM Polarity뿐 아니라
Fault Safe Value 정의에도 관여한다.

---

## 32. `FSTATE=1` — Tri-state

Tri-state는:

```text
MCU Output Driver가
HIGH도 LOW도 적극적으로 Drive하지 않는 상태
```

이다.

즉:

```text
High-Z ≠ Logic Low
High-Z ≠ Logic High
```

이다.

Physical Pin Voltage는 외부 회로가 결정한다.

예:

```text
External Pull-down → LOW 쪽으로
External Pull-up   → HIGH 쪽으로
Gate Driver Input  → Driver 내부 Bias에 따라
Floating           → 불안정할 수 있음
```

따라서:

> **High-Z라는 이유만으로 안전하다고 단정하면 안 된다.**

모터 Gate Driver 또는 Power Stage에서는 반드시 외부 Pull-down/Pull-up과
Driver의 Fail-Safe Input 구조까지 회로도로 확인해야 한다.

---

## 33. `FLTCTRL.FFVAL[11:8]`

**Fault Input Filter Value**

```text
0 → Fault Filter Disabled
1~15 → Fault Input이 해당 안정 시간 이상 유지되어야 Valid
```

주의:

`FFVAL` Write는 즉시 적용된다.

RM은:

```text
Fault Control이 Disable되어 있거나
모든 Fault Input이 Disable된 상태에서만 FFVAL을 변경
```

하도록 요구한다.

중간에 변경하면 Fault를 놓칠 수 있다.

---

## 34. `FFLTR3EN:FFLTR0EN[7:4]`

개별 Fault Input Filter Enable.

```text
0 → 해당 Fault Input Filter Disable
1 → 해당 Fault Input Filter Enable
```

단 실제 Filter가 동작하려면:

```text
FFLTRnEN = 1
AND
FFVAL != 0
```

이어야 한다.

Write Protected.

---

## 35. `FAULT3EN:FAULT0EN[3:0]`

각 Fault Input 자체 Enable.

```text
0 → 해당 Fault Input 무시
1 → 해당 Fault Input을 Fault Detection에 사용
```

Write Protected.

---

## 36. Fault Filter의 Hardware 경로

```text
Fault Pin / Internal Source
         │
         ▼
      FLTnPOL
         │
         ▼
    Synchronizer
         │
         ▼
   FFLTRnEN ?
      │      │
      No     Yes
      │      ▼
      │    FFVAL Filter
      │      │
      └──┬───┘
         ▼
     FAULTnEN ?
         │
         ▼
    Fault Edge Detect
         │
         ├─ FAULTFn
         ├─ FAULTF
         └─ FAULTIN
```

---

## 37. Fault Filter Delay

### Filter Disabled

조건:

```text
FFLTRnEN = 0
또는
FFVAL = 0
```

### `FLTPS=0`

```text
Fault Edge → Safe Output
≈ 3 FTM Input Clock Rising Edges
```

### `FLTPS!=0`

```text
3 FTM Input Clock Rising Edges
+
1 FTM Filter Clock Rising Edge
```

### Filter Enabled

조건:

```text
FFLTRnEN = 1
AND
FFVAL != 0
```

### `FLTPS=0`

```text
(4 + FFVAL)
FTM Input Clock Rising Edges
```

### `FLTPS!=0`

```text
4 FTM Input Clock Rising Edges
+
(1 + FFVAL)
FTM Filter Clock Rising Edges
```

---

## 38. Input Capture Filter와 Fault Filter 계산식이 다른 이유

Channel Input Filter:

```text
(4 + 4 × CHnFVAL)
```

계열.

Fault Filter:

```text
(4 + FFVAL)
```

계열.

같은 `FLTPS`를 사용하지만 내부 Filter Counter 구조/정의가 동일한 Field 단위가 아니다.

따라서:

```text
CHnFVAL = 3
FFVAL = 3
```

이라고 해서 같은 Filter Delay라고 가정하면 안 된다.

---

## 39. `FTM_FLTPOL` — Fault Input Polarity

Offset:

```text
0x88
```

Reset:

```text
0x00000000
```

전체 Field:

```text
31:4 Reserved

3 FLT3POL
2 FLT2POL
1 FLT1POL
0 FLT0POL
```

모든 `FLTnPOL`은 Write Protected.

---

## 40. `FLTnPOL`

```text
0 → Fault Input Active High
     Input = 1 이 Fault

1 → Fault Input Active Low
     Input = 0 이 Fault
```

---

## 41. `FLTPOL`과 `POL`은 완전히 다른 Register

### `FLTPOL`

```text
Fault Input을 어떤 Logic Level에서
"Fault 발생"으로 볼 것인가?
```

### `POL`

```text
FTM Channel Output의 Polarity
+
Fault Safe Value 경로에서 사용할 Channel 값
```

즉:

```text
FLTPOL → 입력 판정
POL    → 출력 판정
```

이다.

---

## 42. Active-Low Fault가 흔한 이유

외부 Gate Driver나 Protection IC는 Fault 신호를:

```text
정상 = HIGH
Fault = LOW
```

의 Active-Low 형태로 제공하는 경우가 많다.

이 경우:

```text
FLTnPOL = 1
```

로 설정하면 LOW를 Fault로 해석할 수 있다.

다만 실제 회로에서는 반드시 해당 Driver Datasheet와 Pull-up 회로를 확인한다.

---

## 43. `FTM_QDCTRL` — Quadrature Decoder Control and Status

Offset:

```text
0x80
```

Reset:

```text
0x00000000
```

전체 Field:

```text
31:8 Reserved

7 PHAFLTREN
6 PHBFLTREN
5 PHAPOL
4 PHBPOL
3 QUADMODE
2 QUADIR
1 TOFDIR
0 QUADEN
```

---

## 44. S32K144에서 QDCTRL 지원 여부 — 가장 중요한 주의

S32K144:

```text
FTM0 → Quadrature Decoder 없음
FTM1 → 있음
FTM2 → 있음
FTM3 → 없음
```

따라서:

```text
현재 Day 5 = FTM0
```

이므로:

> **FTM0에서 QDCTRL을 실제 기능 Register처럼 사용하지 않는다.**

Rev.13은 FTM Instance별 기능 지원 여부를 명시한다.

Generic FTM Register Map에 QDCTRL이 보인다고 해서
모든 Instance가 그 기능을 구현한다고 생각하면 안 된다.

---

## 45. Quadrature Encoder란?

Incremental Rotary Encoder에서 대표적으로 두 신호:

```text
Phase A
Phase B
```

를 90° 위상차로 출력한다.

예:

```text
Forward

A: ___|‾‾‾|___|‾‾‾|___
B: _____|‾‾‾|___|‾‾‾|_
```

반대 방향에서는 선행/후행 관계가 바뀐다.

Hardware는:

```text
A가 먼저 변했는가?
B가 먼저 변했는가?
```

를 보고 회전 방향을 판단한다.

---

## 46. FTM Quadrature Decoder 전체 경로

```text
Phase A Pin
   ↓
Synchronizer
   ↓
PHAFLTREN + CH0FVAL
   ↓
PHAPOL
   │
   ├──────────┐
   │          │
   ▼          ▼
Direction / Edge Logic
   ▲          ▲
   │          │
PHBPOL        │
   ↑          │
PHBFLTREN + CH1FVAL
   ↑
Synchronizer
   ↑
Phase B Pin
            │
            ▼
       FTM Counter
   Increment / Decrement
```

---

## 47. `PHAFLTREN[7]`

Phase A Input Filter Enable.

```text
0 → Phase A Filter Disabled
1 → Phase A Filter Enabled
```

실제 Filter 값:

```text
FILTER.CH0FVAL
```

단:

```text
CH0FVAL = 0
```

이면 `PHAFLTREN=1`이어도 Filter는 실질적으로 Disable된다.

---

## 48. `PHBFLTREN[6]`

Phase B Input Filter Enable.

Filter 값:

```text
FILTER.CH1FVAL
```

`CH1FVAL=0`이면 Filter Disable.

---

## 49. `PHAPOL[5]`

Phase A Input Polarity.

```text
0 → Normal
1 → Input Signal Invert 후 Edge 판정
```

---

## 50. `PHBPOL[4]`

Phase B Input Polarity.

```text
0 → Normal
1 → Input Signal Invert
```

Encoder Wiring 방향이나 센서 Logic Polarity에 따라 방향 해석이 뒤집힐 수 있다.

---

## 51. `QUADMODE[3]`

Quadrature Decoder Encoding Mode.

```text
0 → Phase A / Phase B Encoding
1 → Count / Direction Encoding
```

---

## 52. `QUADMODE=0` — Phase A/B Encoding

일반적인 Quadrature Encoder.

```text
A/B의 상대적 Phase 관계
→ 방향 판정

A 또는 B Edge
→ Counter Update
```

따라서 더 많은 Edge를 이용해 Position Resolution을 높일 수 있다.

---

## 53. `QUADMODE=1` — Count and Direction

```text
Phase B
→ Direction 정보

Phase A Rising Edge
→ Count Event
```

예:

```text
B=1 → 증가 방향
A Rising → +1

B=0 → 감소 방향
A Rising → -1
```

정확한 Direction Polarity는 설정/입력 극성까지 함께 확인한다.

---

## 54. `QUADIR[2]`

Read Status.

```text
0 → 현재 Counter 감소 방향
1 → 현재 Counter 증가 방향
```

---

## 55. `TOFDIR[1]`

Timer Overflow Direction in Quadrature Mode.

```text
0 → Down-count 중 Bottom에서 TOF
     CNTIN → MOD 방향의 Wrap

1 → Up-count 중 Top에서 TOF
     MOD → CNTIN 방향의 Wrap
```

즉 Encoder가 Counter Boundary를 어느 방향으로 넘어갔는지 판별하는 데 사용한다.

---

## 56. `QUADEN[0]`

Quadrature Decoder Enable.

Write Protected.

```text
0 → QD Disabled
1 → QD Enabled
```

중요:

> Quadrature Decoder Mode는 다른 FTM Channel Mode보다 우선권을 가진다.

QD를 Enable하면 일반 PWM Counter Clock 구조로 생각하면 안 된다.

---

## 57. Quadrature Mode에서 Counter Clock이 달라진다

일반 FTM:

```text
Selected Clock
→ Prescaler
→ CNT
```

Quadrature Mode:

```text
Phase A/B Edge
→ Direction Logic
→ CNT +1 / -1
```

즉 위치 센서 신호가 Counter Update Event를 만든다.

그래서 QD에서는:

```text
"Counter Clock = 1 MHz"
```

같은 일반 PWM 계산을 그대로 적용하지 않는다.

---

## 58. Encoder에서 Filter가 중요한 이유

Encoder 접점/배선에 Glitch가 발생하면:

```text
정상 이동 +1
Noise Edge -1
Noise Edge +1
...
```

처럼 Position Counter가 흔들릴 수 있다.

특히:

```text
CNT ≈ MOD
CNT ≈ CNTIN
```

경계에서 Noise가 있으면 Wrap를 반복하며 값이 크게 튀어 보일 수 있다.

따라서 Encoder 입력에서는:

- Signal Integrity
- Schmitt Trigger 특성
- Cable
- Ground
- Input Filter

를 함께 고려한다.

---

## 59. `FTM_CONF` — Configuration

Offset:

```text
0x84
```

Reset:

```text
0x00000000
```

전체 Field:

```text
31:12 Reserved

11   ITRIGR
10   GTBEOUT
 9   GTBEEN
 8   Reserved
7:6  BDMMODE
 5   Reserved
4:0  LDFQ
```

---

## 60. `CONF.ITRIGR[11]`

**Initialization Trigger on Reload Point**

```text
0 → Initialization Trigger를 Counter Wrap Event 기준으로 생성
1 → Reload Point가 도달할 때 Initialization Trigger 생성
```

`EXTTRIG.INITTRIGEN` 및 `PWMLOAD`, `LDFQ`와 함께 봐야 한다.

---

## 61. `GTBEOUT[10]`

Global Time Base Output Enable.

```text
0 → 이 FTM이 GTB Output을 생성하지 않음
1 → 다른 FTM과 공유할 Global Time Base Output Enable
```

---

## 62. `GTBEEN[9]`

Global Time Base Input Enable.

```text
0 → 이 FTM은 독립적으로 동작
1 → 외부/다른 FTM이 만든 Global Time Base를 Counter Enable에 사용
```

---

## 63. Global Time Base 목적

여러 FTM이 있을 때:

```text
FTM0 Counter Start
FTM1 Counter Start
FTM2 Counter Start
```

를 CPU가 순서대로 Register Write하면
몇 CPU/System Clock 정도 Start 차이가 날 수 있다.

GTB를 이용하면:

```text
공통 Time Base Event
        │
   ┌────┼────┐
   ▼    ▼    ▼
 FTM0  FTM1 FTM2
 Counter Start
```

처럼 시작 시점을 맞출 수 있다.

---

## 64. GTB가 모든 Counter를 영원히 같게 만드는 것은 아니다

GTB의 핵심 목적은 여러 FTM Counter의 **시작/Enable 기준을 맞추는 것**이다.

이후:

- 서로 다른 Clock
- 다른 Counter Reset
- 다른 Synchronization
- Software Write
- Fault/Debug 동작

등이 발생하면 상대 상태가 달라질 수 있다.

따라서 "GTB = 모든 FTM Counter 값이 항상 동일"이라고 이해하면 부정확하다.

---

## 65. `BDMMODE[7:6]` — Debug Mode

Breakpoint / Debug Halt 시 FTM이 어떻게 동작할지 결정한다.

Reset:

```text
00
```

---

## 66. `BDMMODE=00`

```text
FTM Counter      → Stopped
CHF              → Event 조건에 따라 Set 가능
Channel Output   → Functional Mode 상태 유지
MOD/CNTIN/CnV Write → Buffer Bypass
```

Counter가 멈추므로 PWM Output은 사실상 **Halt 순간의 Level에서 정지되어 보일 수 있다.**

중요 RM Note:

> `BDMMODE=00`은 Fault Control과 함께 사용하지 말아야 한다.

---

## 67. `BDMMODE=01`

```text
FTM Counter      → Stopped
CHF              → Set되지 않음
Channel Output   → POL에 따른 Safe Value 강제
MOD/CNTIN/CnV Write → Buffer Bypass
```

Debug 중 Output을 Safe State로 보내고 싶을 때 의미가 있다.

---

## 68. `BDMMODE=10`

```text
FTM Counter      → Stopped
CHF              → Set되지 않음
Channel Output   → Debug 진입 순간의 Output을 Freeze
MOD/CNTIN/CnV Write → Buffer Bypass
```

`00`과 비슷해 보이지만 Channel Output 처리 규칙이 명시적으로 Freeze다.

---

## 69. `BDMMODE=11`

```text
FTM Counter      → Functional Mode
CHF              → 정상 Set 가능
Channel Output   → Functional Mode
Register Write   → 정상 Functional Behavior
```

CPU가 Breakpoint에 멈춰 있어도 FTM Hardware는 계속 PWM을 생성할 수 있다.

주의:

> Debug 중 Power Stage를 실제로 계속 구동하는 것은 위험할 수 있다.

모터/인버터에서는 CPU 제어 Loop는 정지했는데 PWM만 계속 나갈 수 있으므로
디버깅 정책을 반드시 시스템 수준에서 결정해야 한다.

---

## 70. Day 5에서 Breakpoint를 걸면 LED가 이상해 보일 수 있는 이유

현재 검증 코드에서:

```text
CONF Reset = 0
→ BDMMODE = 00
```

이다.

따라서 Breakpoint 시:

```text
CPU Halt
+
FTM Counter Stop
```

가 될 수 있다.

PWM이:

```text
HIGH 구간에 Halt → 그 Level 유지
LOW 구간에 Halt  → 그 Level 유지
```

하므로 LED가 특정 밝기가 아니라:

```text
완전히 켜짐/꺼짐처럼 보이는 현상
```

이 발생할 수 있다.

그러므로 PWM Debug 시:

```text
Breakpoint 상태의 LED 밝기
```

를 정상 PWM 결과로 판단하면 안 된다.

---

## 71. PWM을 Debug할 때 더 좋은 방법

우선순위:

```text
1. Run 상태에서 Oscilloscope / Logic Analyzer
2. Debugger에서 MOD/CnV/SC 설정 확인
3. 짧은 Halt로 Register Snapshot
4. BDMMODE 의도 확인
```

측정장비가 아직 없다면:

```text
CNT 변화
MOD
C1V
SC.CLKS
C1SC MS/ELS
CONF.BDMMODE
```

를 Register View에서 확인한다.

---

## 72. `LDFQ[4:0]` — Frequency of Reload Opportunities

`LDFQ`는:

> 몇 번째 Enabled Reload Opportunity를 실제 Reload Point로 인정할 것인가?

를 정한다.

Encoding:

```text
0  → 모든 Reload Opportunity가 Reload Point
1  → 2번마다
2  → 3번마다
3  → 4번마다
...
31 → 32번마다
```

공식 규칙:

```text
Reload Point Interval = LDFQ + 1
```

개의 Enabled Reload Opportunity.

---

## 73. Reload Opportunity vs Reload Point

구분이 중요하다.

```text
Reload Opportunity
→ Update가 가능할 후보 시점
```

```text
Reload Point
→ LDFQ Counter 조건을 만족하여 실제 Reload Event로 인정된 시점
```

예:

```text
LDFQ = 2
```

이면:

```text
Opportunity #1 → 아직
Opportunity #2 → 아직
Opportunity #3 → Reload Point
```

반복.

---

## 74. Reload Point와 RF

Reload Point가 발생하면:

```text
SC.RF = 1
```

이 된다.

중요:

```text
RF Set은 LDOK 값과 독립
```

이다.

그리고:

```text
RIE = 1
+
RF = 1
→ Reload Point Interrupt
```

이다.

---

## 75. Reload Opportunity Counter Reset

`CNT` Register에 Write하면:

```text
FTM Counter Reset
+
Reload Opportunity Counter도 Reset
```

된다.

따라서 Debug/Test 중 CNT를 반복 Write하면
Reload Frequency 관찰 결과도 달라질 수 있다.

---

## 76. PWM/Synchronization Reference의 PWMLOAD와 연결

PWM/Synchronization Reference에서:

```text
LDOK
HCSEL
CHnSEL
CNTMIN
CNTMAX
```

을 배웠다.

이번 `LDFQ`는 그 Opportunity들이 실제 Reload Point가 되는 빈도를 조절한다.

전체:

```text
Reload Opportunity 선택
    │
    ├─ Counter Boundary
    ├─ HCR Match
    └─ Channel Match
        │
        ▼
    LDFQ Counter
        │
        ▼
    Reload Point
        │
        ├─ RF Set
        └─ LDOK 및 추가 조건 충족 시 Buffer → Active Register
```

---

## 77. Day 5 기본 PWM에서는 LDFQ를 왜 안 쓰는가?

현재:

```text
FTMEN = 0
단일 CH1 EPWM
C1V만 Button으로 갱신
Advanced Half/Full Reload 미사용
```

이므로 `LDFQ`를 별도로 설정할 필요가 없다.

Reset:

```text
LDFQ = 0
```

유지.

---

## 78. Day 5 Fault/Filter Reference 기대값

현재 단순 FTM0_CH1 PWM 기준:

| Register | 기대 |
|---|---|
| `FMS` | 약 `0x00000000` |
| `FILTER` | `0x00000000` |
| `FLTCTRL` | `0x00000000` |
| `QDCTRL` | **FTM0 기능 미지원 — 사용 금지/의존 금지** |
| `CONF` | `0x00000000` |
| `FLTPOL` | `0x00000000` |

연계:

```text
MODE.FAULTIE = 0
MODE.FAULTM  = 00
COMBINE.FAULTEN0 = 0
```

---

## 79. Debugger에서 확인할 Fault/Filter Reference Field

### FMS

기본:

```text
FAULTF  = 0
WPEN    = 0
FAULTIN = 0
FAULTF3:0 = 0
```

### FILTER

```text
CH0FVAL = 0
CH1FVAL = 0
CH2FVAL = 0
CH3FVAL = 0
```

### FLTCTRL

```text
FSTATE = 0
FFVAL = 0
FFLTR3:0EN = 0
FAULT3:0EN = 0
```

### CONF

```text
ITRIGR = 0
GTBEOUT = 0
GTBEEN = 0
BDMMODE = 00
LDFQ = 0
```

### FLTPOL

```text
FLT3:0POL = 0
```

---

## 80. Fault 실습을 확장한다면 필요한 추가 Hardware 확인

실제 FTM Fault Pin 실습은 단순 Jumper 연결 전에 다음을 확인해야 한다.

1. S32K144EVB에서 어떤 Pad가 `FTM0_FLTn`으로 MUX 가능한가
2. 해당 Pin이 보드에서 다른 장치와 연결되어 있지 않은가
3. 입력 전압이 MCU VDD 범위에 맞는가
4. 외부 Pull-up/Pull-down이 필요한가
5. Fault Source가 Active High인지 Active Low인지
6. FSTATE=High-Z 사용 시 외부 회로가 안전한 Level을 보장하는가
7. 실제 Power Stage가 연결되어 있다면 강제 Fault 실험이 안전한가

현재 Day 5는 LED PWM 실습이므로 Power Stage Fault Injection은 수행하지 않는다.

---

## 81. Fault Control 실습 후보 — LED로만 안전하게 개념 검증

Power MOSFET 없이 LED만 이용한 확장 실습은 가능하다.

개념:

```text
FTM0_CH1 → Green LED PWM
Fault Input → 별도 안전한 3.3 V Logic Pin
```

Fault Active:

```text
PWM 정상
→ Fault Event
→ CH1 Safe Value 또는 High-Z
```

확인 항목:

```text
FMS.FAULTF
FMS.FAULTFn
FMS.FAULTIN
FLTCTRL.FSTATE
POL1
```

단 실제 Fault Pin MUX와 보드 연결은 현재 회로도/Pin Mux를 먼저 확정한 후 수행한다.

---

## 82. Filter 실습 후보

Cookbook CH6는 Filter가 없으므로 Filter 실습용으로는:

```text
FTM Channel 0~3 중 Input Capture 가능한 Pad
```

로 변경하는 것이 적절하다.

가설:

```text
Filter Disabled
→ 짧은 Pulse도 Capture 가능성이 높음

Filter Enabled
→ 설정 Threshold보다 짧은 Pulse 제거
→ Capture Delay 증가
```

검증에는 Function Generator 또는 다른 MCU Output이 있으면 좋다.

---

## 83. Quadrature 실습 후보

S32K144에서 QD 실습은:

```text
FTM1
또는
FTM2
```

를 사용해야 한다.

입력:

```text
Phase A
Phase B
```

를 두 GPIO/PWM Source 또는 Encoder에서 공급.

검증:

```text
A/B 순서 Forward
→ CNT 증가
→ QUADIR = 1

A/B 순서 Reverse
→ CNT 감소
→ QUADIR = 0
```

실제 MUX 가능한 Pin은 Stage 확장 시 IO Signal Table을 대조한다.

---

## 84. Debug Mode 실습 후보

같은 1 kHz LED PWM에서 Breakpoint를 사용한다.

### 실험 A

```text
BDMMODE = 00
```

Breakpoint:

```text
CNT 정지 확인
LED Level Freeze 관찰
```

### 실험 B

```text
BDMMODE = 11
```

Breakpoint:

```text
CPU는 정지
FTM CNT는 계속 변화
PWM Hardware 계속 동작
```

주의:

LED 수준에서만 안전하게 수행한다.

---

## 85. 자주 발생하는 오해

### 오해 1

```text
FAULTF=1
→ Fault Pin이 지금도 Active다
```

틀릴 수 있다.

현재 Level은 `FAULTIN`과 실제 입력을 함께 본다.

---

### 오해 2

```text
FSTATE=1
→ Output Low
```

틀림.

```text
FSTATE=1 → High-Z
```

이다.

---

### 오해 3

```text
POL = Fault Input Polarity
```

틀림.

```text
POL    → Channel Output
FLTPOL → Fault Input
```

---

### 오해 4

```text
FILTER가 CH0~CH7 모두 존재
```

틀림.

Channel Input Filter는 CH0~CH3만.

---

### 오해 5

```text
FTM0에도 QDCTRL Offset이 보이니 Encoder 사용 가능
```

틀림.

S32K144 FTM0은 Quadrature Decoder 미지원.

---

### 오해 6

```text
Breakpoint 걸어도 PWM은 항상 같은 방식으로 계속 동작
```

틀림.

`CONF.BDMMODE`에 따라 달라진다.

---

### 오해 7

```text
LDFQ=3 → 3번마다 Reload
```

틀림.

```text
LDFQ=3 → 4개의 Enabled Opportunity마다 Reload Point
```

이다.

---

## 86. Fault/Filter Reference Register 의존 관계

```text
MODE.WPDIS
   ↓
FLTPOL / FSTATE / FFLTRnEN / FAULTnEN / QDCTRL 일부 Field 변경 가능
```

```text
FLTPOL
   ↓
Fault Active Level 판정
```

```text
SC.FLTPS
   ↓
Channel/Fault/QD Filter Clock
```

```text
FILTER.CHnFVAL
   ├─ Input Capture Filter
   └─ QD Phase A/B Filter(CH0/CH1)
```

```text
FLTCTRL.FFVAL + FFLTRnEN
   ↓
Fault Filter
```

```text
FLTCTRL.FAULTnEN
   ↓
Fault Input 사용 여부
```

```text
MODE.FAULTM
   ↓
Fault Control Global Policy
```

```text
COMBINE.FAULTENm
   ↓
어떤 Channel Pair에 Fault 출력 보호를 적용할지
```

```text
POL
   ↓
FSTATE=0에서 Safe Output Value
```

```text
FMS
   ↓
Fault Status / Flag / WPEN
```

```text
CONF.BDMMODE
   ↓
Debugger Halt 중 FTM Counter/Output 동작
```

```text
PWMLOAD / Counter Event / Channel Match
   ↓
Reload Opportunity
   ↓
CONF.LDFQ
   ↓
Reload Point / RF
```

---

## 87. Day 5 기본 코드와의 관계

현재 검증 코드에서는:

```c
IP_FTM0->COMBINE = 0u;
IP_FTM0->POL     = 0u;
```

이고 Fault/Filter/CONF를 별도로 변경하지 않는다.

따라서 Reset 상태:

```text
FAULTM = 00
FAULTEN0 = 0
FILTER = 0
FLTCTRL = 0
CONF = 0
FLTPOL = 0
```

로 기본 PWM이 동작한다.

즉 Fault/Filter Reference의 Register 대부분은:

> "현재 코드가 왜 0으로 두어도 되는지, 그리고 나중에 어디서 필요해지는지"

를 이해하기 위한 것이다.

---

## 88. 현재 코드에서 중요한 Debug 함정

현재:

```text
CONF = 0
→ BDMMODE = 00
```

이므로 Breakpoint에서 PWM Counter가 멈출 수 있다.

따라서:

```text
"Breakpoint 걸었더니 LED가 완전히 켜졌다"
```

또는:

```text
"Breakpoint 걸었더니 LED가 꺼졌다"
```

는 현상만으로 Duty 설정이 틀렸다고 판단하지 않는다.

먼저:

```text
CONF.BDMMODE
```

를 확인한다.

---

## 89. Source Revision에서 추가 확인된 중요한 점

### S32K144 FTM0 Quadrature Decoder

2016 Generic Register 설명만 읽으면 QDCTRL을 모든 FTM에 적용할 수 있다고 오해하기 쉽다.

Rev.13 Chip-specific Table은:

```text
FTM0 QD: No
FTM1 QD: Yes
FTM2 QD: Yes
FTM3 QD: No
```

를 명확히 한다.

즉 Register Chapter는 항상:

```text
Chip-specific FTM information
→ Generic Register Description
```

순으로 읽어야 한다.

---

## 90. Source Map — Rev.13 기준

| 내용 | S32K1xx RM Rev.13 |
|---|---|
| S32K144 FTM Instance/Feature 차이 | §47.1.1, pp.1345~ |
| FTM Block Diagram | §47.2.3, pp.1357~1358 |
| `FMS` | §47.4.3.17, pp.1387~1389 |
| `FILTER` | §47.4.3.18, pp.1389~1390 |
| `FLTCTRL` | §47.4.3.19, pp.1390~1393 |
| `QDCTRL` | §47.4.3.20, pp.1394~1397 |
| `CONF` | §47.4.3.21, pp.1397~1398 |
| `FLTPOL` | §47.4.3.22, pp.1398~1400 |
| Input Capture Filter | §47.5.5.1, pp.1427~1429 |
| Fault Control | §47.5.18, pp.1474~1477 |
| Quadrature Decoder | §47.5.27, pp.1493~1499 |
| Debug Mode | §47.5.28, pp.1499~1500 |
| Reload Points | §47.5.29, pp.1500~1503 |
| Global Load | §47.5.30, pp.1503~1504 |
| Global Time Base | §47.5.31, pp.1504~1505 |
| FTM Interrupts | §47.7, p.1519 |

---

## 91. Fault/Filter Reference 확인 문제

1. `FAULTF`와 `FAULTIN`의 차이는 무엇인가?
2. Fault Pin이 이미 정상으로 돌아왔는데 `FAULTF=1`일 수 있는 이유는?
3. `FAULTF` Clear Sequence를 설명하라.
4. `WPEN=1`일 때 `WPDIS`는 어떤 상태인가?
5. `FILTER.CH1FVAL=0`이면 어떤 의미인가?
6. CH6 Input Capture에 `FILTER.CH6FVAL`이 없는 이유는 무엇인가?
7. `CHnFVAL`을 높이면 Noise Immunity와 Latency는 각각 어떻게 변하는가?
8. `SC.FLTPS`와 `SC.PS`의 역할 차이는 무엇인가?
9. `FSTATE=0`과 `FSTATE=1`의 차이는?
10. High-Z가 왜 자동으로 "안전한 LOW"가 아닌가?
11. `FFVAL=0`, `FFLTR0EN=1`이면 Fault Filter가 실제로 동작하는가?
12. `FAULT0EN=1`만 설정하면 CH1 PWM이 자동 Safe State로 가는가?
13. `FLTPOL`과 `POL`을 비교하라.
14. 현재 source analysis에서 Quadrature Decoder 지원 대상으로 분류된 FTM Instance는?
15. Rev.14.2 직접 확인 전 FTM0_QDCTRL에 의존하면 안 되는 이유는?
16. `QUADMODE=0`과 `QUADMODE=1`의 차이는?
17. `QUADIR`은 Control Bit인가 Status Bit인가?
18. `BDMMODE=00`에서 Breakpoint를 걸면 PWM LED가 특정 Level로 멈출 수 있는 이유는?
19. `BDMMODE=11`은 왜 Power Stage Debug에서 위험할 수 있는가?
20. `LDFQ=4`이면 몇 번째 Enabled Reload Opportunity마다 Reload Point가 발생하는가?
21. `RF`와 `LDOK`는 같은 의미인가?
22. GTB는 여러 FTM의 무엇을 맞추기 위한 기능인가?
23. GTB를 사용하면 여러 FTM Counter가 영원히 같은 값을 유지한다고 볼 수 있는가?
24. Fault Safe Output을 제품에 적용할 때 Register 외에 어떤 외부 Hardware를 확인해야 하는가?

---

## 92. Fault/Filter Reference 결론

이 문서의 핵심은 다음이다.

```text
FTM은 Timer/PWM 발생기만이 아니다.
```

FTM 내부에는:

```text
Input Noise Filter
Fault Detection
Fault Safe Output
Encoder Decoder
Debugger Halt Policy
Reload Timing
Multi-FTM Time Base
```

까지 포함되어 있다.

특히 자동차/모터 시스템에서는:

```text
정상 PWM 생성
```

보다:

```text
비정상 입력이 왔을 때 PWM을 어떻게 안전하게 끊는가
```

가 더 중요할 수 있다.

Fault/Filter Reference까지 완료하면 FTM의 주요 Register 1차 구조는 전부 연결된다.

현재 남은 핵심 검증은 다음과 같다.

```text
Hardware Register Name
↔ Current RTD struct/member
↔ Current macro / selected preprocessor branch
↔ Rev.14.2 definition
↔ Debugger / waveform observation
```

기본 PWM Build/Board Run은 이미 관련 Lab/Example에서 확인했지만, Fault/Filter/Quadrature와 고급 동기화 기능은 Runtime 검증 전까지 Reference-only 상태로 유지한다.
