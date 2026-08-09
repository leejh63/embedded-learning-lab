---
title: S32K144 FTM PWM Button Brightness Control Lab
document_type: lab
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
verification:
  document_checked: false
  code_tested: true
  register_checked: false
  hardware_tested: true
  measured: false
  fault_tested: false
last_verified: 2026-08-09
---

# S32K144 FTM PWM Button Brightness Control Lab

S32K144 FTM0 Channel 1을 이용해 PTD16의 Green LED에 약 1 kHz PWM을 출력하고, SW2(PTC12)를 누를 때마다 LED 밝기를 5단계로 변경한다.

이 실습의 핵심은 CPU가 LED Pin을 주기적으로 직접 토글하는 것이 아니라, CPU는 FTM의 Compare 값만 변경하고 **FTM Hardware가 Counter와 Compare Logic을 이용해 PWM을 계속 생성한다**는 점을 확인하는 것이다.

```text
SW2 / PTC12
    ↓
GPIO Input
    ↓
CPU: brightness level 변경
    ↓
FTM0 C1V 갱신
    ↓
FTM0 Hardware PWM
    ↓
PTD16 ALT2 / FTM0_CH1
    ↓
Active-Low Green LED
```

현재 Example은 실제 S32DS 프로젝트에서 Build되고 S32K144EVB-Q100에서 버튼 기반 5단계 밝기 변경이 정상 동작한 코드다. 다만 Debugger Register Snapshot과 Oscilloscope/Logic Analyzer 파형은 아직 기록하지 않았다.

## 관련 문서

- [FTM Counter, Channel and PWM](../../curriculum/s32k144/ftm/ftm-counter-channel-and-pwm.md)
- [FTM Input Capture, Output Compare and Events](../../curriculum/s32k144/ftm/ftm-input-capture-output-compare-and-events.md)
- [Clock Sources and Oscillators](../../curriculum/s32k144/clock/clock-sources-and-oscillators.md)
- [SPLL, Clock Tree and Clock Domains](../../curriculum/s32k144/clock/spll-clock-tree-and-clock-domains.md)
- [GPIO Pin Control과 Register 구조](../../curriculum/s32k144/gpio/gpio-registers-and-pin-control.md)
- [실행 코드](../../examples/s32k144/ftm-pwm-button-brightness-control/main.c)
- [Example 설명](../../examples/s32k144/ftm-pwm-button-brightness-control/README.md)
- [FTM Core Registers](../../curriculum/s32k144/register-reference/ftm-core-registers.md)
- [FTM PWM / Synchronization / Output Registers](../../curriculum/s32k144/register-reference/ftm-pwm-sync-output-registers.md)
- [FTM Document Index](../../references/s32k144-ftm-document-index.md)

---

## 1. 실습 목표

실습 후 다음 항목을 설명하고 확인할 수 있어야 한다.

1. FTM Functional Clock과 Counter Clock의 차이
2. `SC.CLKS`와 `SC.PS`가 Counter Clock을 결정하는 방식
3. `MOD`가 PWM Period를 결정하는 방식
4. `C1V`가 PWM Compare 시점을 결정하는 방식
5. PTD16의 PORT MUX가 GPIO가 아니라 FTM0_CH1로 설정되는 이유
6. Active-Low LED에서 FTM High Duty와 실제 LED 밝기의 관계
7. CPU가 Button Release를 기다리는 동안에도 PWM이 계속 출력되는 이유
8. Build/Board 동작 확인과 Register/파형 측정 검증을 구분하는 방법

---

## 2. 대상 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| Button | SW2 / PTC12 |
| PWM Output | PTD16 / FTM0_CH1 |
| FTM Instance | FTM0 |
| Channel | CH1 |
| Functional Clock | SOSCDIV1_CLK 8 MHz 경로 |
| Prescaler | /8 |
| 계산상 Counter Clock | 1 MHz |
| `MOD` | 999 |
| 계산상 PWM Frequency | 약 1 kHz |

현재 저장소의 S32K144 공식 문서 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2다. Day 5 자료에서 FTM Field-level 직접 대조가 완료된 범위와 Rev.14.2 재대조 상태는 후속 Register Living Reference에서 별도로 추적한다.

---

## 3. Cookbook 실습에서 변경한 부분

S32K1xx Cookbook의 `Timed I/O (FTM)` 예제는 하나의 FTM0 Counter를 공유하면서 Output Compare, PWM, Input Capture를 함께 사용한다.

이번 실습에서는 FTM0_CH1 PWM만 중심으로 단순화하고 Button 입력을 추가했다.

| 항목 | Cookbook 예제 | 이번 실습 |
|---|---:|---:|
| FTM Functional Clock | 8 MHz | 8 MHz |
| Prescaler | /128 | /8 |
| Counter Clock | 62.5 kHz | 계산상 1 MHz |
| Counter Tick | 16 us | 계산상 1 us |
| `MOD` | 62499 | 999 |
| PWM Period | 1 s | 계산상 1 ms |
| PWM Frequency | 1 Hz | 계산상 약 1 kHz |
| PWM Channel | CH1 | CH1 |
| PWM Pin | PTD16 | PTD16 |
| 추가 FTM 기능 | OC + PWM + IC | PWM 중심 |
| Button | 없음 | SW2 / PTC12 |

---

## 4. Clock와 PWM 계산

### 4.1 FTM Functional Clock

이번 구현은 FTM0의 PCC Clock Source로 SOSCDIV1 8 MHz 경로를 사용한다.

```text
SOSC 8 MHz
   ↓
SOSCDIV1_CLK
   ↓
PCC FTM0 PCS
   ↓
FTM0 Functional Clock
```

### 4.2 Counter Clock

FTM Prescaler는 `/8`이다.

```text
8 MHz / 8 = 1 MHz
```

따라서 계산상 Counter 1 count는 1 us다.

### 4.3 Period

```text
CNT = 0 ... 999
```

총 1000 count이므로:

```text
1000 count × 1 us = 1000 us = 1 ms
```

따라서 계산상 PWM Frequency는:

```text
1 / 1 ms = 1 kHz
```

이 값은 Clock/Register 설정에서 계산한 값이며, 현재 Oscilloscope로 직접 측정한 주파수 기록은 없다.

---

## 5. Pin 설정

### 5.1 SW2 — PTC12

Button 입력 경로:

```text
PCC PORTC Clock Enable
        ↓
PORTC PCR12 MUX = GPIO
        ↓
PTC PDDR bit12 = 0
        ↓
PTC PDIR bit12 Read
```

현재 실습에서는:

```text
Released = 0
Pressed  = 1
```

으로 처리하며 실제 Board에서 Button 입력이 정상 동작했다.

### 5.2 Green LED — PTD16

PTD16은 GPIO Output으로 직접 토글하지 않는다.

```text
PCC PORTD Clock Enable
        ↓
PORTD PCR16 MUX = ALT2
        ↓
FTM0_CH1 Hardware Output
        ↓
PTD16
```

실제 Board에서 이 Pin Mapping으로 PWM 밝기 제어가 정상 동작했다.

---

## 6. FTM0 초기화 순서

초기화는 Counter가 정지된 상태에서 설정을 완료한 뒤 마지막에 시작하도록 구성한다.

```text
1. WDOG Disable

2. SOSC 8 MHz 초기화
3. SPLL 160 MHz 초기화
4. Normal RUN Core 80 MHz 전환

5. PORTC Clock Enable
6. PTC12 GPIO Input 설정

7. PORTD Clock Enable
8. PTD16 ALT2 / FTM0_CH1 설정

9. FTM0 PCC Clock Gate Disable
10. FTM0 Functional Clock = SOSCDIV1 선택
11. FTM0 PCC Clock Gate Enable

12. FTM Write Protection Disable
13. Counter Stop 상태에서 SC Prescaler/PWM Output 설정
14. MOD = 999
15. CH1 Edge-Aligned PWM Mode 설정
16. C1V 초기값 설정
17. CNT Reset
18. 마지막에 CLKS 설정 → Counter Start
```

초기화 도중 Counter를 먼저 실행하면 Channel Mode, `MOD`, `C1V`, Pin MUX가 완성되기 전에 예상하지 않은 출력이 발생할 수 있으므로 마지막에 Counter를 시작한다.

---

## 7. Channel 1 PWM Mode

현재 코드에서 Channel 1 Control은 다음 의미를 사용한다.

```text
MSB:MSA   = 10
ELSB:ELSA = 10
```

사용되는 Raw 의미값은:

```text
C1SC = 0x28
```

이다.

코드는 현재 Header가 제공하는 Mask가 있으면 Mask 조합을 사용하고, 그렇지 않으면 동일한 의미의 `0x28`을 사용하도록 작성되어 있다. 실제 Build가 성공했지만 어느 Preprocessor branch가 선택되었는지는 아직 기록하지 않았다.

---

## 8. Active-Low LED와 Duty

S32K144EVB Green LED는 MCU Pin이 LOW일 때 켜지는 Active-Low 구조다.

```text
FTM Output HIGH → PTD16 HIGH → LED OFF
FTM Output LOW  → PTD16 LOW  → LED ON
```

따라서 FTM High Duty와 LED 밝기는 반대 방향으로 변한다.

```text
FTM High Duty 증가
→ LED OFF 시간 증가
→ LED 밝기 감소
```

`MOD=999`에서 실습에 사용하는 값은 다음과 같다.

| 밝기 Level | LED 목표 밝기 | FTM High Duty 개념값 | `C1V` |
|---:|---:|---:|---:|
| 0 | 0% | 100% | 1000 |
| 1 | 25% | 75% | 750 |
| 2 | 50% | 50% | 500 |
| 3 | 75% | 25% | 250 |
| 4 | 100% | 0% | 0 |

실제 Board에서는 이 순서로 LED 밝기가 변화하는 것이 확인되었다. 다만 25/50/75%의 전기적 Duty가 정확히 일치하는지는 아직 파형으로 측정하지 않았다.

---

## 9. Button 처리와 Debounce

기계식 Button Bounce를 줄이기 위해 간단한 Blocking Software Delay를 사용한다.

```text
SW2 Press 감지
    ↓
Software Delay
    ↓
여전히 Pressed인지 확인
    ↓
Brightness Level +1
    ↓
C1V 변경
    ↓
Button Release까지 대기
    ↓
Release Delay
```

이 구현은 기본 FTM PWM 기능을 확인하기 위한 단순 구조다. 정확한 Debounce 시간 기반 구현이나 Short/Long Press 기능은 LPIT/SysTick 등의 Time Base를 사용하는 State Machine으로 분리하는 것이 적절하다.

### Hardware 독립 동작 확인 포인트

Button을 누른 상태에서는 CPU가 다음 Loop에서 Release를 기다린다.

```c
while (SW2_Read() != 0u)
{
}
```

그러나 FTM은 Peripheral Hardware이므로 CPU가 이 Loop에 머무는 동안에도 PWM 생성은 계속된다.

```text
CPU → Button Release 대기
FTM → Counter/Compare/PWM 계속 실행
```

이 동작은 실제 Board에서 정상적으로 확인되었다.

---

## 10. 실행 절차

1. S32K144 대상 프로젝트에 Example `main.c`를 적용한다.
2. 현재 프로젝트가 지정된 S32DS/RTD 환경인지 확인한다.
3. Build한다.
4. S32K144EVB-Q100에 Flash/Run한다.
5. 초기 Green LED OFF 상태를 확인한다.
6. SW2를 누를 때마다 밝기가 다음 순서로 변경되는지 확인한다.

```text
0% → 25% → 50% → 75% → 100% → 0%
```

7. Button을 누르고 있는 동안에도 현재 PWM 밝기가 유지되는지 확인한다.
8. Debugger가 가능하면 다음 Register/변수를 관찰한다.

---

## 11. Debugger 확인 계획

### 11.1 PCC FTM0

확인 대상:

```text
CGC = 1
PCS = SOSCDIV1 경로 선택값
```

### 11.2 FTM0 SC

확인 대상:

```text
PS     = /8 encoding
CLKS   = Counter Start 상태
CPWMS  = 0
PWMEN1 = 1
```

### 11.3 Counter / Period

```text
CNT → 실행 중 변화
MOD → 999
```

1 MHz Counter이므로 Debugger Refresh로 `CNT`의 연속 증가를 사람이 순서대로 보는 것은 기대하지 않는다. `0..999` 범위 안에서 변화하는 상태를 확인한다.

### 11.4 Channel 1

```text
C1SC → 0x28 의미
C1V  → 1000 / 750 / 500 / 250 / 0
```

SW2를 누를 때 `C1V`가 단계별로 변하는지 확인한다.

### 11.5 Button

```text
PTC PDIR bit12
Released → 0
Pressed  → 1
```

### 11.6 Debug 변수

```text
g_brightnessLevel
g_currentCnv
g_buttonPressCount
```

---

## 12. 현재 검증 결과

| 검증 항목 | 상태 | 근거 |
|---|---|---|
| Source Compile / Link | PASS | 현재 프로젝트 Build 성공 |
| Flash / Run | PASS | S32K144EVB에서 실행 |
| SW2 입력 | PASS | 실제 Button 동작 |
| PTD16 / FTM0_CH1 Output | PASS | LED PWM 밝기 제어 |
| 5단계 밝기 순환 | PASS | 기능 동작 확인 |
| PWM Hardware 지속 동작 | PASS | Button Release 대기 중 밝기 유지 |
| FTM Register Snapshot | Pending | 별도 기록 없음 |
| 1 kHz 주파수 실측 | Pending | 계산값만 존재 |
| 25/50/75% Duty 실측 | Pending | 파형 기록 없음 |
| 0%/100% 경계 파형 | Pending | LED 기능 동작만 확인 |
| Rise/Fall Time | Pending | 계측 기록 없음 |

`code_tested: true`, `hardware_tested: true`는 위 기능 수준을 의미한다. `register_checked`와 `measured`는 아직 false다.

---

## 13. 현재 코드에서 확인된 Header/Symbol 범위

Build 성공으로 다음 Header가 현재 프로젝트에서 Resolve되는 것은 확인되었다.

```c
#include <S32K144_GPIO.h>
#include <S32K144_PORT.h>
#include <S32K144_PCC.h>
#include <S32K144_SCG.h>
#include <S32K144_FTM.h>
#include <S32K144_WDOG.h>
```

또한 코드에서 직접 사용한 다음 Peripheral Symbol은 Build/Run 경로에서 사용되었다.

```text
IP_WDOG
IP_SCG
IP_PCC
IP_PORTC
IP_PORTD
IP_PTC
IP_FTM0
```

그러나 다음은 아직 정확한 Header branch를 관찰하지 않았다.

```text
PCC_FTM0_INDEX vs PCC_FLEXTMR0_INDEX
FTM_CSC_MSB_MASK / FTM_CSC_ELSB_MASK vs raw 0x28 fallback
FTM Channel의 정식 struct member 이름
```

기능 동작 성공과 Header 내부의 정확한 선언 형태 확인을 혼합하지 않는다.

---

## 14. 후속 검증

Debugger에서 다음 Snapshot을 실제 값으로 기록한다.

```text
PCC FTM0
FTM0 SC
FTM0 CNT
FTM0 MOD
FTM0 C1SC
FTM0 C1V
FTM0 MODE
PORTD PCR16
PTC PDIR
```

계측 장비를 사용할 수 있을 때 PTD16을 측정한다.

```text
Period
Frequency
High Time
Low Time
Duty
0% / 100% boundary
Rise Time
Fall Time
```

이 측정값이 확보되면 `results/`에 별도 결과 문서를 추가한다. 현재는 계산값과 기능 확인만 있으므로 결과 문서를 생성하지 않는다.

---

## 15. 확장 과제

기본 실습을 유지한 상태에서 다음 순서로 확장할 수 있다.

1. Debugger Register Snapshot 기록
2. Oscilloscope로 1 kHz / Duty 측정
3. Blocking Debounce를 LPIT 기반 Non-blocking State Machine으로 변경
4. Input Capture로 외부 PWM의 Period/Duty 측정
5. FTM Event를 Interrupt 또는 DMA와 연결
6. Center-Aligned PWM과 Edge-Aligned PWM 비교
7. Motor 제어 학습에서 Complementary PWM / Deadtime / Fault 확장
