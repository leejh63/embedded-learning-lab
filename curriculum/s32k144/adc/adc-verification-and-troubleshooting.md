---
title: S32K144 ADC to PWM Verification and Troubleshooting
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

# S32K144 ADC to PWM Verification and Troubleshooting

> [!NOTE]
> **Revision / verification boundary**
>
> 저장소의 현재 S32K144 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2와
> S32K1xx Data Sheet Rev.15이다. 이 문서의 상세 section 번호와 일부 직접 대조 내용에는
> 입력 학습 패키지에서 사용한 S32K144 standalone 자료 및 Rev.13 교차검수 흔적이 남아 있다.
> 따라서 설명 깊이와 최신 Revision 검증 완료 상태를 동일하게 취급하지 않는다.
> Rev.14.2 본문, 현재 RTD header, 실제 MCU Mask Set과의 최종 대조는 `OPEN-008` 추적 대상으로 둔다.

## 0. 목적

이 문서는 지금까지 설명한 ADC/PWM 구조를 실제로 검증하는 절차를 만든다.

기준 구현은 계속 다음 파일이다.

```text
`main.c`
```

현재 기준 코드의 데이터 경로:

```text
R13 POT
  ↓
PTC14 / ADC0_SE12
  ↓
ADC0
  ↓
adc_raw_pot
  ↓
adc_mv_pot
  ↓
pwm_led_on_counts
  ↓
pwm_compare
  ↓
FTM0 C1V
  ↓
PTD16 / FTM0_CH1
  ↓
Green LED
```

이 문서의 목표는 단순히:

```text
LED가 밝아진다
```

를 성공 판정으로 사용하지 않는 것이다.

대신:

```text
Analog Input
→ ADC Register
→ ADC Raw
→ Software Scaling
→ FTM Register
→ Pin Output
```

각 단계가 예상대로 동작하는지를 분리한다.

---

## 1. 검증의 기본 원칙

문제가 발생했을 때 처음부터 코드를 전부 다시 보지 않는다.

다음 순서로 경계를 하나씩 확인한다.

```text
[1] ADC가 계속 Conversion하는가?
        ↓
[2] Raw가 POT에 따라 변하는가?
        ↓
[3] mV 계산이 Raw와 수학적으로 일치하는가?
        ↓
[4] PWM Scaling 변수가 Raw와 일치하는가?
        ↓
[5] FTM C1V가 Software 변수와 일치하는가?
        ↓
[6] FTM Counter가 실제 동작하는가?
        ↓
[7] PTD16 MUX가 FTM0_CH1인가?
        ↓
[8] Board Active-Low LED가 예상 방향으로 반응하는가?
```

즉:

> **문제의 위치를 ADC / Software / FTM / Pin / Board로 분해한다.**

---

## 2. 현재 검증 상태와 미검증 상태를 구분

현재 기준 코드는 사용자가 실제 보드에서 Build/Run 및 동작을 확인한 코드다.

따라서 현재 기록 가능한 판정:

```text
Build                       : PASS
Board execution             : PASS
POT → LED brightness        : PASS
ADC/PWM functional path     : PASS
```

하지만 다음은 별도 계측이 없으면 확정하면 안 된다.

```text
PTC14 실제 전압             : NOT MEASURED
VREFH 실제 전압             : NOT MEASURED
ADC input settling waveform : NOT MEASURED
PTD16 정확한 1.000 kHz      : NOT MEASURED
PWM duty oscilloscope 측정  : NOT MEASURED
ADC absolute accuracy       : NOT MEASURED
Moving Average 실측 효과    : NOT YET VERIFIED
```

따라서 문서에서는:

```text
계산상 1 kHz
```

와:

```text
Oscilloscope로 1.000 kHz 측정 완료
```

를 구분한다.

---

## 3. 검증에 사용할 Watch 변수

현재 코드에 이미 존재:

```c
volatile uint32_t adc_raw_pot;
volatile uint32_t adc_mv_pot;
volatile uint32_t pwm_duty_percent;
volatile uint32_t pwm_led_on_counts;
volatile uint32_t pwm_compare;
volatile uint32_t adc_conversion_count;
```

추천 Watch 순서:

```text
1. adc_conversion_count
2. adc_raw_pot
3. adc_mv_pot
4. pwm_led_on_counts
5. pwm_duty_percent
6. pwm_compare
```

이 순서에는 이유가 있다.

```text
ADC가 살아있는가?
→ Raw는 살아있는가?
→ 계산은 맞는가?
→ PWM 명령은 맞는가?
```

를 위에서 아래로 추적할 수 있다.

---

## 4. `adc_conversion_count`를 가장 먼저 보는 이유

현재:

```c
result =
    IP_ADC0->R[0];

adc_conversion_count++;
```

이다.

따라서 정상 Main Loop에서는:

```text
ADC conversion complete
→ R[0] read
→ adc_conversion_count 증가
```

가 반복된다.

Debugger에서 Run 상태로 잠깐 실행한 뒤 값을 확인했을 때 count가 계속 증가한다면:

```text
SC1A software trigger
COCO completion
R[0] read
```

까지 최소 기능적으로 반복되고 있다는 강한 단서다.

반대로 값이 멈췄다면:

```text
ADC polling loop에서 정지
Fault
Breakpoint
Main loop 미진입
```

등을 먼저 확인한다.

---

## 5. 현재 코드의 Software Invariant

현재 코드는 수학적으로 다음 관계가 **항상** 성립해야 한다.

### ADC mV

```text
adc_mv_pot
=
(adc_raw_pot × 5000) / 4096
```

### LED ON Count

```text
pwm_led_on_counts
=
(adc_raw_pot × 1000) / 4095
```

### LED Duty %

```text
pwm_duty_percent
=
(adc_raw_pot × 100) / 4095
```

### Compare

```text
pwm_compare
=
1000 - pwm_led_on_counts
```

### Hardware Compare Register

`PWM_SetFromADC()` 실행 후:

```text
FTM0_C1V
=
pwm_compare
```

이어야 한다.

이 관계 중 하나라도 틀리면 Analog 회로를 의심하기 전에
해당 Software 단계부터 확인한다.

---

## 6. 대표 Raw를 이용한 계산 검산

### Raw = 0

```text
adc_mv_pot        = 0
pwm_led_on_counts = 0
pwm_duty_percent  = 0
pwm_compare       = 1000
```

### Raw = 1024

```text
adc_mv_pot
= 1024 × 5000 / 4096
= 1250

pwm_led_on_counts
= 1024 × 1000 / 4095
= 250

pwm_duty_percent
= 1024 × 100 / 4095
= 25

pwm_compare
= 750
```

### Raw = 2048

```text
adc_mv_pot        = 2500
pwm_led_on_counts = 500
pwm_duty_percent  = 50
pwm_compare       = 500
```

### Raw = 3072

정수 계산:

```text
adc_mv_pot        = 3750
pwm_led_on_counts = 750
pwm_duty_percent  = 75
pwm_compare       = 250
```

### Raw = 4095

```text
adc_mv_pot
= 4095 × 5000 / 4096
= 4998

pwm_led_on_counts = 1000
pwm_duty_percent  = 100
pwm_compare       = 0
```

---

## 7. POT 최소 / 중간 / 최대 검증

실제 POT에서 정확한 raw 값:

```text
0
2048
4095
```

를 반드시 얻어야 하는 것은 아니다.

실제 값에는:

```text
POT 끝단
VREF
ADC offset/gain
Ground
Supply
Quantization
Noise
```

가 영향을 준다.

따라서 정상 판정은 다음처럼 잡는다.

### 최소

```text
Raw가 낮은 영역
LED Duty가 낮은 영역
pwm_compare가 높은 영역
```

### 중간

```text
Raw가 대략 중앙 영역
pwm_compare도 대략 중앙
LED가 중간 밝기
```

### 최대

```text
Raw가 높은 영역
LED Duty가 높은 영역
pwm_compare가 낮은 영역
```

가장 중요한 것은:

```text
POT 증가
→ adc_raw_pot 증가
→ pwm_led_on_counts 증가
→ pwm_compare 감소
→ LED 밝기 증가
```

의 **단조 관계**다.

---

## 8. POT 3점 기록 양식

| 항목 | 최소 | 중간 | 최대 |
|---|---:|---:|---:|
| `adc_raw_pot` |  |  |  |
| `adc_mv_pot` |  |  |  |
| `pwm_led_on_counts` |  |  |  |
| `pwm_duty_percent` |  |  |  |
| `pwm_compare` |  |  |  |
| `FTM0_C1V` |  |  |  |
| LED 체감 밝기 |  |  |  |

판정:

```text
adc_raw: min < mid < max
pwm_led_on_counts: min < mid < max
pwm_compare: min > mid > max
```

이어야 한다.

---

## 9. ADC Register View — 초기화 완료 후 확인

`ADC0_Init()` 완료 뒤 확인할 핵심 Register:

```text
PCC_ADC0
ADC_CFG1
ADC_CFG2
ADC_SC2
ADC_SC3
ADC_SC1A
```

현재 코드의 기대 의미:

```text
PCC_ADC0.CGC = 1
PCC_ADC0.PCS = FIRCDIV2 선택

CFG1.MODE   = 01 → 12-bit
CFG1.ADIV   = 00 → /1
CFG1.ADICLK = 00 → ALTCLK1

CFG2.SMPLTS = 12

SC2.ADTRG   = 0 → Software Trigger
SC2.ACFE    = 0 → Compare OFF
SC2.DMAEN   = 0 → DMA OFF
SC2.REFSEL  = 00 → Primary Reference

SC3.CAL     = 0 → Calibration 종료
SC3.ADCO    = 0 → One-shot
SC3.AVGE    = 0 → 일반 HW Average OFF
```

---

## 10. Calibration 검증

Calibration 동작 중:

```text
SC3.CAL = 1
SC3.AVGE = 1
SC3.AVGS = 3
```

이며 완료 후 Hardware가:

```text
CAL = 0
```

으로 내리고 완료 조건을 만든다.

관찰할 값:

```text
SC3.CAL
SC1A.COCO

OFS
G
CLPS
CLP3
CLP2
CLP1
CLP0
CLPX
CLP9
```

목적은 특정 숫자를 외우는 것이 아니다.

```text
Calibration이 실행되고
Hardware calibration parameter가 만들어졌는가
```

를 확인하는 것이다.

---

## 11. Calibration Register를 임의 수정하지 않는다

다음은 관찰용이다.

```text
OFS
G
CLPx
```

이 값은 ADC Self Calibration이 만든 내부 보정값이다.

정상 학습에서는:

```text
Read / Record
```

까지만 수행하고 임의 값을 Write하지 않는다.

잘못된 값으로 덮어쓰면 ADC 정확도/선형성이 악화될 수 있다.

---

## 12. SC1A와 COCO 검증

현재 Conversion 시작:

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH(channel);
```

이후 기대:

```text
ADCH = 12
COCO = 0
```

Conversion 완료 후 `R[0]` read 전:

```text
COCO = 1
```

`R[0]` read 후:

```text
COCO = 0
```

가 된다.

---

## 13. Debugger Register View의 Read Side Effect 주의

ADC에서 중요한 함정:

```text
R[0] read
→ COCO clear
```

이다.

따라서 Debugger가 Peripheral Register View에서 `R[0]`을 자동 refresh하는 방식이라면
관찰 자체가 COCO 상태에 영향을 줄 가능성을 고려해야 한다.

즉:

```text
COCO를 보려고 Register View를 열어놨는데
Debugger가 RA도 계속 읽음
```

이면 Flag 관찰이 혼란스러워질 수 있다.

권장:

- `COCO` 상태를 확인할 때 `R[0]` auto-refresh 여부를 주의한다.
- 정확한 실시간 Flag timing을 Single Step으로 판단하지 않는다.
- Watch 변수 `adc_raw_pot`과 `adc_conversion_count`도 함께 사용한다.

---

## 14. 추천 Breakpoint A — ADC 초기화 완료

위치:

```c
ADC0_Init();

/* 여기 */
PORT_PWM_Init();
```

확인:

```text
CFG1
CFG2
SC2
SC3
Calibration registers
```

이 Breakpoint는 **초기화 결과 확인용**이다.

---

## 15. 추천 Breakpoint B — Conversion 완료 직후

함수:

```c
while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}

/* 여기 */
result =
    IP_ADC0->R[0];
```

이 시점의 논리적 기대:

```text
Polling 조건을 통과했으므로 COCO = 1
```

이다.

단 앞서 말한 Debugger `R[0]` auto-read side effect를 고려한다.

---

## 16. 추천 Breakpoint C — Result를 읽은 뒤

```c
result =
    IP_ADC0->R[0];

/* 여기 */
adc_conversion_count++;
```

확인:

```text
result = 0~4095
COCO는 R[0] read로 clear되는 방향
```

이다.

이 지점은 Raw 값 확인에 더 유리하다.

---

## 17. 추천 Breakpoint D — PWM Scaling 완료

```c
pwm_compare =
    PWM_PERIOD_COUNTS -
    pwm_led_on_counts;

FTM0_C1V_REG =
    pwm_compare;

/* 여기 */
```

확인:

```text
pwm_led_on_counts
pwm_duty_percent
pwm_compare
FTM0_C1V
```

관계가 정확한지 확인한다.

---

## 18. FTM Register View

현재 핵심:

```text
FTM0_SC
FTM0_CNT
FTM0_MOD
FTM0_C1SC
FTM0_C1V
FTM0_CNTIN
FTM0_POL
FTM0_CONF
PORTD_PCR16
```

기대:

```text
MOD = 999
CNTIN = 0
C1SC = 0x28
C1V = pwm_compare
POL = 0

SC.PS = 3
SC.CLKS = 3
SC.PWMEN1 = 1

PORTD_PCR16.MUX = 2
```

---

## 19. `CNT`는 Run 중 계속 바뀌어야 하는가

정상 실행 상태에서는 FTM Counter가:

```text
0 → 1 → 2 → ... → 999 → 0 ...
```

반복한다.

하지만 Breakpoint로 CPU를 Halt했을 때는 이야기가 달라진다.

현재 코드는 `FTM_CONF[BDMMODE]`를 별도 설정하지 않는다.

Reference Manual의 reset 값:

```text
BDMMODE = 00
```

이다.

이 모드에서는 Debug 진입 시:

```text
FTM Counter = Stopped
```

된다.

따라서 Breakpoint 상태에서:

```text
CNT가 멈췄다
```

고 해서 정상 Run에서도 PWM이 정지한다고 판단하면 안 된다.

---

## 20. Debug Halt 시 LED가 이상하게 보일 수 있는 이유

`BDMMODE=00`이면 Debug mode에서 FTM Counter가 멈춘다.

따라서 PWM이 특정 순간:

```text
HIGH
```

일 때 Halt하면 그 상태에 머물 수 있고,

```text
LOW
```

일 때 Halt하면 다른 상태에 머물 수 있다.

Active-Low LED에서는:

```text
HIGH Halt → LED OFF처럼 보임
LOW Halt  → LED ON처럼 보임
```

이 가능하다.

즉 Breakpoint 중 LED 밝기는 정상 Run의 평균 Duty를 대표하지 않는다.

---

## 21. `BDMMODE=11`의 의미

Reference Manual:

```text
BDMMODE = 11
→ Debug mode에서도 FTM Functional Mode
```

이다.

그러면 CPU가 Breakpoint로 Halt되어도 FTM PWM이 계속 동작할 수 있다.

하지만 이 설정을 무조건 권장하면 안 된다.

LED 실습에서는 비교적 안전하지만,
향후:

```text
Motor
Power stage
Inverter
Actuator
```

에서는:

```text
CPU control loop는 멈췄는데 PWM만 계속 동작
```

하는 위험한 상황을 만들 수 있다.

따라서 Debug mode behavior는 Application safety 정책으로 결정해야 한다.

---

## 22. Breakpoint는 Timing 측정 도구가 아니다

Single Step:

```text
SC1 write
Step
COCO
Step
R read
```

식으로 관찰하면 실제 Run 상태의 시간 간격이 완전히 왜곡된다.

Debugger는:

```text
Register 상태 / 데이터 흐름
```

을 보는 데 사용하고,

정확한:

```text
ADC conversion time
PWM period
sampling jitter
latency
```

는 Oscilloscope / Logic Analyzer / Timer timestamp 같은 방법으로 검증해야 한다.

---

## 23. Troubleshooting Decision Tree

### 증상: LED가 전혀 반응하지 않음

먼저:

```text
adc_conversion_count 증가?
```

#### NO

ADC/Main 실행 문제부터 확인.

```text
Main 진입?
ADC polling에 갇힘?
COCO?
Clock?
Fault?
```

#### YES

다음:

```text
POT를 돌릴 때 adc_raw_pot 변화?
```

---

## 24. Raw가 안 변함

확인 순서:

```text
SC1A.ADCH = 12 ?
      ↓
COCO 완료가 반복되는가?
      ↓
CFG1.MODE = 12-bit ?
      ↓
CFG2.SMPLTS 정상?
      ↓
SC2.ADTRG = 0 ?
      ↓
PCC ADC Clock 정상?
      ↓
PTC14 / ADC0_SE12 실제 연결?
      ↓
VREF / Analog source
```

Software 계산/PWM을 보기 전에 ADC 경계를 먼저 해결한다.

---

## 25. Raw는 변하는데 mV가 이상함

ADC 자체보다 먼저 Software 식을 확인한다.

```text
adc_mv_pot
?=
adc_raw_pot × 5000 / 4096
```

정확히 이 식과 맞는데 실제 전압과 다르다면:

```text
ADC_VREF_MV=5000 가정
```

이 실제 VREF와 맞는지 검토한다.

중요:

```text
ADC_VREF_MV
```

는 Hardware VREF를 설정하는 Register가 아니다.

Software 환산용 상수다.

---

## 26. Raw와 mV는 정상인데 Duty가 이상함

확인:

```text
pwm_led_on_counts
?=
raw × 1000 / 4095

pwm_duty_percent
?=
raw × 100 / 4095

pwm_compare
?=
1000 - pwm_led_on_counts
```

이 중 어느 단계에서 처음 값이 어긋나는지 찾는다.

---

## 27. `pwm_compare`는 변하는데 LED가 안 변함

Software Scaling 이후 문제다.

확인:

```text
FTM0_C1V == pwm_compare ?
```

#### NO

FTM register access / code path 확인.

#### YES

다음:

```text
FTM0_SC.CLKS
FTM0_SC.PS
FTM0_SC.PWMEN1
FTM0_MOD
FTM0_C1SC
PORTD_PCR16.MUX
```

을 확인한다.

---

## 28. C1V도 정상인데 LED 방향이 반대

Board LED는 Active-Low다.

정상 관계:

```text
Raw 증가
→ LED_ON_Count 증가
→ C1V 감소
→ Low 구간 증가
→ LED 밝기 증가
```

만약 Code에서:

```c
pwm_compare =
    pwm_led_on_counts;
```

처럼 반전을 제거하면:

```text
Raw 증가
→ C1V 증가
→ FTM High 구간 증가
→ Active-Low LED OFF 구간 증가
```

로 밝기 방향이 반대가 된다.

---

## 29. Failure Injection 1 — Software VREF 상수만 변경

안전한 Software 실험 예:

```c
#define ADC_VREF_MV (3300u)
```

로 바꾸되 Hardware 설정은 그대로 둔다.

예상:

```text
adc_raw_pot
→ 변화 없음

pwm_compare
→ 변화 없음

LED 밝기
→ 변화 없음

adc_mv_pot
→ 5 V 기준보다 작게 표시
```

이 실험이 보여주는 것:

```text
ADC_VREF_MV
= ADC Hardware reference 설정
```

이 아니라:

```text
ADC_VREF_MV
= Software 표시용 환산 상수
```

라는 점.

실험 후 원래 값으로 복구한다.

---

## 30. Failure Injection 2 — ADC Channel 31

실험 개념:

```text
ADCH = 31
```

은 Conversion subsystem disable 값이다.

현재 `ADC0_ReadChannel()`은:

```text
SC1A write
→ COCO가 1 될 때까지 무한 Polling
```

이므로 Channel 31을 전달하면 Conversion이 시작되지 않아
Polling에서 빠져나오지 못할 수 있다.

이 실험이 보여주는 것:

```text
현재 Polling 코드에는 Timeout이 없음
```

이다.

주의:

- 의도적으로 Debugger가 멈추는 것을 확인하는 실험이다.
- Board를 손상시키는 실험은 아니지만 Application은 멈춘다.
- Debug reset/restart 방법을 준비한 뒤 수행한다.
- 정상 코드에는 다시 Channel 12를 복원한다.

---

## 31. Failure Injection 3 — 8-bit로 바꾸고 Scaling 그대로 유지

`CFG1.MODE`를 8-bit로 변경했다고 가정한다.

ADC Raw:

```text
0~255
```

로 바뀐다.

그런데 Software는 여전히:

```text
ADC_MAX_CODE = 4095
```

를 사용하면:

```text
최대 Raw 255
→ LED ON count ≈ 62
→ Duty 약 6%
```

밖에 나오지 않는다.

이 실험은:

```text
Hardware resolution 설정
↔
Software scaling 상수
```

가 반드시 같이 바뀌어야 한다는 것을 보여준다.

---

## 32. Failure Injection 4 — Active-Low 반전 제거

임시로:

```c
pwm_compare =
    pwm_led_on_counts;
```

로 변경.

예상:

```text
POT 증가
→ LED가 어두워지는 방향
```

으로 바뀐다.

목적:

```text
FTM High-True
+
Board Active-Low
```

관계를 몸으로 확인.

테스트 후 원래 코드로 복구한다.

---

## 33. Failure Injection 5 — FTM Counter Stop

FTM `SC.CLKS=0` 상태는 Counter Stop이다.

의도적으로 Counter를 정지하면:

```text
C1V Software 값은 바뀔 수 있음
하지만 1 kHz PWM Counter는 동작하지 않음
```

이 된다.

이를 통해:

```text
C1V가 바뀐다
≠
PWM Hardware가 실제 run 중이다
```

를 확인할 수 있다.

이 실험은 이전 FTM 학습과 중복되므로 필수는 아니다.

---

## 34. Sample Time 실험은 무조건 짧게 만들지 않는다

`SMPLTS`를 줄이면 ADC Sampling time이 짧아진다.

하지만 관찰을 위해 무작정 최소값으로 내리는 것은 권장하지 않는다.

검토해야 하는 것:

```text
ADC Data Sheet minimum sample time
Source impedance
Sampling capacitance
Board C5
ADCK
```

현재 Data Sheet의 12-bit ADC 특성에서는 Sample Time 최소 조건과 Source Impedance 조건을 제공한다.

따라서 실험은:

```text
Datasheet 허용 범위 안에서
```

만 수행한다.

그리고 현재 Board의 POT+C5 조건에서는 Sample Time을 줄여도
눈에 띄는 차이가 없을 가능성도 있다.

```text
차이가 안 보임
```

이 곧 `SMPLTS`가 의미 없다는 뜻은 아니다.

---

## 35. Moving Average 검증은 현재 기준 코드와 분리

중요:

현재 verified reference code에는 아직:

```text
8-sample Moving Average
```

가 실제 구현되어 있지 않다.

Scaling/Moving Average 문서에서 제시한 Filter code는:

```text
학습용 확장 후보
```

다.

따라서 결과를 다음처럼 분리한다.

```text
Baseline ADC→PWM
→ 이미 Build/Run 확인

Moving Average Extension
→ 구현 후 별도 Build/Run 확인 필요
```

둘을 하나의 검증 상태로 섞지 않는다.

---

## 36. Moving Average 구현 후 추가할 Watch 변수

추천:

```text
adc_filtered_raw
adc_filter_sum
adc_filter_index
adc_filter_count
```

그리고 기존:

```text
adc_raw_pot
```

과 비교한다.

정상 invariant:

```text
0 <= adc_filter_index < 8

0 <= adc_filter_count <= 8

0 <= adc_filter_sum <= 32760

0 <= adc_filtered_raw <= 4095
```

이다.

---

## 37. Filter Startup 검증

Count 방식 기준:

첫 Sample:

```text
filter_count = 1
filtered = sample1
```

두 번째:

```text
filter_count = 2
filtered = (sample1+sample2)/2
```

...

8번째:

```text
filter_count = 8
filtered = 8-sample average
```

그 이후:

```text
filter_count = 8 유지
old sample 빼기
new sample 더하기
```

가 되어야 한다.

---

## 38. Filter Circular Index 검증

정상 sequence:

```text
0
1
2
3
4
5
6
7
0
1
...
```

이다.

다음은 버그:

```text
8
9
...
```

배열 범위를 넘어가면 Memory corruption 가능.

따라서 Watch에서 `index`를 보는 것은 단순한 편의가 아니라
메모리 안전 검증이다.

---

## 39. Rolling Sum 검증

새 Sample이 들어올 때:

```text
S_new
=
S_old - old_sample + new_sample
```

이 성립해야 한다.

검증 방법:

- `adc_filter_sum`
- 현재 덮어쓸 `buffer[index]`
- `new_sample`

을 기록하고 수동 계산한다.

예:

```text
S_old = 16000
old   = 1900
new   = 2100
```

이면:

```text
S_new = 16200
```

이어야 한다.

---

## 40. Filter 정적 입력 테스트

POT를 움직이지 않고 일정 위치 유지.

기록:

```text
Raw sequence:
2046
2051
2048
2044
2050
2047
2052
2046

Filtered:
...
```

정상 기대:

```text
Raw는 조금 흔들릴 수 있음
Filtered는 Raw보다 변화 폭이 작아지는 경향
```

이다.

단 실제 Noise가 매우 작으면 두 값 차이가 거의 없을 수도 있다.

---

## 41. Filter Step Response 테스트

POT를 한 위치에서 다른 위치로 비교적 빠르게 이동.

기대:

```text
Raw
→ 새 위치로 빠르게 이동

Filtered
→ 여러 sample에 걸쳐 따라감
```

이는 Filter 오류가 아니라 Moving Average의 정상 특성이다.

---

## 42. Software-only Filter Test Vector

Board Noise와 분리하여 Algorithm 자체만 검증하고 싶다면
고정 Test Vector를 사용할 수 있다.

예:

```text
1000
1000
1000
1000
1000
1000
1000
1000
```

8개 후:

```text
filtered = 1000
```

그 뒤 새 값 3000을 넣으면:

```text
1개 교체 → 1250
2개 교체 → 1500
3개 교체 → 1750
4개 교체 → 2000
5개 교체 → 2250
6개 교체 → 2500
7개 교체 → 2750
8개 교체 → 3000
```

이 된다.

이 Test Vector는 Hardware와 무관하게 Filter 구현만 검증한다.

---

## 43. Moving Average 결과 기록 양식

| Sample # | Raw | Old sample | Rolling Sum | Count | Index | Filtered |
|---:|---:|---:|---:|---:|---:|---:|
| 1 |  |  |  | 1 | 1 |  |
| 2 |  |  |  | 2 | 2 |  |
| 3 |  |  |  | 3 | 3 |  |
| 4 |  |  |  | 4 | 4 |  |
| 5 |  |  |  | 5 | 5 |  |
| 6 |  |  |  | 6 | 6 |  |
| 7 |  |  |  | 7 | 7 |  |
| 8 |  |  |  | 8 | 0 |  |
| 9 |  |  |  | 8 | 1 |  |

---

## 44. Filter 적용 전/후 비교 양식

### POT 고정

| 항목 | Filter 전 | Filter 후 |
|---|---:|---:|
| Raw minimum |  |  |
| Raw maximum |  |  |
| Raw range |  |  |
| Output minimum |  |  |
| Output maximum |  |  |
| Output range |  |  |

현재 측정에서는:

```text
Filtered range가 Raw range보다 줄어드는가?
```

를 본다.

단 sample 수와 관찰 시간은 동일하게 맞추는 것이 좋다.

---

## 45. ADC Raw는 정상인데 실제 전압과 안 맞는 경우

분리 순서:

```text
[1] Software 계산식은 맞는가?
[2] ADC_VREF_MV 가정은 맞는가?
[3] VREFH/VREFL 실제 값은?
[4] PTC14 실제 Vin은?
[5] ADC calibration은 수행됐는가?
[6] source impedance/sample time 문제는?
[7] ADC electrical error 범위는?
```

실제 전압계를 사용하지 않았다면:

```text
VREFH가 정확히 5.000 V다
PTC14가 정확히 2.500 V다
```

라고 단정하지 않는다.

---

## 46. ADC Saturation

이상적인 입력 범위:

```text
VREFL ≤ VADIN ≤ VREFH
```

이다.

Raw:

```text
낮은 입력 → 0 부근
높은 입력 → 4095 부근
```

에서 Saturation한다.

중요:

> ADC code가 Saturation한다고 해서 입력 과전압이 안전하다는 뜻은 아니다.

외부 Sensor를 추가할 때:

```text
VADIN 허용 범위
Absolute maximum
Injection current
Protection
```

을 Data Sheet에서 별도 확인해야 한다.

---

## 47. 하드웨어 손상 관점의 실험 금지

이 학습에서 Failure Injection은 Software/Register 오류를 의도적으로 만드는 범위로 제한한다.

다음은 실험하지 않는다.

```text
ADC Pin에 VREFH/VDD보다 높은 외부 전압 강제
Pin에 음전압 인가
GPIO output끼리 서로 반대 level로 직접 연결
전원/GND 잘못 연결
Scope ground를 signal pin에 연결
```

"ADC가 어떻게 망가지는지 보자"는 방식의 Failure Injection은 하지 않는다.

---

## 48. 측정장비 확보 후 — DMM 측정 계획

현재 장비가 없다면 이 항목은 **Template**으로 유지한다.

기본 연결:

```text
DMM COM
→ Board GND

DMM V probe
→ 측정하려는 Signal node
```

POT ADC:

```text
PTC14 / ADC0_SE12 node
```

를 측정한다.

단 실제 Header/Test point를 사용할 때는
회로도에서 해당 Node가 맞는지 먼저 확인한다.

---

## 49. DMM 측정 항목

| 항목 | 예상 | 실제 | 판정 |
|---|---:|---:|---|
| VREFH - VREFL | 코드 가정상 약 5 V |  |  |
| POT 최소 Vin | VREFL 부근 |  |  |
| POT 중간 Vin | 중간 영역 |  |  |
| POT 최대 Vin | VREFH 부근 |  |  |

그리고 동시에:

```text
DMM Vin
ADC Raw
adc_mv_pot
```

을 기록한다.

---

## 50. DMM과 ADC 값 비교

측정 예:

```text
DMM Vin = 2.48 V
ADC Raw = 2030
adc_mv_pot = 2478 mV
```

같이 기록한다.

오차 계산 후보:

```text
Error_mV
=
ADC_display_mV - DMM_mV
```

절대값:

```text
|Error_mV|
```

도 기록한다.

단 DMM 자체 정확도와 VREF measurement accuracy도 고려해야 한다.

---

## 51. Oscilloscope — PTD16 PWM

Probe:

```text
Probe tip → PTD16 / LEDRGB_GREEN node의 접근 가능한 지점
Ground clip → Board GND
```

확인:

```text
PWM period
PWM frequency
HIGH time
LOW time
Duty
```

중간 Duty에서 측정하는 것이 가장 좋다.

---

## 52. 왜 0%/100% Duty에서는 Frequency 측정이 곤란한가

ADC 최소:

```text
C1V=1000
→ Output HIGH steady
```

ADC 최대:

```text
C1V=0
→ Output LOW steady
```

둘은 edge가 없으므로 Oscilloscope의 frequency measurement가 의미 없을 수 있다.

따라서:

```text
C1V ≈ 500
```

같은 중간 Duty에서:

```text
Period ≈ 1 ms
Frequency ≈ 1 kHz
```

를 측정한다.

---

## 53. Oscilloscope 예상 파형 — 약 25% LED Duty

예:

```text
ADC ≈ 1024
C1V ≈ 750
```

FTM High-True:

```text
|<------------ 1 ms ------------>|

HIGH  ______________________
     |                      |
LOW  |                      |____
     0                   750 us  1 ms
```

대략:

```text
HIGH ≈ 750 us
LOW  ≈ 250 us
```

Active-Low LED:

```text
LED ON ≈ 250 us
→ 25%
```

이다.

---

## 54. Oscilloscope 예상 파형 — 약 75% LED Duty

ADC ≈ 3072:

```text
C1V ≈ 250
```

```text
HIGH  ______
     |      |
LOW  |      |________________
     0   250 us              1 ms
```

대략:

```text
HIGH ≈ 250 us
LOW  ≈ 750 us
```

Active-Low LED:

```text
LED ON ≈ 75%
```

이다.

---

## 55. Analog node와 PWM node는 다른 측정이다

PTC14:

```text
Analog DC / slowly changing voltage
```

PTD16:

```text
Digital PWM waveform
```

이다.

둘을 측정할 때 Scope 설정도 달라진다.

PTC14:

```text
Noise
step response
settling
```

을 보는 것이 목적.

PTD16:

```text
period
duty
logic level
```

을 보는 것이 목적.

---

## 56. C5와 POT Step Response 측정

POT를 빠르게 움직였을 때 ADC node가 즉시 이상적인 Step으로 바뀌지 않을 수 있다.

보드의:

```text
POT source resistance
+
C5 0.1 uF
```

가 Analog low-pass 성격을 만들기 때문이다.

측정장비 확보 후:

```text
PTC14 voltage step
```

을 Scope로 관찰하면 ADC 하드웨어 기초의 RC 설명과 실제 파형을 연결할 수 있다.

다만 POT를 손으로 돌리는 방식은 정확한 electrical step source가 아니므로,
정량 RC 측정에는 별도의 controlled signal source가 더 적합하다.

---

## 57. Moving Average 적용 전/후 Scope에서 무엇이 바뀌는가

Moving Average는 ADC 이후 Software 영역에 있다.

따라서:

```text
PTC14 Analog waveform
```

자체는 Filter 적용 전후 동일해야 한다.

달라지는 것은:

```text
PWM C1V update sequence
→ PTD16 duty 변화
```

이다.

즉 Software Filter가 Analog Pin noise를 물리적으로 제거하는 것은 아니다.

---

## 58. Debugging Layer 표

| Layer | 확인 대상 | 정상 근거 |
|---|---|---|
| Board Analog | POT/PTC14 | DMM/Scope |
| ADC Clock | PCC/CFG1 | Register |
| ADC Trigger | SC1A/ADTRG | Register |
| ADC Complete | COCO/count | Register/Watch |
| ADC Result | R0/raw | Register/Watch |
| Scaling | mV/duty/compare | Watch |
| FTM Config | SC/MOD/C1SC | Register |
| FTM Compare | C1V | Register |
| Pin MUX | PCR16 | Register |
| Physical PWM | PTD16 | Scope |
| LED | Brightness | Visual |

이 표대로 위에서 아래로 내려가면
Software/Hardware 경계를 잃지 않는다.

---

## 59. 증상별 빠른 진단표

| 증상 | 먼저 볼 것 |
|---|---|
| 프로그램 멈춤 | `adc_conversion_count`, COCO |
| Raw 고정 | ADCH, COCO, ADC clock, analog input |
| Raw 정상 / mV 이상 | `ADC_RawToMv`, VREF 가정 |
| Raw 정상 / duty 고정 | Scaling 변수 |
| Compare 정상 / LED 고정 | C1V, FTM SC, PCR16 |
| LED 방향 반대 | Active-Low inversion |
| Breakpoint 때 LED 이상 | `FTM_CONF.BDMMODE` |
| 값 흔들림 | Raw sequence, analog noise, filtering |
| Filter 출력 너무 늦음 | N, sample period |
| Filter startup 낮음 | 초기 buffer/count 처리 |
| DMA 확장 buffer 안 참 | DMAEN→DMAMUX→ERQ→TCD |

---

## 60. 필수 실습 기록 양식

### Baseline

```text
Date:
Board:
MCU:
Reference code:
Build:
Flash:
Run:
```

#### ADC

```text
POT Minimum Raw:
POT Mid Raw:
POT Maximum Raw:

Minimum mV display:
Mid mV display:
Maximum mV display:
```

#### PWM

```text
Minimum C1V:
Mid C1V:
Maximum C1V:

Minimum LED Duty:
Mid LED Duty:
Maximum LED Duty:
```

#### Functional Result

```text
POT rotation direction:
Raw monotonic:
LED brightness monotonic:
Unexpected behavior:
```

---

## 61. Moving Average 확장 기록 양식

```text
Filter implementation version:
Build:
Run:

Filter size:
Startup strategy:
Sampling method:
Fixed sample period?:
```

#### Steady input

```text
Raw min:
Raw max:
Raw range:

Filtered min:
Filtered max:
Filtered range:
```

#### Step input

```text
Before Raw:
After Raw:
Samples until filtered settles:
Observed response:
```

---

## 62. 현재 실습의 정상 판정 기준

현재 **verified baseline code** 기준으로 다음을 만족하면 기능적으로 정상으로 본다.

```text
1. ADC conversion count가 지속 증가한다.
2. POT를 움직이면 adc_raw_pot가 단조 방향으로 변화한다.
3. Raw는 0~4095 범위다.
4. adc_mv_pot는 현재 정수식과 일치한다.
5. pwm_led_on_counts는 0~1000 범위다.
6. pwm_compare는 1000~0 방향으로 움직인다.
7. FTM0_C1V가 pwm_compare를 따른다.
8. PTD16은 FTM0_CH1 MUX다.
9. POT 증가에 따라 Green LED가 밝아진다.
```

정확한 전압/주파수/ADC accuracy는 계측 전에는 별도 미검증 항목이다.

---

## 63. Filter 정상 판정 기준

Moving Average extension을 구현한 뒤:

```text
1. raw는 기존처럼 정상이다.
2. filter_count는 0~8 범위를 벗어나지 않는다.
3. filter_index는 0~7을 순환한다.
4. filter_sum은 0~32760 범위다.
5. filtered_raw는 0~4095 범위다.
6. 정적 입력에서 filtered 변동 폭이 감소하는 경향을 보인다.
7. Step 입력에서 Raw보다 Filtered가 늦게 따라간다.
8. PWM은 filtered_raw 기준으로 갱신된다.
9. 8개가 찬 이후 old sample 제거/new sample 추가가 정상이다.
```

---

## 64. “정상 동작”과 “정확한 동작”을 구분

LED가 POT에 따라 밝아지면:

```text
Functional behavior PASS
```

라고 할 수 있다.

그러나 이것만으로:

```text
ADC absolute accuracy PASS
PWM exact 1.000 kHz PASS
VREF exactly 5.000 V
Sampling settling verified
```

라고 할 수는 없다.

따라서 검증 레벨:

```text
Level 1: Visual Function
Level 2: Debugger Register/Data
Level 3: Electrical Measurement
Level 4: Timing/Accuracy Quantification
```

로 나누는 것이 좋다.

---

## 65. 검증·트러블슈팅 문서 핵심 학습 결과

이 문서의 핵심은 특정 Register 값을 외우는 것이 아니다.

문제가 생기면:

```text
Analog
↓
ADC Hardware
↓
ADC Result
↓
Software
↓
FTM Hardware
↓
Pin
↓
Board
```

중 **어느 경계까지 정상인지 증명하는 습관**을 만드는 것이다.

예:

```text
Raw 변화 확인
→ Analog→ADC 경로는 최소 기능 정상

pwm_compare 변화 확인
→ ADC→Software scaling 정상

C1V 변화 확인
→ Software→FTM register 정상

Scope PWM 확인
→ FTM→Pin 정상

LED 밝기 확인
→ Pin→Board load 정상
```

이런 방식이면 “코드가 안 돼요”가 아니라:

```text
ADC R0까지는 정상인데 FTM C1V가 갱신되지 않는다.
```

처럼 원인을 좁혀 말할 수 있다.

---

## 66. 검증·트러블슈팅 문서 확인 문제

1. LED가 밝아진다는 사실만으로 ADC absolute accuracy까지 검증됐다고 볼 수 있는가?
2. `adc_conversion_count`가 증가하면 ADC 경로의 어디까지 정상이라는 단서를 얻을 수 있는가?
3. `adc_mv_pot`이 실제 전압과 다를 때 ADC부터 의심하기 전에 어떤 Software 식을 확인해야 하는가?
4. `ADC_VREF_MV`를 3300으로 바꾸면 ADC Raw 자체도 바뀌는가?
5. Raw는 정상인데 `pwm_compare`가 고정이면 어느 Layer를 먼저 볼 것인가?
6. `pwm_compare`와 C1V는 정상인데 LED가 고정이면 어떤 Register들을 확인할 것인가?
7. COCO를 Debugger로 관찰할 때 R0 auto-refresh를 조심해야 하는 이유는?
8. `R[0]` read는 COCO에 어떤 영향을 주는가?
9. Breakpoint 상태에서 FTM CNT가 멈출 수 있는 이유는?
10. 현재 코드가 FTM CONF를 설정하지 않는다면 Reset `BDMMODE`는 무엇인가?
11. `BDMMODE=11`의 장점과 위험은?
12. Breakpoint로 PWM frequency를 측정하면 안 되는 이유는?
13. POT 최소/중간/최대에서 가장 중요한 것은 정확히 0/2048/4095가 나오는 것인가, 단조 관계인가?
14. Channel 31 Failure Injection에서 프로그램이 멈출 수 있는 이유는?
15. 8-bit로 바꾸고 ADC_MAX_CODE=4095를 유지하면 최대 LED Duty가 낮아지는 이유는?
16. Active-Low 반전을 제거하면 LED 방향이 왜 바뀌는가?
17. Moving Average baseline 검증과 기존 verified code의 검증 상태를 왜 분리해야 하는가?
18. Filter index가 8 이상으로 올라가면 어떤 위험이 있는가?
19. `filter_sum`의 8-sample 최대값은 얼마인가?
20. Moving Average Step response가 느린 것은 항상 버그인가?
21. Scope로 정확한 PWM frequency를 볼 때 왜 중간 Duty를 사용하는 것이 좋은가?
22. DMM 측정 시 COM probe는 어디에 연결해야 하는가?
23. Scope ground clip을 signal pin에 연결하면 안 되는 이유는?
24. Software Moving Average를 적용하면 PTC14 Analog waveform 자체가 바뀌는가?
25. “Functional PASS”와 “Electrical/Accuracy PASS”를 왜 분리해야 하는가?

---

## 67. 출처 추적

| 내용 | 기준 자료 |
|---|---|
| 현재 기준 코드 / Watch 변수 / Scaling | [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c) |
| POT/PTC14 / C5 / D11 Board 회로 | S32K144EVB-Q100 Schematic |
| ADC Conversion 완료 / COCO | S32K144 Reference Manual Ch.35 |
| `Rn` Read와 COCO Clear | S32K144 Reference Manual §35.4.1 / §35.5.4 |
| Sample Time / conversion process | S32K144 Reference Manual §35.5.4.5 |
| ADC electrical conditions / source impedance | S32K1xx Data Sheet Rev.15 §7.4.1 |
| FTM Debug behavior / BDMMODE | S32K144 Reference Manual §38.4.22 / §38.5.30 |
| FTM High-True EPWM | S32K144 Reference Manual §38.5.7 |
| Stage 계획 | 입력 학습 패키지의 문서화 계획 |

## 저장소 분류 메모

이 문서는 실제로 재현된 단일 고장 사건의 사후 분석이 아니라,
ADC→PWM 경로를 단계별로 확인하기 위한 **검증 방법과 트러블슈팅 절차**다.
따라서 `debugging/` 사건 기록이 아니라 `curriculum/`에 둔다.
실제 실패를 재현하고 원인·수정·재검증 증거가 생기면 별도의
`debugging/s32k144/` 문서로 분리한다.

## 관련 문서

- [ADC Hardware Fundamentals](adc-hardware-fundamentals.md)
- [ADC to PWM Scaling and Moving Average](adc-pwm-scaling-and-moving-average.md)
- [ADC/PWM Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
- [ADC/PWM Example](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/)
