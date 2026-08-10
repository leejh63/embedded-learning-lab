---
title: S32K144 ADC to PWM Potentiometer Brightness Control Example
document_type: example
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

# S32K144 ADC to PWM Potentiometer Brightness Control Example

S32K144EVB-Q100의 R13 Potentiometer를 `PTC14 / ADC0_SE12`로 읽고,
12-bit ADC raw 값을 FTM0_CH1 PWM compare 값으로 변환하여
`PTD16` Green LED 밝기를 연속적으로 제어하는 직접 Register 접근 예제다.

현재 `main.c`는 입력 학습 패키지에서 **실제 Build/Run 및 Board 기능 동작이 확인된 기준 코드**를
내용 수정 없이 그대로 보존했다.

## 파일

```text
README.md
main.c
```

## 기준 코드 무결성

```text
SHA-256
679987b958b6b0fc7d1d0cebf839b8ebbc18b8ece2671aac066770f2e239eb31
```

원본 학습 패키지의 기준 SHA-256과 동일해야 한다.

## 하드웨어 경로

```text
R13 Potentiometer
    ↓
PTC14 / ADC0_SE12
    ↓
ADC0
    ↓
12-bit Raw 0..4095
    ↓
Integer Scaling
    ↓
FTM0_CH1
    ↓
PTD16 / Active-Low Green LED
```

## 현재 설정

| 항목 | 값 |
|---|---|
| ADC input | PTC14 / ADC0_SE12 |
| ADC resolution | 12-bit |
| ADC functional clock | 계산상 6 MHz |
| Sample time | 13 ADCK, 계산상 약 2.17 us |
| Trigger | Software |
| Conversion | One-shot |
| Completion | Polling |
| Result transfer | CPU Read |
| PWM output | PTD16 / FTM0_CH1 |
| PWM counter clock | 계산상 1 MHz |
| `MOD` | 999 |
| PWM frequency | 계산상 약 1 kHz |
| LED electrical behavior | Active-Low |

## 현재 검증 상태

```text
Compile / Link             = PASS
Flash / Run                = PASS
POT → ADC → PWM function   = PASS
Board brightness response  = PASS

ADC register snapshot      = Pending
Actual VREFH measurement   = Pending
ADC absolute accuracy      = NOT VERIFIED
PWM frequency/duty scope   = Pending
Moving average             = Not implemented
ADC interrupt              = Not implemented
ADC DMA                    = Not implemented
Hardware trigger           = Not implemented
```

## Calibration 주의

현재 코드에는 Startup Calibration이 들어 있으며 `CAL=1`, `AVGE=1`,
`AVGS=3(32 conversions)`를 사용한다.

그러나 입력 자료의 Rev.13 교차검수에서 정확도 절차에 포함되는
`CLPS`, `CLP3`, `CLP2`, `CLP1`, `CLP0`, `CLPX`, `CLP9` 사전 Clear가
현재 기준 코드에는 없다.

따라서 이 파일은 **실제 기능 동작이 확인된 baseline**으로 보존한다.
검증하지 않은 calibration 수정안을 이 파일에 섞지 않는다.
정확도 개선 코드는 별도 실습에서 Build/Run/Register/측정 검증 후 교체 여부를 판단한다.

## VREF 주의

코드는 `ADC_VREF_MV = 5000u`를 사용한다. 이는 환산 가정값이다.
실제 VREFH를 DMM으로 측정하지 않았으므로 `adc_mv_pot`을 실측 전압으로 확정하지 않는다.

## 관련 문서

- [ADC/PWM Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
- [ADC Hardware Fundamentals](../../../curriculum/s32k144/adc/adc-hardware-fundamentals.md)
- [ADC Core Conversion Registers](../../../curriculum/s32k144/register-reference/adc-core-conversion-registers.md)
- [ADC Control and Calibration Registers](../../../curriculum/s32k144/register-reference/adc-control-calibration-registers.md)
- [ADC to PWM Scaling and Moving Average](../../../curriculum/s32k144/adc/adc-pwm-scaling-and-moving-average.md)
- [ADC Verification and Troubleshooting](../../../curriculum/s32k144/adc/adc-verification-and-troubleshooting.md)
- [ADC Document Index](../../../references/s32k144-adc-document-index.md)
