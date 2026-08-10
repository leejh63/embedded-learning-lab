---
title: S32K144 ADC to PWM Potentiometer Brightness Control Lab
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
last_verified: 2026-08-10
---

# S32K144 ADC to PWM Potentiometer Brightness Control Lab

S32K144EVB-Q100의 R13 Potentiometer 전압을 ADC0로 읽고,
12-bit ADC raw 값을 FTM0_CH1 PWM으로 변환하여 Green LED 밝기를 연속적으로 제어한다.

이 실습의 핵심은 단순히 LED가 밝아지는지 보는 것이 아니라 다음 데이터 경로를 연결해서 이해하는 것이다.

```text
Analog voltage
    ↓
ADC sample / conversion
    ↓
12-bit raw code
    ↓
integer scaling
    ↓
FTM compare
    ↓
PWM waveform
    ↓
Active-Low LED brightness
```

## 관련 문서

- [ADC Hardware Fundamentals](../../curriculum/s32k144/adc/adc-hardware-fundamentals.md)
- [ADC Core Conversion Registers](../../curriculum/s32k144/register-reference/adc-core-conversion-registers.md)
- [ADC Control and Calibration Registers](../../curriculum/s32k144/register-reference/adc-control-calibration-registers.md)
- [ADC Trigger, Polling and Interrupt](../../curriculum/s32k144/adc/adc-trigger-polling-and-interrupt.md)
- [ADC DMAMUX and eDMA Pipeline](../../curriculum/s32k144/adc/adc-dmamux-edma-pipeline.md)
- [ADC to PWM Scaling and Moving Average](../../curriculum/s32k144/adc/adc-pwm-scaling-and-moving-average.md)
- [ADC Verification and Troubleshooting](../../curriculum/s32k144/adc/adc-verification-and-troubleshooting.md)
- [실행 코드](../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c)
- [Example 설명](../../examples/s32k144/adc-pwm-potentiometer-brightness-control/README.md)
- [ADC Document Index](../../references/s32k144-adc-document-index.md)

---

## 1. 실습 목표

실습 후 다음을 설명하고 확인할 수 있어야 한다.

1. R13 Potentiometer가 저항값 자체가 아니라 ADC 입력 전압을 바꾸는 과정
2. `PTC14 / ADC0_SE12`에서 ADC0로 신호가 들어가는 경로
3. ADC Functional Clock과 ADCK의 관계
4. `SC1[0].ADCH` write가 Software Trigger가 되는 이유
5. `COCO` Polling과 `R[0]` Result Read의 역할
6. 12-bit에서 `4096 levels`와 `raw 0..4095`를 구분하는 이유
7. Raw→mV와 Raw→PWM scaling의 분모가 다른 이유
8. FTM0_CH1의 `C1V`가 PWM compare 위치를 결정하는 방식
9. Active-Low LED 때문에 실제 LED ON 비율과 FTM logical HIGH 구간을 구분해야 하는 이유
10. Functional PASS와 ADC Accuracy PASS를 분리해야 하는 이유

---

## 2. 대상 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| Analog input | R13 POT → PTC14 / ADC0_SE12 |
| PWM output | PTD16 / FTM0_CH1 |
| ADC mode | 12-bit |
| ADC trigger | Software |
| ADC completion | Polling |
| ADC result transfer | CPU Read |
| PWM period register | `MOD = 999` |

현재 저장소 공식 문서 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2와
S32K1xx Data Sheet Rev.15이다. 다만 입력 학습 자료의 일부 상세 section 번호는
이전 standalone/Rev.13 자료 기반이므로 `OPEN-008`에서 최신 본문·header·Mask Set 대조를 계속 추적한다.

---

## 3. 실제 보드 연결

S32K144EVB-Q100의 현재 실습 경로:

```text
VDD
 │
R13 POT
 │ wiper
 ├──────── PTC14 / ADC0_SE12
 │
C5 0.1 uF
 │
GND
```

ADC 출력 이후:

```text
ADC0 R[0]
    ↓
CPU integer scaling
    ↓
FTM0 C1V
    ↓
PTD16 / FTM0_CH1
    ↓
Green LED
```

Green LED는 Active-Low 경로이므로 PWM logical level과 LED ON/OFF를 동일하게 해석하지 않는다.

---

## 4. ADC Clock와 Sample Time

기준 코드의 계산 경로:

```text
FIRC 48 MHz
    ↓ FIRCDIV2 /8
6 MHz
    ↓ PCC ADC0
ADC functional clock
    ↓ ADIV /1
ADCK = 6 MHz
```

`CFG2.SMPLTS = 12`이면 현재 학습 자료의 해석 기준으로:

```text
Sample cycles = SMPLTS + 1
              = 13 ADCK
```

따라서 계산상:

```text
1 ADCK = 1 / 6 MHz ≈ 166.67 ns
13 ADCK ≈ 2.17 us
```

이는 Register 설정으로부터 계산한 값이며 Oscilloscope 실측값이 아니다.

---

## 5. ADC 변환 흐름

현재 코드는 다음 조합이다.

```text
Software Trigger
+ One-shot
+ Polling
+ CPU Read
```

핵심 흐름:

```text
CPU writes SC1[0].ADCH = 12
    ↓
ADC sample / conversion
    ↓
COCO = 1
    ↓
CPU polling loop exits
    ↓
CPU reads R[0]
    ↓
adc_raw_pot updated
```

Hardware Trigger, Interrupt, DMA는 현재 기능 검증 baseline에 포함하지 않는다.

---

## 6. 12-bit Raw와 mV 환산

12-bit ADC:

```text
Quantization levels = 2^12 = 4096
Raw code range      = 0..4095
```

기준 코드의 mV 환산:

```text
mV = raw × 5000 / 4096
```

여기서 `5000 mV`는 현재 코드의 VREF 가정값이다.
실제 VREFH가 측정되지 않았으므로 mV 값은 수학적으로 일관된 환산값이지
현재 보드의 절대 전압 측정 결과가 아니다.

---

## 7. Raw → PWM Scaling

PWM period:

```text
MOD = 999
Period counts = 1000
```

현재 코드는 ADC 입력 범위의 양 끝을 PWM 밝기 양 끝에 맞추기 위해
`ADC_MAX_CODE = 4095`를 사용한다.

개념적으로:

```text
LED_ON_COUNT = raw × 1000 / 4095
```

그리고 Active-Low LED에 맞게 실제 FTM compare 값은 반전한다.

```text
C1V = 1000 - LED_ON_COUNT
```

대표값:

| ADC raw | 목표 LED ON count | C1V 개념값 | 의미 |
|---:|---:|---:|---|
| 0 | 0 | 1000 | LED OFF |
| 약 1024 | 약 250 | 약 750 | 약 25% |
| 약 2048 | 약 500 | 약 500 | 약 50% |
| 약 3072 | 약 750 | 약 250 | 약 75% |
| 4095 | 1000 | 0 | LED 최대 |

정수 나눗셈 때문에 중간값은 truncation이 발생할 수 있다.

---

## 8. PWM Clock 계산

기준 코드:

```text
SOSC 8 MHz
    ↓
FTM0 functional clock
    ↓ prescaler /8
Counter clock = 1 MHz
```

`MOD=999`:

```text
1000 counts × 1 us = 1 ms
fPWM = 1 / 1 ms = 1 kHz
```

이 역시 현재는 계산값이다.
실제 PWM frequency/duty 파형은 아직 측정하지 않았다.

---

## 9. 현재 검증 결과

입력 패키지의 기준 코드는 실제 프로젝트에서 Build되고 Board에서 동작 확인되었다.

| 항목 | 상태 |
|---|---|
| Compile / Link | PASS |
| Flash / Run | PASS |
| POT 변화 감지 | PASS |
| ADC→PWM 기능 경로 | PASS |
| LED 밝기 연속 변화 | PASS |
| ADC Register Snapshot | Pending |
| 실제 VREFH | Pending |
| ADC absolute accuracy | Not verified |
| 실제 PWM frequency | Pending |
| 실제 PWM duty | Pending |
| Moving Average | Not implemented |
| ADC Interrupt | Not implemented |
| ADC DMA | Not implemented |
| Hardware Trigger | Not implemented |

---

## 10. Calibration 검증 경계

현재 기준 코드는 Startup 시 Hardware Calibration을 수행한다.

```text
CAL  = 1
AVGE = 1
AVGS = 3 → 32 conversions
```

그러나 입력 자료의 Rev.13 최종 교차검수에서는 정확도 절차에 다음 사전 Clear가 포함된다.

```text
CLPS
CLP3
CLP2
CLP1
CLP0
CLPX
CLP9
```

현재 실제 동작 기준 코드에는 이 사전 Clear가 없다.

따라서 판정은 다음과 같이 유지한다.

```text
POT → ADC → PWM functional behavior = PASS
Calibration accuracy procedure      = REQUIRES CORRECTION / RECHECK
ADC absolute accuracy               = NOT VERIFIED
```

검증되지 않은 수정 코드를 동작 기준 코드에 바로 합치지 않는다.
보정 후보는 별도 branch/실습에서 Build → Board Run → Register 확인 → VREF/ADC 측정 순으로 검증한다.

---

## 11. Debugger 확인 변수

기준 코드에서 우선 확인할 변수:

```text
adc_raw_pot
adc_mv_pot
pwm_duty_percent
pwm_led_on_counts
pwm_compare
adc_conversion_count
```

검증 순서:

```text
adc_conversion_count 증가?
    ↓
adc_raw_pot가 POT에 따라 변함?
    ↓
adc_mv_pot 계산 일치?
    ↓
pwm_led_on_counts 계산 일치?
    ↓
pwm_compare 계산 일치?
    ↓
FTM C1V와 일치?
    ↓
LED 반응 일치?
```

---

## 12. 실측 전 기록하지 않는 값

현재 다음 값은 확정 결과로 기록하지 않는다.

- 실제 VREFH
- POT 최소/중간/최대의 실제 전압
- ADC absolute error
- 실제 1 kHz PWM frequency
- 실제 Duty 0/25/50/75/100%
- rise/fall time
- ADC0 정확한 DMAMUX SOURCE 번호
- ADC DMA 시 `R[0]` read에 따른 COCO clear runtime behavior

실측이 확보되면 `results/`에 별도 결과 문서를 추가한다.

---

## 13. 후속 실습 권장 순서

현재 baseline을 변경하지 않고 다음 순서로 확장한다.

```text
A. DMM으로 VREFH와 POT 전압 확인
B. ADC Register Snapshot 확보
C. Calibration correction candidate 별도 검증
D. Oscilloscope로 PWM frequency/duty 측정
E. 8-sample Software Moving Average
F. ADC Interrupt
G. ADC + DMAMUX + eDMA
H. Hardware Trigger + DMA
```

각 단계는 이전 단계의 PASS를 자동으로 상속하지 않는다.
