---
title: S32K144 FTM Counter, Channel and PWM
document_type: concept
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-09
---

# S32K144 FTM Counter, Channel and PWM

S32K144의 FlexTimer Module(FTM)을 **Clock → Counter → Channel Compare → PWM → Pin** 순서로 연결하여 설명한다. 목표는 PWM API 사용법을 외우는 것이 아니라, `SC`, `CNT`, `CNTIN`, `MOD`, `CnSC`, `CnV`가 실제 시간 파형으로 변환되는 과정을 이해하는 것이다.

현재 Day 5 실습에서는 다음 구성을 사용한다.

```text
SOSCDIV1_CLK = 8 MHz
        ↓
PCC FTM0 functional clock selection
        ↓
FTM0 counter source
        ↓
Prescaler /8
        ↓
Counter clock = 1 MHz
        ↓
CNT = 0 ... 999
        ↓
FTM0_CH1 Edge-Aligned PWM
        ↓
PTD16 ALT2
        ↓
S32K144EVB Green LED
```

> 현재 저장소의 공식 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2이다. 업로드된 Day 5 자료에서 FTM Field-level 직접 대조가 수행된 문서는 Rev.13이며, Rev.14.2 FTM 본문 직접 재대조는 아직 남아 있다. 따라서 Register 정의의 최종 검증 상태는 별도 Living Reference에서 추적한다.

## 관련 문서

- [GPIO Pin Control과 Register 구조](../gpio/gpio-registers-and-pin-control.md)
- [Clock Sources and Oscillators](../clock/clock-sources-and-oscillators.md)
- [SPLL, Clock Tree and Clock Domains](../clock/spll-clock-tree-and-clock-domains.md)
- [FTM Input Capture, Output Compare and Events](ftm-input-capture-output-compare-and-events.md)
- [FTM PWM Button Brightness Control Lab](../../../labs/s32k144/ftm-pwm-button-brightness-control.md)
- [FTM PWM Button Brightness Control Example](../../../examples/s32k144/ftm-pwm-button-brightness-control/)
- [FTM Core Registers](../register-reference/ftm-core-registers.md)
- [FTM PWM / Synchronization / Output Registers](../register-reference/ftm-pwm-sync-output-registers.md)
- [FTM Document Index](../../../references/s32k144-ftm-document-index.md)
- [Register Access Fundamentals](../register-reference/register-access-fundamentals.md)

---

## 1. FTM이 담당하는 일

FTM은 16-bit Counter와 여러 Channel Logic을 결합한 Timer Peripheral이다. 대표 기능은 다음과 같다.

- Input Capture
- Output Compare
- Edge-Aligned PWM
- Center-Aligned PWM
- Combined / Complementary PWM
- Deadtime
- Fault Control
- Hardware Trigger
- Interrupt
- DMA request
- Synchronization / Global Load

Day 5에서는 이 중 **Edge-Aligned PWM**을 실제 보드에서 사용했다.

FTM을 단순화하면 다음과 같다.

```text
                 FTM0
┌───────────────────────────────────────┐
│ Functional Clock                     │
│      ↓                                │
│ Counter Source → Prescaler → CNT      │
│                              │         │
│              ┌───────────────┼─────┐   │
│              ↓               ↓     ↓   │
│             CH0             CH1   ...  │
│        Compare/Capture    Compare/PWM  │
└───────────────────────────────────────┘
```

중요한 점은 **Channel마다 독립 Counter가 존재하는 것이 아니라, 같은 FTM Instance의 Channel들이 공통 Counter를 사용한다**는 것이다.

이 특성은 나중에 `ICRST`, Synchronization, Combined Mode를 사용할 때 특히 중요하다.

---

## 2. Digital Pin과 PWM의 관계

### 2.1 Pin에 숫자 `500`이 출력되는 것이 아니다

MCU 내부에서 `CnV = 500`이라고 설정해도 PTD16에 숫자 500이 나타나는 것은 아니다.

```text
CnV = 500
   ↓
FTM Compare 기준값
   ↓
CNT와 비교
   ↓
Output HIGH / LOW 전환 시점 결정
   ↓
Pin에서는 시간에 따른 Digital Voltage 파형으로 관찰
```

즉 PWM은 **숫자를 시간 정보로 변환하는 Hardware 기능**이다.

### 2.2 PWM 25%는 세 번째 전압 상태가 아니다

Digital PWM은 일반적으로 두 Logic 상태만 사용한다.

```text
HIGH / LOW
```

25% Duty는 새로운 중간 전압을 출력한다는 뜻이 아니라 한 Period 중 특정 상태가 유지되는 시간 비율을 뜻한다.

```text
한 Period
|---- HIGH ----|---------------- LOW ----------------|
       25%                       75%
```

LED, Motor, RC Filter 또는 다른 Digital Receiver가 이 시간 비율을 물리적 효과나 데이터로 해석한다.

### 2.3 Pin MUX가 필요하다

PTD16을 FTM0_CH1으로 사용하려면 PORT MUX가 GPIO가 아니라 FTM Alternate Function을 선택해야 한다.

```text
FTM0_CH1 internal output
        ↓
PORTD PCR[16] MUX
        ↓
PTD16 Pad
```

GPIO `PDOR`를 반복 변경해 PWM을 만드는 구조와 달리, FTM PWM에서는 Pin 제어 주체가 FTM Hardware이다.

---

## 3. Module Clock과 Counter Clock은 구분한다

FTM을 이해할 때 가장 먼저 구분해야 하는 것은 다음 두 Clock이다.

```text
FTM Module / Functional Clock
→ Register와 내부 Logic이 동작할 수 있는 기반

FTM Counter Clock
→ CNT가 실제로 증가하거나 감소하는 시간 기준
```

PCC에서 FTM0 Clock Gate를 Enable했다고 해서 Counter가 반드시 시작되는 것은 아니다.

```text
PCC.CGC = 1
SC.CLKS = 0
```

이면 FTM Register 설정은 가능하지만 Counter는 정지된 상태가 될 수 있다.

---

## 4. Counter Clock Source

`SC.CLKS`는 Counter Clock Source를 선택한다.

| `CLKS` | 의미 |
|---|---|
| `00` | Counter clock 없음, Counter 정지 |
| `01` | System clock |
| `10` | Fixed frequency clock |
| `11` | External clock path |

여기서 `External clock`이라는 명칭은 **FTM Module 관점**에서 이해해야 한다. 반드시 보드 밖에서 Pin으로 들어오는 Clock만 뜻하는 것은 아니다.

S32K144에서는 PCC/SIM Clock 경로를 통해 FTM에 공급되는 Clock이 `CLKS=11` 경로로 사용될 수 있다. Day 5 실습은 `SOSCDIV1_CLK = 8 MHz`를 FTM0 Functional Clock으로 선택한다.

```text
Y3 8 MHz Crystal
   ↓
SOSC
   ↓
SOSCDIV1 /1
   ↓
8 MHz
   ↓
PCC FTM0 clock selection
   ↓
FTM0 counter source
```

---

## 5. Prescaler와 최종 Counter Clock

`SC.PS`는 Counter Source를 다시 분주한다.

| `PS` Encoding | Divide |
|---|---:|
| `000` | /1 |
| `001` | /2 |
| `010` | /4 |
| `011` | /8 |
| `100` | /16 |
| `101` | /32 |
| `110` | /64 |
| `111` | /128 |

따라서 다음 표현은 `/3`이라는 뜻이 아니다.

```c
FTM_SC_PS(3u)
```

Raw Encoding `3 = 0b011`이므로 실제 Divide는 `/8`이다.

Day 5 계산:

```text
FTM source = 8 MHz
PS = /8

Counter clock = 1 MHz
1 count = 1 us
```

즉 `PS` Field에는 Divider 숫자 자체가 아니라 **Encoding**이 들어간다.

---

## 6. `CNT`, `CNTIN`, `MOD`

### 6.1 `CNT`

`CNT`는 현재 Counter 상태를 나타낸다.

Up Counting에서는 개념적으로:

```text
CNTIN → CNTIN+1 → ... → MOD → CNTIN → ...
```

Counter 증가 자체는 CPU가 하지 않는다. Counter Clock을 받은 FTM Hardware가 수행한다.

### 6.2 `CNT` Write

S32K144 FTM에서는 `CNT`에 Write하는 동작을 일반 변수 대입처럼 이해하면 안 된다. Day 5에서 사용하는 Counter 초기화 관점에서는 `CNT` Write를 통해 Counter를 `CNTIN` 기준으로 초기화한다.

따라서 Main Loop에서 `CNT`를 계속 Write하면 Counter가 계속 초기화되어 정상적인 Timer 동작을 방해할 수 있다.

### 6.3 `CNTIN`

`CNTIN`은 Counter 시작 기준이다.

Day 5에서는:

```text
CNTIN = 0
```

을 사용한다.

### 6.4 `MOD`

Up Counter에서 `MOD`는 Period의 끝 경계를 정한다.

```text
Period Count = MOD - CNTIN + 1
```

Counter Clock 주기가 `Tcounter`라면:

```text
Tperiod = (MOD - CNTIN + 1) × Tcounter
```

Frequency는:

```text
fPWM = fcounter / (MOD - CNTIN + 1)
```

이다.

Day 5:

```text
fcounter = 1 MHz
CNTIN = 0
MOD = 999

Period Count = 1000
Tperiod = 1000 us = 1 ms
fPWM = 1 kHz
```

`MOD=999`를 999 count라고 해석하면 안 된다. `0`도 하나의 Counter 상태이므로 총 1000 count이다.

---

## 7. Edge-Aligned와 Center-Aligned Counter

### 7.1 Edge-Aligned PWM

`CPWMS=0`에서는 Up Counting을 사용한다.

```text
MOD = 4

0 → 1 → 2 → 3 → 4 → 0 → 1 → ...
```

Period마다 같은 기준점에서 Leading Edge가 정렬되는 PWM을 만들기 쉽다.

### 7.2 Center-Aligned PWM

`CPWMS=1`에서는 Up-Down Counting을 사용한다.

```text
MOD = 4

0 → 1 → 2 → 3 → 4 → 3 → 2 → 1 → 0 → ...
```

개념적인 Period는:

```text
Tperiod = 2 × (MOD - CNTIN) × Tcounter
```

Day 5 LED 실습은 `CPWMS=0`의 Edge-Aligned PWM만 사용한다.

---

## 8. Channel Mode와 `CnV`

같은 `CnV` Register라도 Channel Mode에 따라 의미가 달라진다.

```text
Output Compare / PWM
Software가 CnV 설정
→ CNT와 비교할 Match Value

Input Capture
External Event 발생
→ Hardware가 현재 CNT를 CnV에 저장
```

따라서 `CnV`를 단순히 "Duty Register"라고 외우면 Input Capture를 이해할 수 없다.

---

## 9. Edge-Aligned PWM의 Compare 관계

Day 5에서 사용하는 `CnSC = 0x28` 계열 설정은 Rev.13 FTM EPWM 정의 기준으로 `MSB:MSA=10`, `ELSB:ELSA=10`의 High-true Edge-Aligned PWM으로 해석한다.

High-true EPWM을 단순화하면:

```text
Period 시작
→ Output HIGH

CNT == CnV
→ Output LOW

MOD 도달 후 다음 Period
→ 다시 HIGH
```

`CNTIN=0`일 때 High Pulse Width Count는 개념적으로:

```text
CnV
```

이고 Duty는:

```text
High Duty = CnV / (MOD + 1)
```

예:

```text
MOD = 999
CnV = 500

High Duty = 500 / 1000 = 50%
```

### 9.1 0%와 100% 경계

현재 직접 대조한 Rev.13 기준:

```text
CnV = CNTIN
→ 0% High-true PWM

CnV > MOD
→ 100% High-true PWM
```

Day 5에서는:

```text
CnV = 0
→ 0% High

CnV = 1000
→ 100% High
```

을 사용한다.

> Cookbook Rev.5의 `0x28` 관련 일부 주석은 Low-true로 읽힐 수 있어 Rev.13 정의와 충돌한다. 현재 문서는 Rev.13 Hardware 정의를 채택하고 해당 충돌을 보존한다. Rev.14.2 본문과 실제 파형 측정으로 최종 재검증해야 한다.

---

## 10. Active-Low LED에서는 Duty 해석이 반대다

S32K144EVB Green LED는 Active-Low로 사용된다.

```text
FTM Output HIGH → LED OFF
FTM Output LOW  → LED ON
```

따라서 PWM의 **High Duty**와 LED의 **ON Duty**는 반대 관계가 된다.

| LED 밝기 목표 | LED ON(LOW) | PWM High | `CnV` (`MOD=999`) |
|---:|---:|---:|---:|
| 0% | 0% | 100% | 1000 |
| 25% | 25% | 75% | 750 |
| 50% | 50% | 50% | 500 |
| 75% | 75% | 25% | 250 |
| 100% | 100% | 0% | 0 |

즉 Day 5 코드에서 LED 밝기가 증가할수록 `CnV` 값이 감소하는 것은 오류가 아니다.

---

## 11. Frequency와 Duty를 분리해서 생각한다

현재 구성에서는:

```text
MOD
→ PWM Period / Frequency 결정

CnV
→ Period 내부 Compare 위치 / Duty 결정
```

따라서 `MOD`를 고정하고 `CnV`만 변경하면:

```text
PWM Frequency는 유지
Duty만 변경
```

할 수 있다.

이 구조 덕분에 Button을 눌렀을 때 CPU는 `CnV`만 새 값으로 바꾸고, 이후 HIGH/LOW 파형 반복은 FTM Hardware가 계속 수행한다.

---

## 12. 권장 초기화 흐름

FTM PWM을 직접 Register로 구성할 때는 Counter를 먼저 시작하기보다 필요한 설정을 끝낸 뒤 마지막에 Clock을 공급하는 흐름이 이해하기 쉽다.

```text
1. FTM Clock Source / Gate 준비
2. SC.CLKS=0으로 Counter 정지
3. Write Protection 관련 설정
4. Counter Mode / Prescaler 설정
5. CNTIN / MOD 설정
6. Channel Mode 설정
7. CnV 초기값 설정
8. Output / Polarity 관련 설정
9. Pin MUX 설정
10. CNT 초기화
11. 마지막에 CLKS non-zero → Counter Start
```

Day 5 Verified 코드도 개념적으로 이 순서를 따른다.

---

## 13. CPU와 FTM Hardware의 역할 분리

### CPU가 하는 일

```text
초기화
→ Clock / Mode / MOD / CnV 설정

Button Event
→ 새로운 밝기 Level 계산
→ C1V 갱신
```

### FTM Hardware가 하는 일

```text
Counter Clock 수신
→ CNT 반복 진행
→ CNT와 C1V 비교
→ Channel Output 전환
→ Period마다 자동 반복
```

CPU가 1 us마다 Pin을 HIGH/LOW로 직접 바꾸지 않아도 되는 이유가 여기에 있다.

---

## 14. Day 5 Hardware 흐름

```text
Y3 8 MHz Crystal
        ↓
SOSC
        ↓
SOSCDIV1 = 8 MHz
        ↓
PCC FTM0 Clock Selection / Gate
        ↓
FTM0
        ↓
SC.PS = /8
        ↓
Counter Clock = 1 MHz
        ↓
CNT = 0 ... 999
   ├── MOD = 999 → 1 ms Period
   └── C1V       → Compare / Duty
        ↓
FTM0_CH1
        ↓
PTD16 ALT2
        ↓
Active-Low Green LED
```

Button 제어는 별도 경로다.

```text
SW2 / PTC12
   ↓
GPIO PDIR
   ↓
CPU가 Press 판정
   ↓
Brightness Level 변경
   ↓
C1V 갱신
```

---

## 15. Debugger에서 확인할 항목

### Clock

- PCC FTM0 Clock Source
- PCC FTM0 `CGC`
- `SC.CLKS`
- `SC.PS`

### Counter

- `CNTIN`
- `MOD`
- `CNT`

### PWM Channel

- CH1 `CnSC`
- CH1 `CnV`
- `PWMEN1`
- PTD16 `MUX`

### 확인 질문

```text
PCC Clock은 켜져 있는가?
CNT가 실제로 움직이는가?
MOD는 999인가?
C1V가 Button에 따라 1000/750/500/250/0으로 바뀌는가?
PTD16이 GPIO가 아니라 FTM0_CH1으로 연결되어 있는가?
```

---

## 16. 자주 생기는 오해

1. **FTM 입력 Clock이 8 MHz이면 CNT도 무조건 8 MHz다.**  
   아니다. `PS` Prescaler까지 적용한 최종 Counter Clock을 봐야 한다.

2. **`MOD=999`이면 한 Period가 999 count다.**  
   `CNTIN=0`이면 `0..999`, 총 1000 count다.

3. **`CnV=500`이라는 숫자가 Pin에 출력된다.**  
   아니다. 숫자는 Compare 시점이고 Pin에서는 HIGH/LOW 시간 파형으로 나타난다.

4. **PCC Clock Gate를 켜면 Counter가 즉시 시작된다.**  
   아니다. Counter Source는 `SC.CLKS`가 별도로 결정한다.

5. **Center-Aligned PWM은 MOD에서 곧바로 0으로 돌아간다.**  
   아니다. Up-Down Counting에서는 MOD 이후 감소한다.

6. **CNT에 어떤 숫자를 Write하면 그 숫자부터 Count한다.**  
   FTM의 CNT Write semantic을 일반 변수처럼 해석하면 안 된다. Day 5에서는 Counter 초기화 용도로 사용한다.

7. **LED 75% 밝기면 PWM High Duty도 75%다.**  
   현재 Green LED가 Active-Low이므로 LED ON Duty와 PWM High Duty는 반대다.

---

## 17. 현재 검증 상태

### 확인된 항목

업로드된 Day 5 Verification 자료 기준:

```text
Build PASS
Board Run PASS
Button 입력에 따라 밝기 단계 변경 PASS
FTM0_CH1 → PTD16 Green LED PWM 기능 동작 PASS
```

사용된 주요 Runtime 설정:

```text
FTM0_CH1
PTD16 ALT2
SOSCDIV1_CLK = 8 MHz
Prescaler = /8
Counter Clock = 1 MHz
MOD = 999
C1V = 1000 / 750 / 500 / 250 / 0
```

### 아직 남은 항목

```text
S32K1xx RM Rev.14.2 FTM 본문 직접 재대조
현재 RTD FTM Register/Field Macro 전체 직접 확인
실제 Debugger Register Snapshot 기록
PTD16 PWM Period / Pulse Width 계측
0/25/50/75/100% Duty 실측
Cookbook 0x28 polarity 충돌 파형 확인
실제 MCU Mask Set / Errata 확인
```

관련 Lab/Example은 `code-tested`, `hardware-tested` evidence를 갖는다. 이 Concept 문서는 PWM 외의 FTM 구조까지 설명하므로 문서 전체 Front Matter는 보수적으로 `code_tested: false`, `hardware_tested: false`를 유지하고, 실제 실행 근거는 관련 Lab/Example과 Register Master Index에서 추적한다.
