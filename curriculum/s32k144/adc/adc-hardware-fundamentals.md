---
title: S32K144 ADC Hardware Fundamentals and Analog Input Path
document_type: concept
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

# S32K144 ADC Hardware Fundamentals and Analog Input Path

> [!NOTE]
> **Revision / verification boundary**
>
> 저장소의 현재 S32K144 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2와
> S32K1xx Data Sheet Rev.15이다. 이 문서의 상세 section 번호와 일부 직접 대조 내용에는
> 입력 학습 패키지에서 사용한 S32K144 standalone 자료 및 Rev.13 교차검수 흔적이 남아 있다.
> 따라서 설명 깊이와 최신 Revision 검증 완료 상태를 동일하게 취급하지 않는다.
> Rev.14.2 본문, 현재 RTD header, 실제 MCU Mask Set과의 최종 대조는 `OPEN-008` 추적 대상으로 둔다.

## 1. 문서 목적

이 문서는 현재 동작 중인 S32K144 ADC → PWM 코드의 **ADC 입력 하드웨어**를 이해하기 위한 문서다.

코드보다 먼저 다음 흐름을 정확히 이해하는 것을 목표로 한다.

```text
R13 Potentiometer
        ↓
Voltage Divider
        ↓
ADC0_SE12 / PTC14
        ↓
C5 0.1 uF
        ↓
ADC Input Path
        ↓
Sample & Hold
        ↓
SAR Conversion
        ↓
12-bit Raw Code
        ↓
CPU Software
        ↓
PWM Duty
```

이 문서에서는 ADC Register의 전체 비트 설명은 하지 않는다. 다만 현재 코드와 연결하기 위해 다음 현재 설정은 기준값으로 사용한다.

```text
ADC channel       : ADC0_SE12 / PTC14
Resolution        : 12-bit
ADC functional clk: 6 MHz
Sample time       : 13 ADCK
                  : 약 2.17 us
Trigger           : Software Trigger
Conversion        : One-shot
Completion        : Polling
```

---

## 2. 기준 자료와 우선순위

이 문서는 다음 자료를 기준으로 한다.

1. 현재 실제 동작 코드
   - [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c)
2. S32K1xx Data Sheet Rev.15, 2026-03-05
   - 전압/전류, ADC electrical specification, source impedance, sampling capacitance 등
3. S32K144EVB-Q100 Schematic Rev.C1, 2021-10-28
   - POT, PTC14, C5, VREFH, LED 실제 연결
4. S32K144 Reference Manual Chapter 35 ADC
   - ADC 기능, Sample/Conversion, SAR, Reference, Register 동작 원리

특히 **전기적 정량값은 최신 Data Sheet를 우선**하고, ADC 내부 기능 설명은 Reference Manual을 사용한다.

---

## 3. 현재 보드에서 ADC 신호가 실제로 지나가는 경로

S32K144EVB-Q100의 POT 회로는 단순히 “가변저항 하나가 ADC에 연결”된 구조가 아니다.

핵심 부품은 다음과 같다.

```text
R13 : 5 kΩ Potentiometer
C5  : 0.1 uF
MCU : PTC14 / ADC0_SE12
```

회로의 개념적 형태는 다음과 같다.

```text
              VDD
               │
          ┌────┴────┐
          │ R13 POT │
          │   5 kΩ  │
          └────┬────┘
               │ Wiper
               ├─────────────── PTC14 / ADC0_SE12
               │                         │
             C5 0.1uF                    ▼
               │                    ADC internal
              GND                  input / sampling
```

정확히는 POT 내부를 두 저항으로 나눠 생각할 수 있다.

```text
VDD
 │
Rtop
 │
 ●────────────── ADC0_SE12
 │
Rbottom
 │
GND

Rtop + Rbottom ≈ 5 kΩ
```

Wiper 위치를 돌리면 `Rtop`, `Rbottom`의 비율이 바뀌고 그 결과 Wiper 전압이 바뀐다.

---

## 4. Potentiometer는 무엇을 바꾸는가

### 4.1 ADC가 직접 측정하는 것은 저항이 아니다

이번 회로에서 ADC가 읽는 것은 R13의 저항값이 아니다.

ADC 입력은 **PTC14에 형성된 전압**이다.

```text
POT 위치 변화
   ↓
Rtop / Rbottom 비율 변화
   ↓
Wiper 전압 변화
   ↓
PTC14 전압 변화
   ↓
ADC가 전압을 Digital Code로 변환
```

따라서 다음 표현은 틀리다.

```text
ADC가 POT의 저항값을 읽는다.   X
```

정확한 표현은 다음이다.

```text
POT가 전압분배기로 아날로그 전압을 만들고,
ADC가 그 전압을 기준전압과 비교하여 숫자로 변환한다.   O
```

---

## 5. Voltage Divider

### 5.1 기본식

POT를 다음처럼 본다.

```text
VDD
 │
Rtop
 │
 ●── Vout
 │
Rbottom
 │
GND
```

부하가 충분히 작다고 보면:

```text
Vout = VDD × Rbottom / (Rtop + Rbottom)
```

그리고 POT 전체 저항은 약 5 kΩ이므로:

```text
Rtop + Rbottom ≈ 5 kΩ
```

이다.

### 5.2 중앙 위치

Wiper가 정확히 중앙이라고 가정한다.

```text
Rtop    ≈ 2.5 kΩ
Rbottom ≈ 2.5 kΩ
```

따라서:

```text
Vout = VDD × 2.5k / (2.5k + 2.5k)
     = VDD / 2
```

VDD가 5 V라면 약 2.5 V다.

### 5.3 양 끝 위치

이상적으로 한쪽 끝에서는:

```text
Rbottom ≈ 0
→ Vout ≈ 0 V
```

반대쪽 끝에서는:

```text
Rtop ≈ 0
→ Vout ≈ VDD
```

따라서 POT를 돌리면 ADC 입력은 대략 다음 범위를 연속적으로 움직인다.

```text
0 V ───────────────────────── VDD
```

실제 끝점에서는 접촉저항, 전원오차, ADC 오차 등으로 정확히 0 및 Full-scale Code가 나오지 않을 수 있다.

---

## 6. POT에 흐르는 전류와 ADC 입력전류

### 6.1 VDD → POT → GND 전류

POT 전체 저항이 5 kΩ이면 VDD에서 GND로 흐르는 DC 전류는 대략 다음이다.

VDD=5 V일 경우:

```text
I = V / R
  = 5 V / 5000 Ω
  = 1 mA
```

VDD=3.3 V라면:

```text
I ≈ 0.66 mA
```

이 전류는 기본적으로 다음 경로에 흐른다.

```text
VDD
 ↓
Rtop
 ↓
Rbottom
 ↓
GND
```

### 6.2 이 전류가 ADC로 전부 들어가는 것은 아니다

ADC 입력은 전압을 감지하기 위한 입력이므로 정상적인 정적 상태에서 POT 전체 전류 1 mA가 ADC 안으로 그대로 들어가는 구조가 아니다.

다음 두 전류를 구분해야 한다.

```text
1. POT를 통해 VDD → GND로 흐르는 전류
2. ADC 입력 경로가 요구하는 전류
```

ADC 입력 쪽에는 다음이 존재한다.

- 입력 누설전류
- Channel selection switch
- Sampling switch
- 내부 analog bus capacitance
- Sampling capacitance

특히 **Sampling 순간에는 내부 capacitance를 충전하기 위한 일시적인 전하 이동**이 필요하다.

즉 다음 표현도 너무 단순하다.

```text
ADC 입력에는 전류가 전혀 흐르지 않는다.   X
```

더 정확한 표현은:

```text
정상 DC 입력은 높은 입력 임피던스를 갖도록 설계되어 있지만,
Sampling 순간에는 내부 sample/analog capacitance를 충전하기 위한 동적 전류가 발생한다.
```

이다.

---

## 7. Source Voltage와 Source Impedance

이 부분은 ADC 입력 설계에서 매우 중요하다.

### 7.1 Source란 무엇인가

ADC 관점에서 입력전압을 만들어 주는 외부 회로를 Source라고 부른다.

이번 실습에서는:

```text
R13 POT 회로
   ↓
ADC0_SE12
```

이므로 R13 전압분배기 회로가 Source다.

실제 제품에서는 Source가 다음과 같을 수 있다.

```text
Temperature sensor
Pressure sensor
NTC divider
Battery voltage divider
Op-Amp output
Current sensing amplifier
External DAC
```

### 7.2 같은 2.5 V라도 Source Impedance는 다를 수 있다

두 회로가 모두 ADC 핀에서 2.5 V를 만든다고 해보자.

```text
A: 2.5 V source ── 10 Ω ───── ADC
B: 2.5 V source ──100 kΩ ───── ADC
```

부하가 거의 없는 DC 조건에서 둘 다 2.5 V일 수 있다.

하지만 ADC Sampling 순간은 다르다.

```text
10 Ω source
→ 내부 sample capacitor에 필요한 전하를 빠르게 공급 가능

100 kΩ source
→ 충전전류가 크게 제한됨
→ sample capacitor가 목표 전압까지 도달하는 시간이 길어짐
```

따라서:

```text
Source Voltage
≠ Source Impedance
```

이다.

### 7.3 Source Impedance의 의미

외부 회로 내부에 실제로 `Rsource`라는 부품 하나가 반드시 존재한다는 뜻이 아니다.

ADC 핀에서 외부 회로를 바라봤을 때 그 회로를 **Thevenin 등가회로**로 바꾸면 나타나는 출력 저항 성분으로 이해하면 된다.

```text
실제 복잡한 센서 회로
         ↓ 등가화
이상적인 전압원 + Rsource
```

### 7.4 ADC Input Impedance와 Source Impedance는 반대편 개념이다

```text
외부 회로                         MCU

Voltage Source ── Rsource ───── ADC Input
```

- Source Impedance: 외부 회로 쪽 특성
- ADC Input Impedance: ADC 입력 쪽 특성

일반적으로:

```text
높은 ADC Input Impedance
→ 외부 Source를 덜 부하시킴
→ 보통 유리

높은 Source Impedance
→ Sampling capacitor 충전이 느려질 수 있음
→ ADC 측면에서는 불리할 수 있음
```

이다.

---

## 8. 현재 POT의 Source Impedance를 생각해보기

POT 중앙에서:

```text
Rtop    ≈ 2.5 kΩ
Rbottom ≈ 2.5 kΩ
```

ADC 입력에서 전원을 AC 관점으로 Ground 처리하고 바라보면 Thevenin resistance는:

```text
Rth = Rtop || Rbottom
    = 2.5k || 2.5k
    = 1.25 kΩ
```

정도가 된다.

끝으로 갈수록 한쪽 저항이 0에 가까워져 Thevenin resistance도 작아진다.

중앙 부근이 POT 자체만 고려했을 때 비교적 큰 Source Resistance를 보이는 지점이다.

단, 실제 ADC 입력에는 C5가 직접 붙어 있으므로 고주파/샘플링 순간의 동작은 단순 1.25 kΩ 하나만으로 끝나지 않는다. C5의 charge reservoir 및 주파수 의존성까지 함께 고려해야 한다.

---

## 9. 최신 Data Sheet에서 확인되는 ADC 입력 등가 요소

S32K1xx Data Sheet의 12-bit ADC operating conditions에는 ADC 입력과 관련된 다음 요소가 별도로 나타난다.

```text
RS   : Source impedance
RSW1 : Channel selection switch impedance
RAD  : Sampling switch impedance
CP1  : Pin capacitance
CP2  : Analog bus capacitance
CS   : Sampling capacitance
```

예시적인 typ. 값은 다음 수준이다.

```text
RSW1 ≈ 0.650 kΩ typ.
RAD  ≈ 0.155 kΩ typ.
CS   ≈ 수 pF 수준
```

즉 실제 Sampling 경로를 개념적으로 보면:

```text
External Source
     │
   Rsource
     │
     ▼
Channel Selection Switch
     │ RSW1
     ▼
Sampling Switch
     │ RAD
     ▼
Sampling Capacitance CS
```

이다.

Data Sheet에는 `fADCK < 4 MHz` 조건에서 Source Impedance 5 kΩ 항목도 제시되어 있다. 현재 코드는 ADCK=6 MHz이므로 이 5 kΩ 값을 현재 조건에 그대로 적용해서 “6 MHz에서도 5 kΩ이면 무조건 된다”고 결론 내리면 안 된다.

외부 센서나 큰 저항분배기를 새로 연결할 때는 해당 Source Impedance, ADC Clock, Sample Time, 외부 capacitor 조건을 함께 검토해야 한다.

---

## 10. 새 센서를 연결하면 왜 Sample Time을 다시 검토해야 하는가

현재 EVB POT는 이미 정해진 하드웨어다.

하지만 PTC14 대신 다른 ADC channel에 새로운 외부 Source를 연결하거나, POT 회로를 제거/분리하고 새로운 Source를 연결하면 ADC 앞단 조건이 달라진다.

예:

```text
Sensor A
2.5 V, low output impedance
      ↓
ADC
```

와:

```text
12 V battery divider
100 kΩ
  │
  ├──── ADC
  │
33 kΩ
```

는 ADC 입장에서 전혀 같은 Source가 아니다.

따라서 새로운 회로에서는 다음을 확인해야 한다.

```text
입력전압 범위
    ↓
VREF 범위 안인가?
    ↓
Source Impedance는 얼마인가?
    ↓
외부 capacitor는 있는가?
    ↓
현재 Sample Time 동안 ADC 내부 CS가 충분히 settling 가능한가?
    ↓
필요하면 SMPLTS 증가 / Source impedance 감소 / Buffer 추가
```

즉:

```text
다른 센서를 연결하면 무조건 Sample Time을 바꾼다.   X

다른 Source를 연결했을 때 Source Impedance와 settling 조건을 검토한 뒤
필요한 경우 Sample Time을 조절한다.                 O
```

---

## 11. C5 0.1 uF와 ADC 내부 Sampling Capacitor는 다른 부품이다

### 11.1 위치

외부 C5:

```text
PCB

ADC0_SE12 ───┬──── MCU Pin
             │
           C5 0.1uF
             │
            GND
```

내부 sampling capacitor:

```text
MCU Silicon 내부

PTC14
  ↓
Analog MUX
  ↓
Sampling Switch
  ↓
CS
  ↓
SAR Converter
```

두 capacitor는 위치, 크기, 목적이 다르다.

### 11.2 크기 차이

```text
C5 = 0.1 uF
   = 100 nF
   = 100,000 pF
```

내부 CS는 수 pF 수준이다.

따라서 외부 C5가 내부 sample capacitor보다 훨씬 크다.

---

## 12. C5의 첫 번째 역할: Analog Low-Pass Filtering

C5는 ADC 입력 전압의 빠른 변화를 완화한다.

개념적으로:

```text
POT / Source
     │
  Rsource
     │
     ├──── ADC
     │
     C5
     │
    GND
```

는 RC low-pass 구조를 만든다.

빠른 noise는 capacitor로 인해 ADC 입력에서 완화될 수 있다.

```text
Noise가 섞인 입력
─────╱╲──╲╱──╱╲────

C5 이후
────────~────~──────
```

여기서 중요한 것은 C5가 **ADC 결과 숫자를 필터링하는 것이 아니라 ADC 변환 전 실제 아날로그 노드에 작용한다**는 점이다.

---

## 13. C5의 두 번째 역할: Sampling Charge Reservoir 관점

ADC Sampling Switch가 닫힐 때 내부 CS를 충전하기 위한 전하가 필요하다.

C5가 없다면 그 순간 필요한 전하는 외부 Source 및 Rsource 경로에서 공급되어야 한다.

```text
Source
 ↓
Rsource
 ↓
ADC sampling capacitor
```

하지만 PTC14 근처에 이미 충분히 큰 C5가 충전되어 있으면 Sampling 순간 작은 내부 CS에 필요한 전하 일부를 가까운 C5가 공급할 수 있다.

```text
       C5
       │
       ├──── PTC14 ── Sampling Switch ── CS
       │
      GND
```

큰 capacitor에서 아주 작은 capacitor로 소량의 전하가 이동할 때 C5의 전압 변화는 상대적으로 작다.

기본 관계:

```text
Q = C × V
```

따라서 동일한 전하 변화 Q에서:

```text
ΔV = ΔQ / C
```

이므로 C가 클수록 전압 변화가 작다.

---

## 14. C5를 무조건 크게 만들면 안 되는 이유

Capacitor가 클수록 항상 좋은 것은 아니다.

C가 커지면:

```text
장점
- 빠른 noise 완화
- sampling 순간 전하 공급에 유리

단점
- 실제 센서 변화도 느리게 따라감
- 회로 응답 지연 증가
```

즉 trade-off가 있다.

```text
작은 C
→ 빠른 반응
→ filtering 약함

큰 C
→ filtering 강함
→ 반응 느림
```

---

## 15. RC Time Constant

RC 회로의 응답속도를 볼 때:

```text
τ = R × C
```

를 사용한다.

POT 중앙을 단순화하면:

```text
Rth ≈ 1.25 kΩ
C5  = 0.1 uF
```

따라서:

```text
τ ≈ 1.25k × 0.1uF
  ≈ 125 us
```

이다.

이 값은 “125 us 후 완전히 충전된다”라는 뜻이 아니다.

1차 RC의 step response에서는 대략:

```text
1τ → 최종 변화량의 약 63%
2τ → 약 86%
3τ → 약 95%
4τ → 약 98%
5τ → 약 99% 이상
```

으로 접근한다.

따라서 POT를 매우 빠르게 바꾸면 목표 전압은 바로 바뀌어도 실제 ADC 노드는 C5 때문에 점진적으로 따라갈 수 있다.

그 순간 ADC가 중간값을 읽는다면 ADC가 틀린 것이 아니다.

```text
목표 POT 위치가 만든 최종 전압 = 4 V
실제 PTC14 노드가 아직         = 3 V
ADC 결과                       = 약 3 V

→ ADC는 현재 실제 핀 전압을 정상적으로 읽은 것
```

---

## 16. Sample & Hold의 목적

Sample & Hold의 핵심 목적은 **오차를 평균내는 것**이 아니다.

목적은:

```text
한 순간의 입력전압을 확보
          ↓
SAR가 여러 단계 비교를 하는 동안
그 전압을 거의 고정된 값으로 유지
```

하는 것이다.

### 16.1 왜 Hold가 필요한가

입력이 변환 도중 계속 바뀐다고 가정한다.

```text
b11 판단 시 2.50 V
b10 판단 시 2.47 V
b9  판단 시 2.44 V
...
```

그러면 하나의 12-bit 결과가 서로 다른 입력상태를 기준으로 만들어질 수 있다.

따라서 ADC는 먼저 입력을 Sampling하고, 내부 capacitance에 잡은 뒤 입력에서 분리하여 SAR를 수행한다.

---

## 17. Sampling 단계

개념적 내부 회로:

```text
PTC14
  │
Analog MUX
  │
Sampling Switch
  │
  ├──── CS
  │
  ▼
SAR Converter
```

Sampling 시:

```text
Switch ON
   ↓
CS가 입력 Source와 연결
   ↓
전하 이동
   ↓
CS 전압이 Vin에 접근
```

Sample Time이 충분하면:

```text
V_CS ≈ V_IN
```

상태가 된다.

---

## 18. Hold 단계

Sampling이 끝나면 converter가 입력 channel에서 분리된다.

```text
PTC14 ──X── CS
            │
            ▼
       SAR Conversion
```

이때 CS에 저장된 전압을 기준으로 Successive Approximation을 수행한다.

Reference Manual의 기능 설명도 Sampling 완료 후 converter가 input channel에서 isolate되고 successive approximation algorithm이 적용된다고 설명한다.

---

## 19. Sample Time이 너무 짧으면

Source Impedance가 크거나 Sample Time이 너무 짧으면 CS가 Vin에 충분히 접근하지 못할 수 있다.

예:

```text
실제 Vin = 2.500 V

Sampling 종료 시
V_CS = 2.420 V
```

이후 SAR가 아무리 정확해도 ADC가 변환하는 기준은 약 2.420 V가 된다.

따라서 결과는 낮게 나올 수 있다.

이 문제는 “SAR 계산이 틀렸다”가 아니라 **Sampling settling이 불충분했다**는 문제다.

---

## 20. 현재 코드의 Sample Time

현재 코드는:

```text
FIRC       = 48 MHz
FIRCDIV2   = /8
ADC clock  = 6 MHz
ADIV       = /1
ADCK       = 6 MHz
SMPLTS     = 12
Sample     = 13 ADCK
```

따라서:

```text
1 ADCK = 1 / 6 MHz
       ≈ 166.67 ns

13 ADCK ≈ 2.17 us
```

이다.

이 약 2.17 us는 **Sampling 구간**이며 ADC 전체 conversion time과 같다고 보면 안 된다.

전체 conversion에는 Sampling 이후 SAR conversion 및 result transfer 등이 포함된다.

---

## 21. SAR ADC

S32K144의 ADC는 Successive Approximation ADC다.

핵심 아이디어는 0~4095를 하나씩 전부 비교하는 것이 아니라 **가장 큰 bit부터 하나씩 결정하면서 범위를 빠르게 좁히는 것**이다.

12-bit 결과:

```text
b11 b10 b9 b8 b7 b6 b5 b4 b3 b2 b1 b0
```

SAR는 MSB 쪽부터 시험한다.

---

## 22. SAR를 Binary Search와 비교해서 이해하기

VREFL=0 V, VREFH=5 V라고 가정하고 Vin≈2.5 V라고 하자.

먼저:

```text
1000 0000 0000
= 2048
```

을 시험한다.

이는 약 Half-scale이다.

그 다음 더 큰 bit 조합을 임시로 만들어 내부 기준과 비교하면서 bit를 유지하거나 제거한다.

개념:

```text
전체 0~4095
   ↓ 절반 판단
상위/하위 절반 선택
   ↓
다시 절반
   ↓
다시 절반
   ↓
...
12-bit 결정
```

CPU가 이 비교를 수행하는 것이 아니다.

```text
CPU
→ ADC 변환 시작 요청

ADC Hardware
→ Sampling
→ SAR bit decision
→ Result 생성
```

이다.

---

## 23. 내부 DAC와 Comparator를 어떻게 이해할 것인가

Reference Manual은 S32K144 ADC가 successive approximation 방식이라고 명시한다.

SAR ADC의 일반적인 개념 모델은 다음과 같다.

```text
Held Vin
   │
   ▼
Comparator ◄──── Internal DAC
   │                 ▲
   ▼                 │
Decision ───────── SAR Register
```

SAR Register가 시험 Digital Code를 만든다.

Internal DAC가 그 Code에 대응하는 시험 Analog level을 만들고 Comparator가 Held Vin과 비교한다.

이 과정을 통해 bit를 하나씩 결정한다.

주의: 이 그림은 SAR ADC의 기능을 이해하기 위한 개념 모델이다. Silicon 내부 transistor/capacitor 구현 세부사항까지 이 문서에서 단정하지 않는다.

---

## 24. 12-bit: 4096과 4095 구분

12 bit가 표현할 수 있는 조합 수는:

```text
2^12 = 4096
```

이다.

하지만 unsigned code가 0부터 시작하므로 실제 code 범위는:

```text
0 ~ 4095
```

이다.

정확한 구분:

```text
4096 = 가능한 quantization code/level 수
4095 = 가장 큰 12-bit unsigned code
```

---

## 25. VREFH / VREFL

ADC는 입력전압을 절대적인 의미의 “몇 V”로 바로 아는 장치가 아니다.

ADC가 판단하는 핵심은:

```text
Vin이 VREFL~VREFH 범위에서 어느 위치에 있는가?
```

이다.

개념적으로:

```text
VREFL                                VREFH
  │                                    │
  ├────────────────────────────────────┤
  0                                    4095
                ▲
               Vin
```

Reference Manual은 `VREFSH`, `VREFSL`을 ADC high/low reference로 설명하며 SC2[REFSEL]을 통해 reference pair를 선택할 수 있도록 한다.

EVB schematic에서는 기본 옵션으로 VREFH를 VDD_MCU에 연결하도록 구성되어 있다.

---

## 26. 같은 Vin인데 VREFH가 바뀌면 Raw가 달라진다

Vin=2.5 V라고 가정한다.

VREFH=5 V:

```text
2.5 / 5.0 = 50%
→ 약 mid-scale
→ Raw 약 2048
```

VREFH=3.3 V:

```text
2.5 / 3.3 ≈ 75.8%
→ Raw가 더 큰 값
```

따라서:

```text
Vin 고정 + VREFH 감소
→ ADC Raw 증가
```

할 수 있다.

이는 ADC가 reference에 대한 비율을 code로 만들기 때문이다.

---

## 27. VDD, VDDA, VREFH를 구분

역할을 구분해야 한다.

```text
VDD
→ 일반 MCU/digital supply

VDDA
→ ADC 등 analog circuitry supply

VREFH
→ ADC high reference
```

Ground 쪽도:

```text
VSS
→ 일반 ground

VSSA
→ analog ground

VREFL
→ ADC low reference
```

최신 Data Sheet에서는 VDD와 VDDA를 PCB에서 공통 source에 연결하도록 하고, ADC reference에도 전기적 제한을 제시한다.

역할이 다르다고 해서 반드시 독립된 별도 전원공급기를 사용한다는 뜻은 아니다.

---

## 28. Reference Noise가 ADC 결과를 흔드는 이유

입력이 정확히 2.500 V로 고정되어 있어도 VREFH가 흔들리면 ADC 비율이 변한다.

예:

```text
Vin = 2.500 V

VREFH = 5.000 V
→ 50.0%

VREFH = 4.900 V
→ 약 51.0%
```

따라서 ADC Raw가 달라질 수 있다.

즉 ADC accuracy에서 중요한 것은 입력 신호만이 아니다.

```text
Input quality
+
Reference quality
+
Analog supply/ground quality
+
Sampling settling
+
ADC 자체 error
```

을 함께 봐야 한다.

Data Sheet가 VREFH decoupling 및 analog supply decoupling을 별도로 다루는 이유도 이와 연결된다.

---

## 29. 1 LSB

이상적인 N-bit ADC의 한 quantization step 크기를 간단히 보면:

```text
LSB ≈ (VREFH - VREFL) / 2^N
```

12-bit, 0~5 V 가정:

```text
LSB ≈ 5 V / 4096
    ≈ 1.2207 mV
```

즉 입력이 약 1.22 mV 변할 때 이상적인 code가 한 단계 이동하는 크기다.

실제 ADC에서는 noise, DNL, INL, gain/offset error, reference error 등이 더해진다.

---

## 30. Quantization

연속적인 Analog Voltage를 유한한 Digital Code로 바꾸면 여러 실제 전압이 하나의 동일 code 구간에 들어간다.

```text
Analog
0.0000
0.0002
0.0005
0.0009
...

        ↓ ADC

Digital
0
0
0
1
...
```

이처럼 연속값을 단계화하는 것이 Quantization이다.

Resolution을 높이면 한 단계 폭을 줄일 수 있지만 모든 아날로그 오차가 사라지는 것은 아니다.

```text
12-bit라고 해서 측정 정확도가 무조건 정확히 12-bit인 것은 아니다.
```

Resolution과 Accuracy는 구분해야 한다.

---

## 31. 현재 코드의 mV 환산: 왜 4096을 사용하는가

현재 기준 코드는:

```text
ADC_CODE_COUNT = 4096
```

을 사용하고 다음 방식으로 환산한다.

```text
mV = Raw × VREF_mV / 4096
```

VREF=5000 mV라고 가정하면:

```text
Raw=2048
→ 2500 mV
```

이다.

최대 code 4095에서는:

```text
4095 × 5000 / 4096
≈ 4998.8 mV
```

가 된다.

이 방식은 **quantization step 수 4096을 기준으로 code의 대표값을 환산하는 관점**이다.

한편 많은 예제에서:

```text
Raw × 5000 / 4095
```

처럼 양 끝점 0↔0 V, 4095↔5 V를 정확히 맞춘 endpoint scaling도 사용한다.

두 식은 목적이 약간 다르다.

현재 문서에서는 **현재 동작 코드의 4096 방식**을 기준으로 한다.

---

## 32. POT를 돌렸는데 ADC Raw가 흔들릴 수 있는 이유

ADC Raw 변동은 한 가지 원인으로 설명하면 안 된다.

가능한 원인은 다음과 같다.

```text
POT Wiper contact noise
External electrical noise
VREF noise
VDDA noise
Ground noise
Digital switching coupling
PWM switching noise
Sampling settling error
ADC internal noise
Quantization boundary crossing
Offset/Gain error
Temperature variation
```

특히 값이 한 Code 경계 근처에 있으면 아주 작은 노이즈만 있어도:

```text
2047 ↔ 2048 ↔ 2047 ↔ 2049
```

처럼 흔들릴 수 있다.

이 자체가 즉시 고장이라는 뜻은 아니다.

---

## 33. C5, Hardware Average, Software Moving Average는 서로 다르다

세 가지를 분리한다.

### 33.1 C5

```text
Analog Voltage
   ↓
C5
   ↓
ADC
```

- ADC 앞에서 동작
- 실제 전압 파형에 영향
- CPU 개입 없음
- 빠른 noise 억제와 응답속도의 trade-off

### 33.2 ADC Hardware Averaging

```text
ADC Conversion 여러 회
   ↓
ADC 내부 Averager
   ↓
하나의 Result
```

- ADC Hardware 내부 기능
- SC3의 averaging 설정과 연결
- 현재 Application conversion에서는 사용하지 않음
- Startup calibration에서는 32-sample averaging 사용

### 33.3 Software Moving Average

```text
ADC Raw Sample 8개
   ↓
CPU / Software
   ↓
평균
```

- ADC 변환 이후
- Software가 수행
- 향후 확장 실습 대상

따라서:

```text
C5 filtering
≠ Hardware averaging
≠ Software moving average
```

이다.

---

## 34. Calibration과 Noise Filtering도 구분

Calibration의 목적은 단순 random noise 평균 제거와 동일하지 않다.

Calibration은 ADC가 내부 offset/gain 관련 보정값을 생성하는 절차다.

Software moving average는 이미 나온 conversion result의 단기 변동을 완화하기 위한 digital filtering이다.

즉:

```text
Calibration
→ ADC transfer characteristic 보정 관점

Moving Average
→ Sample-to-sample noise 완화 관점
```

으로 구분해야 한다.

현재 코드는 startup에서 calibration을 수행하지만 일반 POT conversion에서는 hardware average를 끈 상태로 사용한다.

---

## 35. 현재 실습을 하드웨어 관점에서 다시 읽기

현재 코드의 main loop를 하드웨어 흐름으로 바꾸면 다음과 같다.

```text
[외부]
R13 POT 위치
    ↓
PTC14 전압 생성
    ↓
C5를 포함한 아날로그 입력 노드

[ADC Hardware]
Software Trigger 수신
    ↓
Channel 12 선택
    ↓
Sampling Switch ON
    ↓
약 2.17 us 동안 Sampling
    ↓
Hold
    ↓
SAR Conversion
    ↓
12-bit Raw 생성
    ↓
Result Register

[CPU]
Raw Read
    ↓
mV 계산(Watch/Debug)
    ↓
PWM용 Integer Scaling

[FTM Hardware]
C1V 갱신
    ↓
1 kHz PWM 파형 생성
    ↓
PTD16 Green LED 밝기 변화
```

ADC Register 문서에서는 이 흐름을 `PCC_ADC0 → SC1 → CFG1 → CFG2 → SC2 → SC3 → Rn` Register와 정확히 대응시킨다.

---

## 36. 설계 시 반드시 확인해야 하는 ADC 입력 체크리스트

새 센서를 ADC에 연결할 때 다음을 확인한다.

```text
1. Sensor output minimum / maximum voltage는?
2. VREFL~VREFH 범위를 넘지 않는가?
3. Absolute maximum 입력 조건을 넘지 않는가?
4. Source Impedance는?
5. Series resistance / voltage divider가 있는가?
6. External capacitor가 있는가?
7. RC settling은 원하는 sampling rate에 충분히 빠른가?
8. ADC Sample Time은 충분한가?
9. VREF/VDDA/GND noise는 어떻게 관리되는가?
10. Calibration이 필요한 정확도 수준은?
11. ADC Raw 변동은 noise인가 실제 signal 변화인가?
12. Software filtering으로 인해 필요한 응답속도를 잃지는 않는가?
```

이 체크리스트를 적용하면 단순히 “핀에 센서를 연결하고 ADC_Read() 호출”하는 수준을 넘어 하드웨어 조건을 검토할 수 있다.

---

## 37. 이 문서에서 반드시 설명할 수 있어야 하는 내용

다음 질문에 코드 없이 답할 수 있으면 ADC 하드웨어 기초의 핵심을 이해한 것이다.

1. POT는 왜 ADC에 저항값이 아니라 전압을 제공하는가?
2. POT 중앙에서 왜 VDD/2가 되는가?
3. 5 kΩ POT에 흐르는 전류와 ADC 입력전류는 왜 같은 것이 아닌가?
4. Source Voltage와 Source Impedance는 어떻게 다른가?
5. 동일한 2.5 V source라도 10 Ω와 100 kΩ가 왜 ADC Sampling에서 다르게 동작하는가?
6. ADC input impedance와 source impedance는 왜 구분해야 하는가?
7. C5 0.1 uF와 내부 CS는 왜 다른 capacitor인가?
8. C5가 너무 크면 왜 응답속도가 느려질 수 있는가?
9. Sample & Hold는 noise 평균을 내는 기능인가?
10. Sample Time이 너무 짧으면 어떤 종류의 오차가 발생하는가?
11. SAR bit decision은 CPU가 수행하는가 ADC hardware가 수행하는가?
12. 4096과 4095는 각각 무엇인가?
13. VREFH가 변하면 같은 Vin에서도 왜 Raw가 바뀌는가?
14. Resolution과 Accuracy는 왜 다른가?
15. C5 filtering, ADC hardware average, software moving average는 각각 어디에서 동작하는가?

---

## 38. 다음 학습 연결

ADC Register 문서에서는 현재 동작 코드의 ADC Register를 다음 순서로 분석한다.

```text
ADC Functional Clock
   ↓
PCC_ADC0
   ↓
SC1n
   ↓
CFG1
   ↓
CFG2
   ↓
SC2
   ↓
SC3
   ↓
Conversion
   ↓
Rn
```

각 Register마다 다음 형식으로 기록한다.

- Register가 존재하는 이유
- 전체 주요 Field
- Reset 값
- 현재 코드에서 설정한 값
- 현재 설정으로 실제 하드웨어가 하는 일
- Hardware가 Set/Clear하는 Field와 Software가 Write하는 Field 구분
- 다른 설정값을 선택했을 때의 동작
- 잘못 설정했을 때 예상되는 현상
- Debugger Register View에서 확인할 항목
- 현재 Polling 구현과 Interrupt/DMA 확장과의 연결

---

## 39. 참고 위치

### S32K144EVB-Q100 Schematic Rev.C1

- Sheet 3: MCU / VREFH 구성
- Sheet 6: POTENTIOMETER, R13 5 kΩ, C5 0.1 uF, ADC0_SE12
- MCU pin: PTC14 / ADC0_SE12

### S32K144 Reference Manual

- Chapter 35 Analog-to-Digital Converter
- ADC Introduction / Block Diagram
- Voltage Reference Select
- Analog Channel Inputs
- Conversion Control
- Sample Time and Total Conversion Time
- Calibration

### S32K1xx Data Sheet Rev.15

- Voltage and current operating requirements
- Power and ground / reference decoupling
- 12-bit ADC operating conditions
  - Source impedance
  - Channel selection switch impedance
  - Sampling switch impedance
  - Pin / analog bus / sampling capacitance
  - ADC conversion clock

## 관련 문서

- [ADC Core Conversion Registers](../register-reference/adc-core-conversion-registers.md)
- [ADC Control and Calibration Registers](../register-reference/adc-control-calibration-registers.md)
- [ADC Trigger, Polling and Interrupt](adc-trigger-polling-and-interrupt.md)
- [ADC/PWM Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
- [ADC/PWM Example](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/)
- [ADC Document Index](../../../references/s32k144-adc-document-index.md)
