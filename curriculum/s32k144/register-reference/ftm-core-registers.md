---
title: S32K144 FTM Core Registers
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
# FTM Core Register Reference


이 문서는 FTM의 Counter, Channel, PWM 기본 동작에 직접 관여하는 Register를 정리한다. Day 5에서 실제 Build 및 Board Run이 확인된 `FTM0_CH1` PWM 코드를 Runtime evidence로 연결한다. 다만 이 문서는 사용하지 않은 Core Field까지 함께 다루므로 문서 전체 Front Matter는 검증 완료로 올리지 않고, 항목별 Runtime 상태는 `register-index.md`에서 관리한다.

현재 검증 경계:

```text
Current project build / board functional run = confirmed
FTM0 base + C1SC(0x14) / C1V(0x18) offset access = confirmed in the working code
Rev.14.2 FTM chapter direct field-by-field comparison = pending
Debugger register snapshot / oscilloscope waveform = pending
```

관련 문서:

- [FTM Counter, Channel and PWM](../ftm/ftm-counter-channel-and-pwm.md)
- [FTM Input Capture, Output Compare and Events](../ftm/ftm-input-capture-output-compare-and-events.md)
- [FTM PWM Button Brightness Control Lab](../../../labs/s32k144/ftm-pwm-button-brightness-control.md)
- [FTM PWM Example](../../../examples/s32k144/ftm-pwm-button-brightness-control/)
- [Register Reference Open Issues](open-issues.md) — `OPEN-007`
- [FTM Document Index](../../../references/s32k144-ftm-document-index.md)

> 세부 Offset/Field 설명에는 제공된 학습 자료의 Draft H 및 Rev.13 대조 결과가 포함되어 있다. 현재 저장소 기준인 Rev.14.2 본문 직접 대조가 끝나기 전까지 `document_checked: false`를 유지한다.

## 범위

Core Register Reference에서는 FTM의 핵심 Register 8개를 정리한다.

1. `FTM_SC`
2. `FTM_CNT`
3. `FTM_MOD`
4. `FTM_CnSC`
5. `FTM_CnV`
6. `FTM_CNTIN`
7. `FTM_STATUS`
8. `FTM_MODE`

Advanced Register는 별도 문서로 분리한다.

```text
PWM/Synchronization Reference
FTM_SYNC
FTM_OUTINIT
FTM_OUTMASK
FTM_COMBINE
FTM_DEADTIME
FTM_EXTTRIG
FTM_POL
FTM_SYNCONF
FTM_INVCTRL
FTM_SWOCTRL
FTM_PWMLOAD
FTM_HCR

Fault/Filter Reference
FTM_FMS
FTM_FILTER
FTM_FLTCTRL
FTM_QDCTRL
FTM_CONF
FTM_FLTPOL
기타 Capture/Fault 관련 내용
```

---

## 1. FTM Memory Map — 이번 문서 대상

| Offset | Register | Width | Reset | RM |
|---:|---|---:|---:|---|
| `0x00` | `FTM_SC` | 32-bit | `0x00000000` | §38.4.3 p.803 |
| `0x04` | `FTM_CNT` | 32-bit | `0x00000000` | §38.4.4 p.806 |
| `0x08` | `FTM_MOD` | 32-bit | `0x00000000` | §38.4.5 p.807 |
| `0x0C + 8*n` | `FTM_CnSC` | 32-bit | `0x00000000` | §38.4.6 p.808 |
| `0x10 + 8*n` | `FTM_CnV` | 32-bit | `0x00000000` | §38.4.7 p.810 |
| `0x4C` | `FTM_CNTIN` | 32-bit | `0x00000000` | §38.4.8 p.811 |
| `0x50` | `FTM_STATUS` | 32-bit | `0x00000000` | §38.4.9 p.811 |
| `0x54` | `FTM_MODE` | 32-bit | `0x00000004` | §38.4.10 p.813 |

Channel별 실제 Offset:

```text
C0SC 0x0C
C0V  0x10

C1SC 0x14
C1V  0x18

C2SC 0x1C
C2V  0x20
...
C7SC 0x44
C7V  0x48
```

Day 5에서는 `C1SC`, `C1V`를 사용한다.

---

## 2. 현재 Header 이름 주의

Cookbook은 구형 Header 스타일을 사용한다.

```c
FTM0->SC
FTM0->CONTROLS[1].CnSC
FTM0->CONTROLS[1].CnV
```

현재 프로젝트의 Compiler Error에서 Peripheral Instance는 다음 스타일임이 확인되었다.

```c
IP_FTM0
IP_PCC
IP_SCG
IP_WDOG
```

또한 Compiler가 `FTM_CnSC_MSB_MASK` 대신:

```text
FTM_CSC_MSB_MASK
FTM_CSC_ELSB_MASK
```

를 후보로 제시했다.

따라서 본 문서는 **Hardware Register 명칭을 정본**으로 사용한다.

현재 RTD C struct의 Channel member name은 아직 Build로 확정하지 않았으므로 다음처럼 표시한다.

```text
Hardware: FTM_C1SC / FTM_C1V
Cookbook: CONTROLS[1].CnSC / CnV
Current RTD exact member: 확인 대기
```

---

## 3. 공통 원칙 — Reserved Field

Reference Manual에서 Reserved로 정의된 Bit는:

```text
- 기능이 정의되지 않음
- 기본값을 유지해야 함
- 임의 Write 금지
```

를 원칙으로 한다.

이번 FTM Register 대부분에서 상위 16-bit 또는 다수의 상위 Bit가 Reserved다.

Raw Register를 직접 쓸 때 Reserved Bit에 1을 넣지 않도록 주의한다.

---

## 4. `FTM_SC` — Status And Control

### 4.1 역할

`FTM_SC`는 FTM Module 전체 Channel에 공통으로 영향을 주는 핵심 Register다.

담당 영역:

```text
Input Filter Clock Prescaler
Channel Output Enable
Timer Overflow Flag / Interrupt
Reload Flag / Interrupt
Up / Up-Down Counting 선택
Counter Clock Source
Counter Prescaler
```

Offset:

```text
0x00
```

Reset:

```text
0x00000000
```

---

### 4.2 전체 Bit Field

```text
31                                            24
┌───────────┬──────────────┐
│ Reserved  │    FLTPS     │
└───────────┴──────────────┘

23   22   21   20   19   18   17   16
┌────┬────┬────┬────┬────┬────┬────┬────┐
│P7  │P6  │P5  │P4  │P3  │P2  │P1  │P0  │
│WMEN│WMEN│WMEN│WMEN│WMEN│WMEN│WMEN│WMEN│
└────┴────┴────┴────┴────┴────┴────┴────┘

15          10  9    8    7    6    5    4:3   2:0
┌────────────┬────┬────┬────┬────┬─────┬─────┬─────┐
│ Reserved   │TOF │TOIE│ RF │RIE │CPWMS│CLKS │ PS  │
└────────────┴────┴────┴────┴────┴─────┴─────┴─────┘
```

---

### 4.3 `FLTPS[27:24]` — Filter Prescaler

### 존재 이유

FTM의 **Input Filter용 Clock**을 낮추기 위한 Prescaler다.

영향 대상:

```text
Channel Input Filter
Quadrature Input Filter
Fault Control Input Filter
```

### Encoding

| FLTPS | Divide |
|---|---:|
| `0000` | /1 |
| `0001` | /2 |
| `0010` | /3 |
| `0011` | /4 |
| `0100` | /5 |
| `0101` | /6 |
| `0110` | /7 |
| `0111` | /8 |
| `1000` | /9 |
| `1001` | /10 |
| `1010` | /11 |
| `1011` | /12 |
| `1100` | /13 |
| `1101` | /14 |
| `1110` | /15 |
| `1111` | /16 |

### 중요한 구분

`FLTPS`와 `PS`는 완전히 다른 Prescaler다.

```text
FLTPS
→ Input Filter Timing

PS
→ Main FTM Counter Timing
```

Day 5 PWM Period 계산에는 `FLTPS`가 들어가지 않는다.

### Reset

```text
0000 → /1
```

### Day 5

```text
미사용 / Reset 유지
```

### 잘못 설정하면

PWM Output 자체의 Counter 주기는 변하지 않는다.

하지만 Input Capture Filter 등을 사용할 때 Filter Sampling/Delay가 달라질 수 있다.

---

### 4.4 `PWMEN7:0[23:16]` — Channel Output Enable

각 Channel별 Output Port Enable Bit다.

```text
bit23 PWMEN7
bit22 PWMEN6
...
bit17 PWMEN1
bit16 PWMEN0
```

Encoding:

```text
0 → Channel output port disabled
1 → Channel output port enabled
```

RM은 Input Mode 사용 시 해당 Bit를 0으로 둘 것을 요구한다.

### Day 5

```text
PWMEN1 = 1
```

왜냐하면 CH1의 FTM Output을 PTD16으로 내보내기 때문이다.

### Cookbook 관찰

Cookbook은:

```text
CH0 = Output Compare
CH1 = PWM
```

두 Output을 사용하기 때문에 `PWMEN0=1`, `PWMEN1=1`로 설정한다.

즉 Register 이름은 PWMEN이지만 Cookbook의 CH0 Output Compare Output Enable에도 사용된다.

### 잘못 설정하면

CH1의 Counter/Compare Logic이 내부적으로 동작하더라도:

```text
PWMEN1=0
```

이면 기대한 Channel Output이 Pad로 나오지 않을 수 있다.

---

### 4.5 `TOF[9]` — Timer Overflow Flag

### 존재 이유

FTM Counter가 MOD 경계를 통과했다는 Event를 기록한다.

Up Counting에서는 개념적으로:

```text
... MOD
    ↓
CNTIN
```

Wrap 시 Overflow Event가 발생한다.

### Encoding

```text
0 → Overflow 없음
1 → Overflow 발생
```

### Set 주체

```text
Hardware
```

### Clear 방식

일반 W1C가 아니다.

```text
1. TOF=1인 상태에서 SC Read
2. TOF bit에 0 Write
```

Writing 1 has no effect.

Read와 Clear Write 사이에 새로운 Overflow가 발생하면 Hardware는 새 Event를 잃지 않도록 TOF를 유지한다.

### Day 5 Debug 주의

현재 PWM은 1 kHz이므로 1 ms마다 Overflow가 발생한다.

코드에서 TOF를 Clear하지 않으면 첫 Period 이후:

```text
TOF = 1
```

로 계속 보일 수 있다.

따라서 실행 중 `SC` Raw Value가 초기 설정값과 다르다고 바로 오류라고 판단하면 안 된다.

---

### 4.6 `TOIE[8]` — Timer Overflow Interrupt Enable

```text
0 → Overflow Interrupt Disable / Polling 가능
1 → TOF=1일 때 Overflow Interrupt 생성
```

Day 5:

```text
0
```

PWM 자체는 Overflow Interrupt 없이 Hardware로 계속 동작한다.

---

### 4.7 `RF[7]` — Reload Flag

### 역할

`PWMLOAD`에서 설정한 Reload Point에 FTM Counter가 도달하면 Hardware가 Set한다.

```text
Reload Opportunity / Reload Point
```

는 고급 PWM Register Buffer Update와 연결된다.

Encoding:

```text
0 → Reload Point 미도달
1 → Reload Point 도달
```

Clear 방식은 TOF와 유사하다.

```text
SC Read while RF=1
→ RF에 0 Write
```

Writing 1 has no effect.

### Day 5

기본 실습에서는 Reload Point 기능을 적극 사용하지 않는다.

PWM/Synchronization Reference의 `PWMLOAD`, Half/Full Cycle Reload에서 심화한다.

---

### 4.8 `RIE[6]` — Reload Interrupt Enable

```text
0 → Reload Interrupt Disabled
1 → Reload Interrupt Enabled
```

Day 5:

```text
0
```

---

### 4.9 `CPWMS[5]` — Center-Aligned PWM Select

Write Protected.

`MODE.WPDIS=1`일 때 Write 가능.

Encoding:

```text
0 → Up Counting
1 → Up-Down Counting
```

Day 5:

```text
0
```

따라서:

```text
0 → 1 → ... → MOD → CNTIN ...
```

형태다.

`1`이면:

```text
CNTIN → ... → MOD → ... → CNTIN
```

으로 왕복한다.

---

### 4.10 `CLKS[4:3]` — Clock Source Selection

Write Protected.

Encoding:

| CLKS | Counter Source |
|---|---|
| `00` | No clock — Counter Disabled |
| `01` | System Clock |
| `10` | Fixed Frequency Clock |
| `11` | External Clock |

S32K144의 실제 Clock Routing:

```text
01 → SYS_CLK

10 → CLK32K
     (RTC_CLKIN / LPO32K / SOSCDIV2 / FIRCDIV2 중 선택)

11 → FTM_CLK
     PCC/SIM을 통해 DIV1 Clock 또는 TCLK 경로
```

Day 5 Cookbook 방식:

```text
CLKS = 11
PCC PCS = SOSCDIV1
→ FTM_CLK = 8 MHz
```

주의:

`External Clock`은 FTM IP 관점의 이름이다.

이번 경우 실제 MCU 바깥 Pin Clock이 아니라 SOSCDIV1 내부 Clock을 PCC가 FTM_CLK 경로로 넣은 것이다.

---

### 4.11 `PS[2:0]` — Main Counter Prescaler

Write Protected.

Counter Source를 다음과 같이 나눈다.

| PS | Divide |
|---|---:|
| `000` | /1 |
| `001` | /2 |
| `010` | /4 |
| `011` | /8 |
| `100` | /16 |
| `101` | /32 |
| `110` | /64 |
| `111` | /128 |

Day 5:

```text
PS = 011
→ /8
```

따라서:

```text
FTM_CLK = 8 MHz
8 MHz / 8
= 1 MHz Counter Clock
```

### 자주 하는 오해

```c
FTM_SC_PS(3)
```

은 `/3`이 아니다.

`3 = 0b011` Encoding이고 `/8`을 의미한다.

---

### 4.12 Day 5 `SC` Raw Value

Counter 시작 전:

```text
PWMEN1 = 1 → bit17 = 0x00020000
PS     = 3 →          0x00000003

SC ≈ 0x00020003
```

Counter 시작:

```text
CLKS=3
→ 0b11 << 3
→ 0x18
```

Configuration Bit만 보면:

```text
SC ≈ 0x0002001B
```

그러나 실행 후 TOF가 Set되면:

```text
+ TOF bit9 = 0x200
```

이 추가될 수 있다.

즉 Debugger에서:

```text
0x0002021B
```

같은 값이 보여도 Configuration Error라고 단정하면 안 된다.

Raw Value는 **Control Bit + Hardware Status Flag**가 같이 섞여 있다.

---

## 5. `FTM_CNT` — Counter

Offset:

```text
0x04
```

Reset:

```text
0
```

전체 Field:

```text
31:16 Reserved
15:0  COUNT
```

---

### 5.1 `COUNT[15:0]`

현재 FTM Counter 값.

Day 5:

```text
0 ~ 999
```

를 빠르게 반복한다.

---

### 5.2 매우 중요한 Write 의미

`CNT`에 값을 쓴다고 그 값으로 Counter가 설정되는 것이 아니다.

RM:

> Writing any value to COUNT updates the counter with its initial value, CNTIN.

즉:

```c
FTM_CNT = 1234;
```

의 의미는:

```text
CNT = 1234   X

CNT = CNTIN  O
```

이다.

---

### 5.3 Day 5

```text
CNTIN = 0
```

이므로:

```c
IP_FTM0->CNT = 0u;
```

은 Counter를 0으로 초기화한다.

하지만 실제로는 `0`이라는 Write 값 자체가 중요한 것이 아니라:

```text
CNT Write Event
→ CNTIN Load
```

가 중요하다.

---

### 5.4 잘못 사용하면

Main Loop에서 CNT를 반복 Write하면:

```text
0 → 1 → 2
Reset
0 → 1
Reset
...
```

처럼 작은 값에서 계속 초기화될 수 있다.

---

### 5.5 Debugger

Run 중 1 MHz Counter를 Watch 창이 실시간으로 모든 Count를 따라갈 수 없다.

따라서:

```text
154
823
41
992
...
```

처럼 Refresh마다 임의 위치가 보이는 것이 정상이다.

---

## 6. `FTM_MOD` — Modulo

Offset:

```text
0x08
```

Reset:

```text
0
```

Field:

```text
31:16 Reserved
15:0  MOD
```

---

### 6.1 역할

Counter의 최종값을 설정한다.

Up Counting:

```text
CNTIN → ... → MOD
              ↓
            CNTIN
```

Day 5:

```text
CNTIN=0
MOD=999
```

따라서:

```text
0~999
= 1000 Count
```

---

### 6.2 Period

Up Counting:

```text
Period Count
= MOD - CNTIN + 1
```

Day 5:

```text
999 - 0 + 1
= 1000
```

Counter Clock 1 MHz:

```text
Period = 1 ms
Frequency = 1 kHz
```

---

### 6.3 Write Buffer

MOD Write는 Write Buffer를 사용한다.

실제 Active MOD 값으로 언제 옮겨지는지는:

```text
FTMEN
Synchronization
Reload / Loading Point
```

설정에 영향을 받는다.

기본 초기화에서는 Counter를 정지시킨 상태에서 설정하므로 동작을 단순하게 만들 수 있다.

---

### 6.4 RM 초기화 주의

RM은 첫 Overflow 시점의 혼동을 피하기 위해:

```text
CNT를 Write하여 Counter 초기화
→ MOD 설정
```

순서를 언급한다.

CNTIN을 0이 아닌 값으로 사용할 경우 초기화 순서를 더 엄격히 지켜야 한다.

---

### 6.5 Day 5 Raw

```text
999 decimal
= 0x03E7
```

따라서:

```text
FTM_MOD = 0x000003E7
```

---

## 7. `FTM_CnSC` — Channel n Status And Control

Offset:

```text
C0SC = 0x0C
C1SC = 0x14
...
CnSC = 0x0C + 8*n
```

Reset:

```text
0
```

---

### 7.1 전체 Field

```text
31:11 Reserved

10 CHOV
 9 CHIS
 8 TRIGMODE
 7 CHF
 6 CHIE
 5 MSB
 4 MSA
 3 ELSB
 2 ELSA
 1 ICRST
 0 DMA
```

---

### 7.2 `CHOV[10]` — Channel Output Value

Read Status.

Output Mode에서 FTM 내부 Channel의 최종 Output 값을 나타낸다.

```text
0 → Channel Output 0
1 → Channel Output 1
```

Input Mode에서는 무시해야 한다.

### Debug 주의

PWM 실행 중 CHOV는 시간에 따라 0/1이 바뀔 수 있다.

따라서 C1SC Raw Value를 읽으면 Control Bit 외에 CHOV가 섞일 수 있다.

---

### 7.3 `CHIS[9]` — Channel Input State

Input Mode에서 FTM이 내부적으로 인식한 Channel Input 상태.

Input은:

```text
Physical Pin
→ Double Sampling / Filter
→ CHIS
```

순서로 반영된다.

Output Mode에서는 무시.

---

### 7.4 `TRIGMODE[8]`

Write Protected.

EPWM / CPWM에서 Channel Match가 발생할 때:

```text
0 → Normal PWM Output
1 → 1 FTM Clock 폭 Trigger Pulse 생성
```

Day 5 LED PWM:

```text
0
```

Advanced Trigger 기능은 PWM/Synchronization Reference에서 다시 다룬다.

---

### 7.5 `CHF[7]` — Channel Flag

Hardware가 Channel Event 발생 시 Set한다.

Input Capture:

```text
선택 Edge Capture
→ CHF=1
```

Output Compare:

```text
CNT==CnV
→ CHF=1
```

PWM:

```text
Channel Match
→ CHF=1
```

### Clear 방식

W1C가 아니다.

```text
1. CHF=1인 상태에서 CnSC Read
2. CHF에 0 Write
```

Writing 1 has no effect.

새 Event가 Read와 Write 사이에 발생하면 Flag가 유지되어 Event 손실을 방지한다.

### Day 5 Debug

CH1 PWM은 계속 Match하므로 `CHF`를 Clear하지 않으면:

```text
CHF=1
```

로 남을 수 있다.

따라서 초기 설정 `C1SC=0x28`을 썼더라도 Run 중 Raw 값은 `0x28`과 다를 수 있다.

예:

```text
0x28 + CHF(0x80)
= 0xA8
```

여기에 CHOV가 1인 순간이면 bit10까지 보일 수 있다.

즉 **실행 중 C1SC 전체 Raw Value를 정확히 0x28로 기대하면 안 된다.**

Control Field만 분리해서 확인한다.

---

### 7.6 `CHIE[6]` — Channel Interrupt Enable

기본 의미:

```text
0 → Channel Interrupt Disabled
1 → Channel Event Flag가 Set되면 Interrupt 경로 Enable
```

하지만 S32K144의 DMA 기능에서는 `DMA` Bit와 조합 의미가 있으므로 단순히 CPU Interrupt Bit라고만 기억하지 않는다.

Day 5:

```text
0
```

---

### 7.7 `MSB:MSA[5:4]` — Mode Select

독립 Channel의 기본 해석:

```text
00 → Input Capture
01 → Output Compare
1X → PWM 계열
```

하지만 최종 Mode는 이것만으로 결정되지 않는다.

함께 봐야 하는 항목:

```text
DECAPEN
MCOMBINE
COMBINE
CPWMS
MSB:MSA
ELSB:ELSA
```

---

### 7.8 `ELSB:ELSA[3:2]` — Edge / Level Select

가장 주의할 Field.

Mode별 의미가 달라진다.

### Input Capture (`MS=00`)

| ELS | 의미 |
|---|---|
| `00` | Capture Disabled |
| `01` | Rising |
| `10` | Falling |
| `11` | Both |

### Output Compare (`MS=01`)

| ELS | Match 시 |
|---|---|
| `00` | Output 변화 없음 |
| `01` | Toggle |
| `10` | Clear |
| `11` | Set |

### Edge-Aligned PWM

RM Table 38-5 기준:

```text
ELS=10
→ High-true
→ Counter Overflow에서 HIGH
→ Match에서 LOW

ELS=X1
→ Low-true
→ Counter Overflow에서 LOW
→ Match에서 HIGH
```

---

### 7.9 Cookbook와 RM 문서 충돌 — 반드시 기록

Cookbook Rev.5는:

```c
CnSC = 0x28;
```

에 대해:

```text
ELSB:ELSA=10
→ low true
```

라고 주석한다.

그러나 S32K144 RM Table 38-5 및 EPWM 설명은:

```text
ELSB:ELSA=10
→ High-true
```

로 정의한다.

RM은 더 구체적으로:

```text
Period 시작(CNTIN load) → Output HIGH
CNT == CnV             → Output LOW
```

라고 설명한다.

따라서 Living Reference의 현재 판단:

```text
Hardware 의미 판단:
Reference Manual 정의를 우선
→ 10 = High-true

Cookbook:
주석/표의 polarity 설명에 충돌 존재

최종 Day 5:
보드 파형/LED 결과도 함께 검증하여 기록
```

이 충돌은 삭제하지 않고 이력으로 유지한다.

---

### 7.10 `ICRST[1]`

Write Protected.

Input Capture Event 발생 시 Counter Reset 여부.

```text
0 → Capture해도 Counter 계속 진행
1 → 선택된 Input Capture Event에서 Counter를 CNTIN으로 Reset
```

Day 5 PWM Output:

```text
0
```

Input Capture 주기 측정에서 유용하지만 같은 FTM의 공통 Counter를 Reset하므로 다른 Channel에도 영향을 줄 수 있다.

---

### 7.11 `DMA[0]`

Channel DMA 기능 Enable.

```text
0 → DMA Disable
1 → DMA Enable
```

단 실제 S32K144 DMA Request 생성 조건은 `CHIE`와 조합해서 확인해야 한다.

제공된 FTM source analysis에서는 `DMA=1, CHIE=1` 조합이 DMA Request 생성과 연관된 것으로 정리되어 있다. 현재 Rev.14.2와 실제 RTD/DMAMUX 경로 직접 대조가 끝나기 전까지는 `OPEN-007` 범위로 유지한다.

---

### 7.12 Day 5 C1SC

의도한 Control Bit:

```text
MSB  = 1
MSA  = 0
ELSB = 1
ELSA = 0

TRIGMODE=0
CHIE=0
ICRST=0
DMA=0
```

Control Write 값:

```text
0x28
```

단 실행 중:

```text
CHF
CHOV
```

같은 Status Bit가 반영되므로 전체 Readback Raw Value는 달라질 수 있다.

---

## 8. `FTM_CnV` — Channel n Value

Offset:

```text
C0V = 0x10
C1V = 0x18
...
CnV = 0x10 + 8*n
```

Reset:

```text
0
```

Field:

```text
31:16 Reserved
15:0  VAL
```

---

### 8.1 `VAL[15:0]`

Mode에 따라 역할이 완전히 달라진다.

### Input Mode

```text
Captured FTM Counter Value
```

External Event가 발생하면 Hardware가 CNT를 CnV에 저장한다.

Input Capture / Capture Test / Dual Edge Capture Mode에서 Software Write는 무시된다.

### Output Mode

```text
Match Value
```

CPU가 Compare 기준값을 넣는다.

---

### 8.2 Write Buffer

Output Mode의 CnV Write는 Write Buffer를 사용한다.

실제 Active CnV 업데이트 Timing은 Synchronization / FTMEN 등과 연관된다.

단순 Day 5 초기화는 Counter가 멈춰 있는 상태에서 값을 넣어 복잡성을 줄인다.

Runtime Duty 변경은 해당 Buffer Update 규칙을 따르므로 PWM/Synchronization Reference에서 자세히 다룬다.

---

### 8.3 Day 5 C1V

| LED 밝기 | C1V decimal | Hex |
|---:|---:|---:|
| 0% | 1000 | `0x03E8` |
| 25% | 750 | `0x02EE` |
| 50% | 500 | `0x01F4` |
| 75% | 250 | `0x00FA` |
| 100% | 0 | `0x0000` |

Active-Low LED 때문에 실제 밝기 순서와 High Duty가 반대다.

---

### 8.4 EPWM 경계값

RM EPWM 설명:

```text
CnV = 0
→ 0% duty EPWM
→ CHnF not set by match

CnV > MOD
→ 100% duty EPWM
→ CHnF not set
```

Day 5:

```text
MOD=999

C1V=0
→ 0% High

C1V=1000
→ 100% High
```

Green LED는 Active-Low이므로 실제 LED 밝기는 반대.

---

## 9. `FTM_CNTIN` — Counter Initial Value

Offset:

```text
0x4C
```

Reset:

```text
0
```

Field:

```text
31:16 Reserved
15:0  INIT
```

---

### 9.1 역할

Counter가 Reset 또는 Reload될 때의 Initial Value.

Day 5:

```text
CNTIN=0
```

---

### 9.2 Write Buffer

CNTIN Write도 Buffer를 사용한다.

---

### 9.3 최초 Clock 선택 시 중요한 규칙

RM은 처음 `CLKS`를 non-zero로 설정하면 FTM Counter가 기본적으로 `0x0000`에서 시작한다고 설명한다.

CNTIN을 0이 아닌 값으로 시작시키려면 첫 Clock 선택 전에:

```text
1. CNTIN에 원하는 값 Write
2. CNT에 아무 값 Write
   → Counter를 CNTIN으로 초기화
3. CLKS non-zero
```

순서를 사용한다.

Day 5는 CNTIN=0이라서 결과적으로 차이가 보이지 않지만 이 초기화 규칙은 반드시 기록한다.

---

## 10. `FTM_STATUS` — Capture And Compare Status

Offset:

```text
0x50
```

Reset:

```text
0
```

Field:

```text
31:8 Reserved
7 CH7F
6 CH6F
5 CH5F
4 CH4F
3 CH3F
2 CH2F
1 CH1F
0 CH0F
```

---

### 10.1 역할

각 Channel `CnSC.CHF`를 한 Register에 Mirror한다.

```text
STATUS.CH0F ↔ C0SC.CHF
STATUS.CH1F ↔ C1SC.CHF
...
```

목적:

> 8개 CnSC를 하나씩 읽지 않고 한 번의 STATUS Read로 모든 Channel Event를 확인.

---

### 10.2 Encoding

각 CHnF:

```text
0 → Channel Event 없음
1 → Channel Event 발생
```

---

### 10.3 Clear

RM:

```text
STATUS Read while CHnF=1
→ CHnF bit에 0 Write
```

모든 Channel Flag를 Clear하려면:

```text
STATUS Read
→ 0x00 Write
```

Writing 1 has no effect.

새 Event가 Read/Write 사이에 들어오면 해당 Flag가 유지되어 Event 손실을 방지한다.

---

### 10.4 Day 5

CH1 PWM Match가 반복되므로 CH1F가 Set될 수 있다.

Interrupt를 사용하지 않아도 Event Flag 자체는 발생 가능하다.

따라서:

```text
STATUS bit1 = 1
```

이 보인다고 Error가 아니다.

---

## 11. `FTM_MODE` — Features Mode Selection

Offset:

```text
0x54
```

Reset:

```text
0x00000004
```

중요:

> Reset 후 `WPDIS=1`이다.

즉 기본 Reset 상태에서 Write Protection이 Disabled 상태다.

---

### 11.1 전체 Field

```text
31:8 Reserved

7   FAULTIE
6:5 FAULTM
4   CAPTEST
3   PWMSYNC
2   WPDIS
1   INIT
0   FTMEN
```

---

### 11.2 `FAULTIE[7]`

Fault Control Interrupt Enable.

```text
0 → Fault Interrupt Disabled
1 → Fault가 감지되고 Fault Control이 Enable되어 있으면 Interrupt Enable
```

Day 5:

```text
0
```

---

### 11.3 `FAULTM[6:5]`

Fault Control Mode.

Write Protected.

| FAULTM | 의미 |
|---|---|
| `00` | Fault Control Disabled |
| `01` | Even Channel만, Manual Clear |
| `10` | All Channel, Manual Clear |
| `11` | All Channel, Automatic Clear |

Day 5:

```text
00
```

Motor Control / Fail-Safe PWM에서 중요하다.

---

### 11.4 `CAPTEST[4]`

Capture Test Mode Enable.

Write Protected.

```text
0 → Capture Test Disabled
1 → Capture Test Enabled
```

Day 5:

```text
0
```

---

### 11.5 `PWMSYNC[3]`

PWM Synchronization Mode.

`SYNCMODE=0`일 때 MOD/CnV/OUTMASK/Counter Synchronization에 사용할 Trigger 종류를 제한한다.

```text
0 → SW/HW Trigger 사용에 제한 없음
1 → MOD/CnV는 SW Trigger,
    OUTMASK/Counter Sync는 HW Trigger 사용
```

Day 5 기본 실습에서는 Advanced Synchronization을 적극 사용하지 않는다.

PWM/Synchronization Reference에서 `SYNC/SYNCONF`와 함께 다시 정리한다.

---

### 11.6 `WPDIS[2]` — Write Protection Disable

```text
0 → Write Protection Enabled
1 → Write Protection Disabled
```

이름이 이중 부정이므로 주의.

```text
WPDIS=1
→ 보호를 끔
→ Write Protected Field 변경 가능
```

### Reset

```text
1
```

즉 MODE Reset Value가:

```text
0x00000004
```

인 이유다.

### Day 5 코드

```c
IP_FTM0->MODE |= FTM_MODE_WPDIS_MASK;
```

는 fresh-reset 상태에서는 결과적으로 기존 1을 다시 1로 만드는 동작이므로 **실질적으로 중복**이다.

하지만 다른 코드가 Write Protection을 Enable했을 가능성이 있는 프로젝트에서는 명시적으로 상태를 확인할 의미가 있다.

### 특수 Write 동작

RM은 WPDIS가 단순 R/W Bit가 아니며 WPEN과 연계된 Set/Clear 절차를 정의한다.

PWM/Synchronization Reference Write Protection 관련 Register와 함께 추가 정리한다.

---

### 11.7 `INIT[1]`

Write-only command 성격.

`1`을 Write하면 각 Channel Output을 `OUTINIT` Register의 대응 Bit 상태로 초기화한다.

```text
Write 1 → Channel Output 초기화
Write 0 → 효과 없음
Read    → 항상 0
```

Day 5:

직접 사용하지 않는다.

---

### 11.8 `FTMEN[0]`

FTM Enable.

Write Protected.

RM 정의:

```text
0 → TPM compatibility.
    Free-running counter and synchronization compatible with TPM.

1 → Free-running counter and synchronization behavior가 TPM과 다름.
```

이 Bit를:

```text
FTMEN=0 → FTM OFF
```

라고 이해하면 틀린다.

Module 자체를 Disable하는 Bit가 아니다.

### Day 5

```text
FTMEN=0
```

유지.

기본 PWM에 필요한 모든 기능이 꺼지는 것이 아니라,
Free-running/Synchronization 규칙을 TPM-compatible 방식으로 유지한다.

Advanced Synchronization은 PWM/Synchronization Reference에서 상세 설명한다.

---

### 11.9 Day 5 MODE Raw

Reset:

```text
WPDIS=1
→ 0x00000004
```

현재 Day 5도 다른 MODE Bit를 건드리지 않으므로:

```text
MODE ≈ 0x00000004
```

가 기본 기대값이다.

---

## 12. Day 5 Register Snapshot — 기대값

아래 값은 **Configuration 기준**이다.

Status Flag는 Hardware가 실행 중 바꿀 수 있으므로 Raw Readback이 달라질 수 있다.

| Register | 설정/기대 |
|---|---|
| `MODE` | `0x00000004` |
| `CNTIN` | `0x00000000` |
| `MOD` | `0x000003E7` |
| `SC` 시작 전 Control | `0x00020003` |
| `SC` 시작 후 Control | `0x0002001B` |
| `C1SC` Control Write | `0x00000028` |
| `C1V` Level 0 | `0x000003E8` |
| `C1V` Level 1 | `0x000002EE` |
| `C1V` Level 2 | `0x000001F4` |
| `C1V` Level 3 | `0x000000FA` |
| `C1V` Level 4 | `0x00000000` |

---

## 13. Debugger에서 Raw Value를 그대로 비교하면 안 되는 이유

FTM Register에는 Configuration Bit와 Hardware Status Bit가 함께 들어 있다.

예:

```text
SC
Control:
PWMEN1 / CLKS / PS

Status:
TOF / RF
```

따라서:

```text
설정 직후 SC = 0x0002001B
```

이어도 1 ms 후 TOF가 Set되면:

```text
SC = 0x0002021B
```

같이 보일 수 있다.

`C1SC`도 마찬가지:

```text
Control:
MS / ELS / CHIE / DMA ...

Status:
CHF / CHOV / CHIS
```

따라서 Debugging은:

```text
raw == expected
```

만 보지 말고:

```text
각 Field를 Mask/Shift해서 확인
```

해야 한다.

---

## 14. Day 5에서 실제 확인할 Field

### FTM_SC

```text
PWMEN1 = 1
CPWMS  = 0
CLKS   = 3
PS     = 3
TOIE   = 0
RIE    = 0

TOF는 실행 후 1일 수 있음
```

### FTM_CNT

```text
0~999 변화
```

### FTM_MOD

```text
999
```

### FTM_C1SC

```text
MSB=1
MSA=0
ELSB=1
ELSA=0
TRIGMODE=0
CHIE=0
ICRST=0
DMA=0

CHF/CHOV는 실행 중 변할 수 있음
```

### FTM_C1V

Button에 따라:

```text
1000 → 750 → 500 → 250 → 0
```

### FTM_CNTIN

```text
0
```

### FTM_STATUS

```text
CH1F가 1일 수 있음
```

### FTM_MODE

```text
WPDIS=1
FTMEN=0
FAULTM=00
```

---

## 15. Register 간 의존 관계

```text
MODE.WPDIS
    ↓
SC.CPWMS / CLKS / PS 같은 Write-Protected Field 변경 가능
CnSC의 여러 Mode Field 변경 가능
MODE.FTMEN 변경 가능
```

```text
SC.CLKS
    ↓
Counter Clock Source
```

```text
SC.PS
    ↓
Counter Tick
```

```text
CNTIN + MOD
    ↓
Counter 범위 / Period
```

```text
CPWMS + COMBINE 계열 + CnSC.MS/ELS
    ↓
Channel Mode
```

```text
CnV
    ↓
Output Mode: Compare Value
Input Mode: Captured Counter Value
```

```text
Channel Event
    ↓
CnSC.CHF
    ↓
STATUS.CHnF Mirror
```

---

## 16. 잘못 설정했을 때 대표 증상

### `PWMEN1=0`

```text
CNT 정상
MOD 정상
C1V 정상
그러나 Output 없음
```

### `CLKS=0`

```text
CNT 정지
PWM 정지
```

### `PS` 오류

```text
PWM 주파수 계산값과 실제값 불일치
```

### `CPWMS=1` 실수

```text
Up-Down Counting
→ 예상 주기 변화
```

### `MOD` 오류

```text
Period/Frequency 오류
```

### `CnSC MS/ELS` 오류

```text
Input Capture / Output Compare / PWM Mode가 달라짐
출력 극성/동작이 달라짐
```

### `C1V` 오류

```text
Duty 오류
0%/100% 경계 오류
```

### `CNT` 반복 Write

```text
Counter 계속 CNTIN으로 Reset
```

### `CNTIN` non-zero인데 초기화 순서 오류

```text
첫 Clock Start 시 기대와 다른 0 기반 시작 가능
```

### `WPDIS=0`

```text
Write-Protected Field 변경이 반영되지 않음
```

---

## 17. Cookbook / RM / Current RTD 비교

| 항목 | Cookbook | RM Hardware | 현재 RTD |
|---|---|---|---|
| Instance | `FTM0` | FTM0 | `IP_FTM0` Build 확인 |
| SC | `FTM0->SC` | offset `0x00` | `IP_FTM0->SC` Build 확인 |
| CNT | `FTM0->CNT` | `0x04` | `IP_FTM0->CNT` Build 확인 |
| MOD | `FTM0->MOD` | `0x08` | `IP_FTM0->MOD` Build 확인 |
| C1SC | `CONTROLS[1].CnSC` | `0x14` | 정식 Channel member 미확정, offset 접근 Board Run 확인 |
| C1V | `CONTROLS[1].CnV` | `0x18` | 정식 Channel member 미확정, offset 접근 Board Run 확인 |
| CNTIN | `FTM0->CNTIN` | `0x4C` | 현재 검증 코드에서 직접 사용하지 않음 |
| STATUS | `FTM0->STATUS` | `0x50` | 현재 검증 코드에서 직접 사용하지 않음 |
| MODE | `FTM0->MODE` | `0x54` | `IP_FTM0->MODE` Build 확인 |
| CnSC Mask | `FTM_CnSC_*` | Field 의미는 RM 기준 | `FTM_CSC_*` branch 또는 raw `0x28` 중 실제 선택 branch 미확정 |

현재 코드가 직접 사용한 RTD symbol/member와 실제 선택된 호환 Preprocessor branch를 구분한다. 미확정 항목은 `OPEN-007`에서 추적한다.

---

## 18. 문서 충돌 Register

현재 확인된 주요 충돌:

### CnSC `ELSB:ELSA=10` EPWM Polarity

Cookbook Rev.5:

```text
low true
```

S32K144 RM:

```text
high true
```

현재 Living Reference 판정:

```text
RM 우선
+
실제 Board 검증 결과 추가 예정
```

---

## 19. 소스 우선순위

이 문서에서 의미 판단 우선순위:

```text
1. 실제 S32K144 Part
2. S32K144 Reference Manual
3. 최신 Data Sheet / Errata
4. 현재 RTD Header
5. EVB Schematic
6. Cookbook
7. 현재 실습 코드
```

단 업로드된 RM은 `Rev.1 Draft H, 02/2016`이므로
최종 제품 설계 수준에서는 최신 공식 RM/Errata 재검증이 필요하다.

---


## 20. Source Map

| 항목 | Reference |
|---|---|
| FTM Memory Map | RM Ch.38 §38.4.1, pp.800~802 |
| `FTM_SC` | §38.4.3, pp.803~806 |
| `FTM_CNT` | §38.4.4, p.806 |
| `FTM_MOD` | §38.4.5, p.807 |
| `FTM_CnSC` | §38.4.6, pp.808~810 |
| `FTM_CnV` | §38.4.7, p.810 |
| `FTM_CNTIN` | §38.4.8, p.811 |
| `FTM_STATUS` | §38.4.9, pp.811~812 |
| `FTM_MODE` | §38.4.10, pp.813~815 |
| Channel Mode Table | §38.5.4, Table 38-5, pp.857~858 |
| EPWM High/Low True | §38.5.7, pp.864~866 |
| Cookbook FTM Example | Cookbook Rev.5 §2.5, pp.23~28 |

