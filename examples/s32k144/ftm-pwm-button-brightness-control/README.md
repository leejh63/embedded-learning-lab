---
title: S32K144 FTM PWM Button Brightness Control Example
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
last_verified: 2026-08-09
---

# S32K144 FTM PWM Button Brightness Control Example

FTM0_CH1을 이용해 PTD16의 Active-Low Green LED에 PWM을 출력하고, SW2(PTC12)를 누를 때마다 밝기를 5단계로 변경하는 직접 Register 접근 예제다.

현재 `main.c`는 제공된 S32DS/RTD 프로젝트에서 실제 Build되었고 S32K144EVB-Q100에서 정상 동작한 코드다.

## 파일

```text
README.md
main.c
```

## 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| Button | SW2 / PTC12 |
| PWM Output | PTD16 / FTM0_CH1 |
| Functional Clock | SOSCDIV1 8 MHz 경로 |
| Prescaler | /8 |
| `MOD` | 999 |
| 계산상 PWM | 약 1 kHz |

## 동작

```text
초기
Level 0 → C1V = 1000 → LED OFF

SW2 #1
Level 1 → C1V = 750  → 약 25% 밝기

SW2 #2
Level 2 → C1V = 500  → 약 50% 밝기

SW2 #3
Level 3 → C1V = 250  → 약 75% 밝기

SW2 #4
Level 4 → C1V = 0    → LED 100%

SW2 #5
Level 0 → C1V = 1000 → LED OFF
```

Green LED가 Active-Low이므로 FTM Logical High Duty와 실제 LED ON Duty는 반대 방향이다.

## 코드 구조

```text
main
├─ WDOG_Disable
├─ SOSC_Init_8MHz
├─ SPLL_Init_160MHz
├─ NormalRUNMode_Init_80MHz
├─ PORT_Init
├─ FTM0_PWM_Init
├─ PWM_SetBrightness
└─ main loop
   ├─ SW2_Read
   ├─ Button_DebounceDelay
   ├─ brightness level 갱신
   ├─ PWM_SetBrightness
   └─ Button release 대기
```

## FTM Channel 1 접근

현재 코드는 FTM0 Base와 Register Offset을 이용해 C1SC/C1V를 접근한다.

```c
#define FTM0_C1SC_OFFSET  (0x14u)
#define FTM0_C1V_OFFSET   (0x18u)
```

```text
IP_FTM0 + 0x14 → C1SC
IP_FTM0 + 0x18 → C1V
```

이 접근은 현재 Example의 Build/Board Run에서 실제 사용되었다. 다만 현재 RTD Header의 정식 Channel struct member 이름은 아직 별도 확인하지 않았다.

## Header compatibility

PCC FTM0 index는 다음 두 이름 중 현재 Header에 존재하는 항목을 선택한다.

```c
#if defined(PCC_FTM0_INDEX)
    #define FTM0_PCC_INDEX PCC_FTM0_INDEX
#elif defined(PCC_FLEXTMR0_INDEX)
    #define FTM0_PCC_INDEX PCC_FLEXTMR0_INDEX
#else
    #error "FTM0 PCC index macro is not defined."
#endif
```

Build 성공으로 compatibility wrapper 자체는 확인되었지만 실제 어느 branch가 선택되었는지는 기록하지 않았다.

Channel mode도 동일한 원칙으로 Mask가 존재하면 Mask를 사용하고, 그렇지 않으면 현재 실습에서 사용한 Raw 의미값 `0x28`을 사용한다.

## Hardware와 CPU 역할

CPU가 하는 일:

```text
Button 상태 읽기
→ Level 계산
→ C1V 변경
```

FTM Hardware가 하는 일:

```text
Counter 증가
→ C1V Compare
→ Output 전환
→ MOD에서 Period 반복
```

따라서 Main Loop가 Button Release를 기다리는 동안에도 PWM 출력은 유지된다.

## 현재 검증 상태

```text
Compile / Link             = PASS
Flash / Run                = PASS
SW2 input                  = PASS
PTD16 FTM0_CH1 output      = PASS
5-level brightness control = PASS
Register snapshot          = Pending
Oscilloscope waveform      = Pending
Measured 1 kHz / duty      = Pending
```

`1 kHz`와 각 Duty 값은 현재 Clock/Register 설정으로 계산한 값이다. 파형 실측 결과로 과장하지 않는다.

## Debug 변수

Debugger에서 다음 변수를 사용할 수 있다.

```text
g_brightnessLevel
g_currentCnv
g_buttonPressCount
```

## 관련 문서

- [FTM PWM Button Brightness Control Lab](../../../labs/s32k144/ftm-pwm-button-brightness-control.md)
- [FTM Counter, Channel and PWM](../../../curriculum/s32k144/ftm/ftm-counter-channel-and-pwm.md)
- [FTM Input Capture, Output Compare and Events](../../../curriculum/s32k144/ftm/ftm-input-capture-output-compare-and-events.md)
