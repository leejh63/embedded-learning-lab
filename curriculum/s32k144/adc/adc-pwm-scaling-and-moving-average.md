---
title: S32K144 ADC to PWM Scaling and Moving Average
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

# S32K144 ADC to PWM Scaling and Moving Average

> [!NOTE]
> **Revision / verification boundary**
>
> 저장소의 현재 S32K144 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2와
> S32K1xx Data Sheet Rev.15이다. 이 문서의 상세 section 번호와 일부 직접 대조 내용에는
> 입력 학습 패키지에서 사용한 S32K144 standalone 자료 및 Rev.13 교차검수 흔적이 남아 있다.
> 따라서 설명 깊이와 최신 Revision 검증 완료 상태를 동일하게 취급하지 않는다.
> Rev.14.2 본문, 현재 RTD header, 실제 MCU Mask Set과의 최종 대조는 `OPEN-008` 추적 대상으로 둔다.

## 0. 목적

앞선 ADC 학습 문서에서는 ADC 입력 회로, ADC Register, Trigger, Polling/Interrupt,
DMA까지 ADC를 둘러싼 Hardware 구조를 분석했다.

ADC→PWM Application Data Path에서는 다시 **현재 실제 동작 코드의 Application Data Path**로 돌아온다.

현재 기준 코드:

```text
R13 POT
  ↓
ADC0_SE12
  ↓
12-bit ADC Raw
  ↓
adc_raw_pot
  ├─ Raw → mV
  └─ Raw → PWM LED ON count
          ↓
      Active-Low 보상
          ↓
       FTM0 C1V
          ↓
      PTD16 PWM
          ↓
      Green LED
```

이 문서의 범위:

```text
1. ADC Raw가 무엇을 의미하는가
2. 4096과 4095를 왜 구분하는가
3. Raw → mV 정수 환산
4. Raw → PWM Duty 정수 환산
5. Active-Low LED와 C1V 반전
6. 정수 나눗셈의 truncation
7. overflow 검증
8. 8-sample Moving Average
9. Circular Buffer / Rolling Sum
10. Filter startup 처리
11. /8과 >>3
12. Filter delay / noise trade-off
13. Hardware Average와 Software Moving Average 비교
```

Debugger 검증, Failure Injection, 측정 양식은 문서가 지나치게 커지는 것을 막기 위해
**검증·트러블슈팅 문서**에서 별도로 정리한다.

---

## 1. 기준은 현재 동작 코드다

현재 코드의 ADC 관련 상수:

```c
#define ADC_CODE_COUNT   (4096u)
#define ADC_MAX_CODE     (4095u)
#define ADC_VREF_MV      (5000u)
```

현재 PWM:

```c
#define PWM_MOD           (999u)
#define PWM_PERIOD_COUNTS (PWM_MOD + 1u)
```

즉:

```text
ADC:
4096 quantization levels
Raw code = 0 ~ 4095

PWM:
Counter = 0 ~ 999
Period = 1000 counts
```

이다.

현재 코드가 실제로 사용하는 두 Scaling:

```c
adc_mv_pot =
    (adc_raw_pot * 5000u) / 4096u;
```

```c
pwm_led_on_counts =
    (adc_raw_pot * 1000u) / 4095u;
```

분모가 서로 다르다.

이 차이는 실수나 우연이 아니라 **두 계산의 목적이 다르기 때문**이다.

---

## 2. 4096과 4095는 무엇이 다른가

12-bit:

```text
2^12 = 4096
```

가능한 binary pattern:

```text
0000 0000 0000
...
1111 1111 1111
```

decimal:

```text
0
...
4095
```

따라서:

```text
ADC_CODE_COUNT = 4096
→ 가능한 Code/Quantization Level의 개수

ADC_MAX_CODE = 4095
→ 표현 가능한 가장 큰 Raw Code
```

이다.

비유:

```text
0번 방 ~ 4095번 방
```

이 있으면:

```text
방 번호 최대 = 4095
방 개수 = 4096
```

인 것과 같다.

---

## 3. ADC의 물리적인 1 LSB

최신 S32K1xx Data Sheet는 ADC 1 LSB를 다음과 같이 정의한다.

```text
1 LSB = (VREFH - VREFL) / 2^N
```

12-bit이면:

```text
1 LSB = (VREFH - VREFL) / 4096
```

현재 코드가 가정하는:

```text
VREFH = 5000 mV
VREFL = 0 mV
```

조건에서는:

```text
1 LSB = 5000 / 4096 mV
      ≈ 1.220703125 mV
```

이다.

따라서 ADC Code `k`에 LSB 크기를 곱한 단순 환산값:

```text
Voltage ≈ k × 5000 / 4096
```

이 현재 `ADC_RawToMv()`의 의미다.

---

## 4. 왜 mV 환산에서 4096을 사용하는가

현재 함수:

```c
static uint32_t ADC_RawToMv(uint32_t raw)
{
    return ((uint32_t)raw *
            ADC_VREF_MV)
           / ADC_CODE_COUNT;
}
```

즉:

```text
Raw × LSB size
```

를 정수 arithmetic으로 계산한다.

예:

```text
Raw = 2048

2048 × 5000 / 4096
= 2500 mV
```

이다.

최대 code:

```text
4095 × 5000 / 4096
≈ 4998.779 mV
```

정수 나눗셈 결과:

```text
4998 mV
```

이다.

따라서:

```text
Raw=4095인데 왜 5000 mV가 안 나오지?
```

라는 질문이 생길 수 있다.

이것은 1 LSB를 `VREF/4096`으로 정의한 **Quantization step 기반 환산**이기 때문이다.

---

## 5. Raw=4095가 의미하는 것을 정확하게 이해

ADC가 12-bit라는 것은:

```text
VREF 범위를 4096개 quantization region으로 분할
```

한다는 의미다.

최대 code 4095는:

```text
"4095/4096 지점의 한 점"
```

만 의미한다고 보기보다,

```text
최상위 quantization region을 나타내는 code
```

로 이해하는 것이 정확하다.

즉 ADC가 `4095`를 출력했다고 해서 실제 입력을:

```text
정확히 4.998779 V
```

라고 단정할 수 없다.

실제 ADC에는:

```text
Quantization
Offset error
Gain error
DNL
INL
VREF error/noise
Input source error
Sampling settling
```

이 존재한다.

최신 Data Sheet의 12-bit ADC 특성에서도 Total Unadjusted Error가 LSB 단위로 별도 규정된다.

따라서:

```text
adc_mv_pot
```

은 **현재 Reference 가정과 이상적 quantization 관계에 따른 Debug용 환산값**이지
정밀 전압계 결과가 아니다.

---

## 6. 그렇다면 /4095는 언제 쓰는가

현재 PWM Scaling:

```c
pwm_led_on_counts =
    ((uint32_t)adc_raw *
     PWM_PERIOD_COUNTS)
    / ADC_MAX_CODE;
```

즉:

```text
raw × 1000 / 4095
```

이다.

여기서 목표는 ADC의 물리 LSB를 계산하는 것이 아니다.

목표:

```text
ADC 최소 Code 0
→ LED Duty 정확히 0%

ADC 최대 Code 4095
→ LED Duty 정확히 100%
```

로 **두 endpoint를 서로 Mapping**하는 것이다.

따라서:

```text
0    → 0
4095 → 1000
```

을 정확히 만족시키려면 분모가 4095여야 한다.

---

## 7. /4096으로 PWM Duty를 계산하면 어떻게 되는가

만약:

```c
pwm_led_on_counts =
    adc_raw * 1000u / 4096u;
```

라고 하면 최대:

```text
4095 × 1000 / 4096
= 999.xxx
```

정수 결과:

```text
999
```

이다.

즉 최대 ADC에서도:

```text
LED ON count = 999
```

라서 정확한 1000 count에 도달하지 않는다.

현재 목표는 최대 POT에서 LED 100%까지 Mapping하는 것이므로:

```text
PWM endpoint scaling → /4095
```

가 더 자연스럽다.

---

## 8. 핵심 구분

```text
/4096
→ ADC Quantization Step / Physical LSB 관점

/4095
→ 0~4095를 다른 0~MAX 범위에 Endpoint Mapping
```

현재 코드:

```text
Raw → mV
→ /4096

Raw → LED Duty
→ /4095
```

는 이 두 목적을 분리하고 있다.

다만 Application에 따라 mV 표시도:

```text
0 code    → 0 mV
4095 code → VREF mV
```

로 endpoint scaling하고 싶다면 `/4095`를 사용하는 Software도 존재한다.

그것은 **표시/보간 정책**이며,
Data Sheet가 정의하는 물리적 1 LSB 크기와는 구분해야 한다.

---

## 9. 현재 코드의 mV 환산 예

VREF = 5000 mV 가정:

| Raw | `raw*5000/4096` | 의미 |
|---:|---:|---|
| 0 | 0 mV | Low end |
| 1024 | 1250 mV | 약 1/4 |
| 2048 | 2500 mV | 약 1/2 |
| 3072 | 3750 mV | 약 3/4 |
| 4095 | 4998 mV | 최상위 code |

중요:

이 표는 **이상적 계산값**이다.

실제 POT/ADC 측정값은 회로/Reference/ADC 오차 때문에 정확히 이 숫자가 나오지 않아도 된다.

---

## 10. Integer Scaling에서는 곱셈을 먼저 한다

현재:

```c
(raw * 5000u) / 4096u
```

이다.

만약 순서를:

```c
(raw / 4096u) * 5000u
```

로 바꾸면 12-bit raw는 대부분:

```text
raw < 4096
```

이므로:

```text
raw / 4096 = 0
```

이 된다.

결과:

```text
0 × 5000 = 0
```

즉 거의 모든 입력이 0 mV로 계산된다.

정수 arithmetic에서는:

```text
곱셈 먼저
→ 충분한 정밀도 유지
→ 마지막에 나눗셈
```

순서가 중요하다.

---

## 11. 왜 uint32_t를 사용하는가

최대 mV 계산 중간값:

```text
4095 × 5000
= 20,475,000
```

`uint16_t` 최대:

```text
65,535
```

이므로 16-bit에는 들어가지 않는다.

`uint32_t` 최대:

```text
4,294,967,295
```

이므로 충분하다.

PWM:

```text
4095 × 1000
= 4,095,000
```

역시 32-bit가 안전하다.

Duty percent:

```text
4095 × 100
= 409,500
```

도 32-bit 범위다.

---

## 12. Cast를 곱셈 전에 두는 이유

현재:

```c
((uint32_t)adc_raw * 1000u)
```

처럼 쓰는 형태는 중간 계산을 32-bit unsigned arithmetic으로 유도하는 의도를 명확하게 한다.

예를 들어 향후 `adc_raw` type을:

```c
uint16_t
```

로 변경하더라도:

```text
곱셈 전에 uint32_t 승격
```

을 코드에서 분명하게 보여준다.

현재 상수에 `u` suffix도 붙어 있어 unsigned arithmetic 의도가 명확하다.

---

## 13. 정수 나눗셈의 Truncation

C의 unsigned integer division:

```text
소수점 이하 버림
```

이다.

예:

```text
2047 × 5000 / 4096
```

의 실제 수학 결과가:

```text
2498.779...
```

라면 C 결과는:

```text
2498
```

이다.

즉 mV 표시에서 최대:

```text
1 mV 미만의 추가 truncation
```

이 발생한다.

하지만 이것은 ADC 자체의 quantization/error와 별개의 **Software 표현 오차**다.

---

## 14. 반올림이 필요하다면

일반적인 정수 반올림 기법:

```c
value =
    (numerator + denominator / 2u)
    / denominator;
```

예:

```c
mv =
    (raw * 5000u + 2048u)
    / 4096u;
```

이다.

하지만 현재 기준 코드는:

```text
truncation
```

을 사용한다.

문서에서는 현재 동작 코드를 임의로 변경하지 않는다.

반올림은 확장 선택지다.

---

## 15. 현재 PWM Scaling 전체 흐름

현재 함수:

```c
static void PWM_SetFromADC(uint32_t adc_raw)
{
    if (adc_raw > ADC_MAX_CODE)
    {
        adc_raw = ADC_MAX_CODE;
    }

    pwm_led_on_counts =
        ((uint32_t)adc_raw *
         PWM_PERIOD_COUNTS)
        / ADC_MAX_CODE;

    pwm_duty_percent =
        ((uint32_t)adc_raw * 100u)
        / ADC_MAX_CODE;

    pwm_compare =
        PWM_PERIOD_COUNTS -
        pwm_led_on_counts;

    FTM0_C1V_REG =
        pwm_compare;
}
```

데이터 흐름:

```text
adc_raw
   ↓ clamp
0 ~ 4095
   ↓
LED ON count
0 ~ 1000
   ↓
Active-Low inversion
   ↓
C1V
1000 ~ 0
```

이다.

---

## 16. Clamp가 있는 이유

정상 12-bit ADC라면:

```text
0 ~ 4095
```

밖의 값은 나올 수 없다.

그런데 함수 자체는 `uint32_t` 인자를 받는다.

잘못된 Software call:

```c
PWM_SetFromADC(5000u);
```

이 가능하다.

Clamp가 없다면:

```text
5000 × 1000 / 4095
≈ 1221
```

LED ON count가 Period를 초과한다.

그 다음:

```text
1000 - 1221
```

unsigned underflow가 발생할 수 있다.

Clamp:

```c
if (adc_raw > 4095)
{
    adc_raw = 4095;
}
```

가 이 경계를 보호한다.

---

## 17. `pwm_led_on_counts`

공식:

```text
LED_ON_Count =
ADC_Raw × 1000 / 4095
```

예:

| Raw | LED ON Count |
|---:|---:|
| 0 | 0 |
| 1024 | 250 |
| 2048 | 500 |
| 3072 | 750 |
| 4095 | 1000 |

정수 나눗셈 때문에 중간값에는 최대 약 1 count 미만의 mapping truncation이 존재한다.

PWM 한 Count:

```text
1 / 1000 = 0.1%
```

따라서 PWM Duty resolution은 현재 약 0.1% 단위다.

---

## 18. ADC Resolution과 PWM Resolution이 다르다

ADC:

```text
4096 codes
```

PWM:

```text
1001개의 Application endpoint 표현?
LED on count 0~1000
```

실제 EPWM의 Period는 1000 counter counts이고,
경계값 `C1V=1000 > MOD`를 100% High 특수값으로 활용한다.

ADC 4096개 code를 PWM 1001개의 LED ON count 값으로 축소하므로:

```text
여러 ADC code
→ 같은 PWM count
```

에 Mapping된다.

대략:

```text
4095 / 1000
≈ 4.095 ADC code per PWM count
```

즉 POT Raw가 1 code 변한다고 항상 PWM C1V가 변하는 것은 아니다.

---

## 19. `pwm_duty_percent`

```c
pwm_duty_percent =
    adc_raw * 100u / 4095u;
```

이 변수는 **FTM Output High Duty**를 나타내는 것이 아니다.

현재 코드 주석대로:

```text
실제 LED가 켜지는 비율
```

이다.

즉 Active-Low Board LED 때문에:

```text
LED ON Duty
=
100% - FTM High Duty
```

관계다.

---

## 20. FTM High-True와 Active-Low LED

현재 CH1:

```text
MSB:MSA   = 10
ELSB:ELSA = 10
```

Reference Manual의 Edge-Aligned PWM 동작:

```text
Period 시작
→ Output HIGH

CNT == C1V
→ Output LOW
```

현재:

```text
CNTIN=0
MOD=999
```

이므로 일반 0~100% 사이에서는:

```text
FTM High Count ≈ C1V
```

이다.

그러나 Board Green LED:

```text
HIGH → OFF
LOW  → ON
```

이므로 LED ON Count는 반대다.

---

## 21. 왜 `pwm_compare = 1000 - LED_ON_Count`인가

원하는 것:

```text
LED ON Count ↑
→ LED 밝기 ↑
```

하지만 FTM C1V:

```text
C1V ↑
→ High 구간 ↑
→ Active-Low LED OFF 구간 ↑
```

이다.

그래서 반전:

```text
C1V =
PeriodCounts - LED_ON_Count
```

이 필요하다.

---

## 22. 세 대표점

### ADC = 0

```text
LED_ON_Count = 0
C1V = 1000
```

`C1V > MOD`이므로 Reference Manual의 EPWM 규칙상 FTM output은 100% High다.

```text
FTM HIGH
→ LED OFF
```

---

### ADC ≈ 2048

```text
LED_ON_Count ≈ 500
C1V ≈ 500
```

```text
0~499   HIGH → LED OFF
500~999 LOW  → LED ON
```

약 50% 밝기.

---

### ADC = 4095

```text
LED_ON_Count = 1000
C1V = 0
```

Reference Manual:

```text
C1V = CNTIN = 0
→ 0% High
```

따라서:

```text
Output LOW
→ Active-Low LED ON
```

100% 밝기.

---

## 23. 현재 ADC→PWM Mapping 표

| ADC Raw | mV 표시 `/4096` | LED ON Count | LED Duty | C1V | FTM High | LED |
|---:|---:|---:|---:|---:|---:|---|
| 0 | 0 | 0 | 0% | 1000 | 100% | OFF |
| 1024 | 1250 | 250 | 25% | 750 | 75% | 25% ON |
| 2048 | 2500 | 500 | 50% | 500 | 50% | 50% ON |
| 3072 | 3750 | 750 | 75% | 250 | 25% | 75% ON |
| 4095 | 4998 | 1000 | 100% | 0 | 0% | ON |

실제 POT/ADC 값은 이 이상적 대표점과 정확히 일치하지 않아도 된다.

---

## 24. ADC Raw가 흔들리는 이유

POT를 고정해도:

```text
2047
2049
2045
2051
2048
...
```

처럼 약간 흔들릴 수 있다.

가능 원인은 ADC 하드웨어 기초 문서에서 이미 다뤘다.

```text
POT 접점 noise
Power noise
Reference noise
Ground noise
Digital switching noise
ADC quantization
Input settling
Sampling
```

이 문서에서는 원인을 다시 설명하지 않고:

```text
Software에서 이 Raw sequence를 어떻게 완화할 것인가
```

에 집중한다.

---

## 25. Moving Average란 무엇인가

최근 8개 Sample:

```text
x[n]
x[n-1]
...
x[n-7]
```

의 평균:

```text
y[n] =
(x[n] + x[n-1] + ... + x[n-7]) / 8
```

이다.

예:

```text
2040
2054
2038
2050
2045
2052
2042
2049
```

합:

```text
16370
```

정수 평균:

```text
16370 / 8
= 2046
```

이다.

입력이 약간 흔들려도 평균값은 중심 부근에 위치한다.

---

## 26. 단순한 8개 평균 구현

가장 단순한 형태:

```c
uint32_t sum = 0u;

for (i = 0u; i < 8u; i++)
{
    sum += samples[i];
}

filtered = sum / 8u;
```

이 방식은 개념이 명확하지만 새 Sample 하나가 들어올 때마다:

```text
8개를 다시 전부 더함
```

이라는 계산이 필요하다.

8개 정도는 부담이 작지만,
Moving Average 알고리즘을 제대로 이해하려면 Rolling Sum 구조가 좋다.

---

## 27. Circular Buffer

최근 8개를 저장:

```text
buffer[0]
buffer[1]
...
buffer[7]
```

새 Sample이 들어올 때 가장 오래된 위치를 덮어쓴다.

예:

```text
index=0
new sample → buffer[0]
index=1

new sample → buffer[1]
index=2
...
index=7
new sample → buffer[7]
index=0
```

즉 index가 원형으로 돈다.

---

## 28. Rolling Sum

이전 Sum:

```text
S_old =
x0+x1+x2+x3+x4+x5+x6+x7
```

가 있다고 하자.

가장 오래된 `x0`을 버리고 새 `x8`을 넣으면:

```text
S_new =
S_old - x0 + x8
```

이다.

즉 Sample 하나 업데이트할 때:

```text
8번 Addition
```

이 아니라:

```text
old subtraction 1회
new addition 1회
```

로 Sum을 갱신할 수 있다.

---

## 29. 추천 Moving Average 상태 변수

현재 Polling 구조에 확장한다면 예:

```c
#define ADC_FILTER_SIZE (8u)

static uint32_t adc_filter_buffer[ADC_FILTER_SIZE];
static uint32_t adc_filter_sum = 0u;
static uint32_t adc_filter_index = 0u;
static uint32_t adc_filter_count = 0u;

volatile uint32_t adc_filtered_raw = 0u;
```

현재 `main` 한 곳에서만 Filter 상태를 수정한다면 buffer 자체에 `volatile`이 필수는 아니다.

Debugger에서 항상 보고 싶다면 별도 Watch용 출력 변수:

```c
volatile uint32_t adc_filtered_raw;
```

정도로 충분하다.

DMA가 직접 buffer를 수정하는 ADC-DMA 파이프라인 문서 확장에서는 buffer의 공유 특성을 별도로 고려해야 한다.

---

## 30. Startup 문제

처음 MCU가 시작했을 때 buffer는 보통:

```text
0 0 0 0 0 0 0 0
```

이다.

첫 실제 ADC 값이 2000이라고 해서 단순히 항상 `/8` 하면:

```text
[2000,0,0,0,0,0,0,0]

average = 250
```

이 된다.

실제 입력은 2000인데 Filter가 250을 출력한다.

다음:

```text
[2000,2000,0,0,0,0,0,0]
average = 500
```

이런 식으로 8개가 찰 때까지 잘못 낮은 출력이 나온다.

이를 **startup bias**로 볼 수 있다.

---

## 31. Startup 처리 방법 A — 현재 들어온 Sample 수로 나누기

```text
1개 존재 → /1
2개 존재 → /2
...
7개 존재 → /7
8개 존재 → /8
```

이다.

장점:

```text
실제로 존재하는 Sample만 평균
초기 0 bias 없음
```

이다.

학습/Debug 관점에서 가장 명확하다.

---

## 32. Startup 처리 방법 B — 첫 Sample로 buffer를 채우기

첫 Raw가 2000이면:

```text
[2000,2000,2000,2000,2000,2000,2000,2000]
```

으로 초기화한다.

Sum:

```text
16000
```

평균:

```text
2000
```

즉 처음부터 Filter output이 현재 input에서 시작한다.

장점:

```text
빠른 startup
코드 단순
```

단점:

```text
첫 sample 하나를 과도하게 신뢰
```

한다.

POT처럼 천천히 움직이는 입력에는 실용적일 수 있다.

---

## 33. 추천 학습 구현 — Count 방식

현재 학습에서는:

```text
adc_filter_count
```

를 Watch에서 볼 수 있는 Count 방식이 좋다.

개념 코드:

```c
static uint32_t ADC_Filter8_Update(uint32_t new_sample)
{
    uint32_t old_sample;

    if (adc_filter_count < ADC_FILTER_SIZE)
    {
        adc_filter_buffer[adc_filter_index] =
            new_sample;

        adc_filter_sum +=
            new_sample;

        adc_filter_count++;

        adc_filter_index++;

        if (adc_filter_index >= ADC_FILTER_SIZE)
        {
            adc_filter_index = 0u;
        }

        return adc_filter_sum /
               adc_filter_count;
    }

    old_sample =
        adc_filter_buffer[adc_filter_index];

    adc_filter_sum -=
        old_sample;

    adc_filter_buffer[adc_filter_index] =
        new_sample;

    adc_filter_sum +=
        new_sample;

    adc_filter_index++;

    if (adc_filter_index >= ADC_FILTER_SIZE)
    {
        adc_filter_index = 0u;
    }

    return adc_filter_sum /
           ADC_FILTER_SIZE;
}
```

**주의:** 이 코드는 학습용 확장 설계 예시이며,
현재 사용자가 제공한 verified 기준 코드 자체를 교체한 것이 아니다.
실제 적용 시 별도 Build/Run 검증이 필요하다.

---

## 34. Filter를 Data Path 어디에 넣는가

추천:

```text
ADC Raw
   ↓
Moving Average
   ↓
Filtered Raw
   ├─ Filtered Raw → mV
   └─ Filtered Raw → PWM
```

즉:

```c
adc_raw_pot = ADC0_ReadChannel(...);

adc_filtered_raw =
    ADC_Filter8_Update(adc_raw_pot);

adc_mv_pot =
    ADC_RawToMv(adc_filtered_raw);

PWM_SetFromADC(adc_filtered_raw);
```

이다.

---

## 35. 왜 Raw 단계에서 Filter하는가

다른 방법:

```text
Raw → mV → 평균
```

```text
Raw → PWM count → 평균
```

도 이론적으로 가능하다.

그러나 Raw를 먼저 평균하면:

```text
ADC의 원본 측정 단위에서 먼저 Noise를 완화
        ↓
같은 filtered value를
mV와 PWM에 동시에 사용
```

할 수 있다.

즉:

```text
Watch mV
PWM LED
```

가 같은 Filter output을 기준으로 움직인다.

---

## 36. Raw를 보존하는 이유

Filter를 적용해도:

```text
adc_raw_pot
```

을 없애지 않는 것이 좋다.

```text
adc_raw_pot
→ 실제 최신 ADC Sample

adc_filtered_raw
→ 최근 8개 정보를 포함한 Filter Output
```

둘을 Watch하면 Filter 효과를 직접 비교할 수 있다.

---

## 37. Rolling Sum Overflow

12-bit 최대:

```text
4095
```

8개:

```text
4095 × 8
= 32760
```

이다.

이 값은 `uint16_t` 최대 65535에도 들어간다.

하지만 현재 프로젝트는:

```text
uint32_t
```

를 사용하는 것이 적절하다.

이유:

- 향후 Filter Size 확장
- 계산 type 통일
- signed/unsigned 혼동 감소
- Scaling과 동일한 32-bit 계산 경로

---

## 38. `/8`과 `>>3`

8은:

```text
2^3
```

이므로 unsigned non-negative integer에 대해:

```c
sum / 8u
```

와:

```c
sum >> 3
```

은 같은 floor 결과를 낸다.

예:

```text
16370 / 8 = 2046
16370 >> 3 = 2046
```

이다.

---

## 39. 어떤 표현을 쓰는 것이 좋은가

학습 코드:

```c
filtered = sum / 8u;
```

를 권장한다.

이유:

```text
"8개 평균"
```

이라는 의미가 코드에서 바로 보인다.

현대 Compiler는 상수 `/8`을 효율적인 instruction으로 최적화할 수 있으므로,
성능을 위해 사람이 무조건 `>>3`으로 바꿔야 하는 것은 아니다.

`>>3`은:

```text
2의 거듭제곱으로 나누는 bit-level 관계
```

를 학습하는 확장으로 이해한다.

---

## 40. Moving Average가 Noise를 줄이는 이유

일반 DSP 원리로, 서로 독립적이고 평균이 0인 Random Noise를 N개 평균하면
Noise의 표준편차는 이상적으로 대략:

```text
1 / sqrt(N)
```

비율로 감소한다.

N=8:

```text
sqrt(8) ≈ 2.828
```

즉 그런 조건의 Random Noise 성분은 표준편차 관점에서 약 2.8배 줄어드는 효과를 기대할 수 있다.

하지만 실제 POT noise가 모두 독립 Random Noise라는 보장은 없다.

다음처럼 느리게 변하는 성분:

```text
VREF drift
power ripple
ground shift
sensor drift
```

은 단순 평균으로 같은 정도 줄지 않을 수 있다.

따라서:

```text
8-sample average = 모든 ADC 오차를 제거
```

는 아니다.

---

## 41. Filter의 대가 — Response가 느려진다

Moving Average는 Noise를 줄이지만 새로운 값이 즉시 100% 반영되지 않는다.

예를 들어 기존 8 samples가 모두:

```text
1000
```

이고 입력이 갑자기:

```text
3000
```

으로 Step 변화했다고 하자.

새 Sample마다:

| 새 3000 Sample 개수 | 평균 |
|---:|---:|
| 0 | 1000 |
| 1 | 1250 |
| 2 | 1500 |
| 3 | 1750 |
| 4 | 2000 |
| 5 | 2250 |
| 6 | 2500 |
| 7 | 2750 |
| 8 | 3000 |

즉 새로운 값이 완전히 반영되려면 8개의 새 Sample이 필요하다.

---

## 42. Filter Delay를 Sample 단위로 이해

8-point Moving Average는 고정된 Sample Period를 가진 일반적인 신호 처리 관점에서
대략:

```text
(N-1)/2 = 3.5 samples
```

의 group delay 특성을 가진다.

그러나 현재 기준 코드에는:

```text
정확한 periodic sampling timer
```

가 없다.

현재 Main loop가 가능한 한 빨리 ADC를 반복한다.

따라서 지금은:

```text
3.5 samples
```

라고는 설명할 수 있어도:

```text
정확히 몇 ms delay
```

라고 단정할 수 없다.

시간 단위 Delay를 정의하려면:

```text
LPIT/PDB 등으로 Sample Period를 고정
```

해야 한다.

---

## 43. 예: Sample Period를 10 ms로 고정한다면

확장 구현에서:

```text
Ts = 10 ms
N = 8
```

이면:

```text
8-sample window = 80 ms
```

이다.

새로운 Step이 window를 완전히 교체하는 데:

```text
약 80 ms
```

가 필요하다.

group delay 관점:

```text
3.5 × 10 ms
= 약 35 ms
```

가 된다.

이 계산은 **Sample Period가 실제로 10 ms로 고정되었을 때**만 적용한다.

---

## 44. 현재 Polling loop에서 Filter를 적용하면 생기는 특징

현재:

```c
for (;;)
{
    ADC Read
    Filter
    PWM Update
}
```

이면 Sampling rate가:

```text
ADC conversion time
+
CPU loop execution time
```

에 의해 결정된다.

따라서:

- 매우 빠르게 Sample될 수 있음
- 정확한 Sample Period가 정의되지 않음
- 8-sample Filter의 시간 window도 고정된 ms 값으로 정의하기 어려움

POT/LED 체감 실습에는 동작하지만,
정량적인 Digital Filter 실습으로 확장하려면 Timer Trigger 또는 일정 Time Base가 더 좋다.

---

## 45. Hardware Average와 8-sample Moving Average는 다르다

ADC Hardware Average 8:

```text
Trigger
 ↓
ADC conversion ×8
 ↓
Internal accumulator
 ↓
Average 1개
 ↓
Rn / COCO
```

Software Moving Average:

```text
ADC Raw #1
ADC Raw #2
...
ADC Raw #8
 ↓
SRAM
 ↓
CPU rolling average
```

이다.

---

## 46. 중요한 차이 — Overlapping Window

Hardware Average 8을 반복:

```text
[1 2 3 4 5 6 7 8] → Avg A
[9 10 11 12 13 14 15 16] → Avg B
```

보통 각 Average set가 독립적인 block이다.

Software 8-point Moving Average:

```text
[1 2 3 4 5 6 7 8]
  [2 3 4 5 6 7 8 9]
    [3 4 5 6 7 8 9 10]
```

처럼 **한 Sample씩 이동하면서 window가 겹친다.**

이것이 "Moving" Average의 핵심이다.

---

## 47. Hardware Average와 Software Moving Average 비교

| 항목 | ADC Hardware Average | Software Moving Average |
|---|---|---|
| 계산 주체 | ADC Hardware | CPU |
| 개별 Raw 접근 | 보통 최종 평균만 보임 | 모두 보존 가능 |
| Window | Average set | Overlapping 가능 |
| CPU 부하 | 낮음 | 증가 |
| RAM | 적음 | Buffer 필요 |
| 알고리즘 변경 | 제한적 | 자유로움 |
| 4/8/16/32 | HW 지원값 | 원하는 N 가능 |
| Median/IIR 확장 | 불가 | 가능 |
| Debug | 내부 과정 제한 | Buffer 직접 확인 |
| DMA 연계 | Average result 단위 | 개별 Raw buffer 가능 |

현재 추가 과제:

```text
최근 8개 sample의 Moving Average
```

이므로 **Software 방식**이 학습 목표와 일치한다.

---

## 48. Calibration 32-average와도 구분

현재 Startup Calibration:

```text
CAL=1
AVGE=1
AVGS=32
```

에서 사용하는 평균은:

```text
ADC Self Calibration 안정화
```

를 위한 것이다.

일반 Sensor Filtering이 아니다.

따라서 최종적으로 세 종류:

```text
1. Calibration 32-sample average
2. Application ADC Hardware Average
3. Software 8-sample Moving Average
```

를 분리해서 설명할 수 있어야 한다.

---

## 49. Filter 이후 mV를 계산할 것인가, Raw mV도 같이 볼 것인가

학습에는 두 값을 모두 두는 것이 좋다.

예:

```c
volatile uint32_t adc_raw_pot;
volatile uint32_t adc_filtered_raw;

volatile uint32_t adc_raw_mv;
volatile uint32_t adc_filtered_mv;
```

그러면:

```text
Raw가 ±몇 code 흔들리는가?
Filtered는 얼마나 안정되는가?
```

를 Watch에서 직접 비교할 수 있다.

현재 기준 코드는 `adc_mv_pot` 하나만 있으므로,
실제 Filter 실습 적용 시 변수 추가 여부를 결정하면 된다.

---

## 50. Filter와 PWM의 관계

Raw를 바로 PWM에 넣으면:

```text
ADC Raw jitter
 ↓
C1V jitter
 ↓
PWM Duty 미세 변화
```

가 일어난다.

Filtered Raw:

```text
ADC Raw jitter
 ↓
8-sample average
 ↓
변화 폭 감소
 ↓
C1V 안정
```

이다.

다만 PWM 자체는 계속:

```text
1 kHz
```

로 동작한다.

Filter를 넣는다고:

```text
PWM frequency = 낮아짐
```

은 아니다.

바뀌는 것은:

```text
PWM C1V가 갱신되는 값의 안정성/응답성
```

이다.

---

## 51. Human Perception까지 고려하면

LED 밝기 체감은 Duty와 완전히 선형적이지 않을 수 있다.

현재:

```text
ADC 50%
→ LED Duty 50%
```

를 선형으로 Mapping한다.

하지만 사람 눈의 밝기 지각과 LED 광출력은 별도의 특성을 가진다.

따라서 향후:

```text
Gamma correction
Lookup table
Piecewise mapping
```

등을 추가할 수 있다.

이번 실습에서는 ADC/PWM 원리를 명확히 보기 위해 **선형 Mapping**을 유지한다.

---

## 52. 현재 코드의 Data Path에 Moving Average를 넣은 최종 개념

```text
R13 POT
  ↓
PTC14
  ↓
ADC0_SE12
  ↓
12-bit ADC
  ↓
adc_raw_pot
  │
  ├──────────────→ Watch: Raw
  │
  ▼
8-sample Moving Average
  ↓
adc_filtered_raw
  │
  ├─→ RawToMv
  │     ↓
  │  filtered mV
  │
  └─→ PWM_SetFromADC
        ↓
   LED ON count
        ↓
   C1V inversion
        ↓
   FTM0 CH1
        ↓
     PTD16
        ↓
   Green LED
```

---

## 53. DMA 확장과 Moving Average

ADC-DMA 파이프라인 문서의 DMA 구조를 사용하면:

```text
ADC
 ↓
DMA
 ↓
adc_samples[8]
 ↓
Major Complete
 ↓
CPU
 ↓
8-sample average
```

가 된다.

주의:

이 방식에서 매 Major마다 8개를 한꺼번에 평균하면 기본적으로:

```text
8-sample block average
```

이다.

진짜 한 Sample씩 이동하는 Overlapping Moving Average를 계속 유지하려면:

- ring buffer에 sample 단위 DMA를 계속 누적하거나
- block 사이 상태를 유지하거나
- DMA buffer 구조를 설계

해야 한다.

즉:

```text
8개 DMA block average
≠ 자동으로 1-sample-step moving average
```

이다.

---

## 54. Polling + Moving Average와 DMA + Moving Average의 차이

### 현재 방식 확장

```text
CPU:
ADC Trigger
Polling
R read
Rolling sum
PWM update
```

장점:

```text
이해/Debug 쉬움
```

### DMA 확장

```text
Hardware trigger 또는 CPU trigger
ADC
DMA transfer
CPU는 buffer/block 처리
```

장점:

```text
CPU load 감소
Sampling timing 분리 가능
```

현재 필수 과제는 먼저 Polling 구조에서 Moving Average를 이해하고,
DMA는 확장 학습으로 적용하는 순서가 좋다.

---

## 55. Moving Average 후보 코드 — 현재 기준 코드에 붙일 때

학습용 예시:

```c
#define ADC_FILTER_SIZE (8u)

static uint32_t adc_filter_buffer[ADC_FILTER_SIZE];
static uint32_t adc_filter_sum = 0u;
static uint32_t adc_filter_index = 0u;
static uint32_t adc_filter_count = 0u;

volatile uint32_t adc_filtered_raw = 0u;

static uint32_t ADC_Filter8_Update(uint32_t new_sample)
{
    uint32_t old_sample;

    if (new_sample > ADC_MAX_CODE)
    {
        new_sample = ADC_MAX_CODE;
    }

    if (adc_filter_count < ADC_FILTER_SIZE)
    {
        adc_filter_buffer[adc_filter_index] =
            new_sample;

        adc_filter_sum +=
            new_sample;

        adc_filter_count++;

        adc_filter_index++;

        if (adc_filter_index >= ADC_FILTER_SIZE)
        {
            adc_filter_index = 0u;
        }

        return adc_filter_sum /
               adc_filter_count;
    }

    old_sample =
        adc_filter_buffer[adc_filter_index];

    adc_filter_sum -=
        old_sample;

    adc_filter_buffer[adc_filter_index] =
        new_sample;

    adc_filter_sum +=
        new_sample;

    adc_filter_index++;

    if (adc_filter_index >= ADC_FILTER_SIZE)
    {
        adc_filter_index = 0u;
    }

    return adc_filter_sum /
           ADC_FILTER_SIZE;
}
```

그리고 Main 개념:

```c
adc_raw_pot =
    ADC0_ReadChannel(
        ADC_POT_CHANNEL);

adc_filtered_raw =
    ADC_Filter8_Update(
        adc_raw_pot);

adc_mv_pot =
    ADC_RawToMv(
        adc_filtered_raw);

PWM_SetFromADC(
    adc_filtered_raw);
```

다시 강조:

> 이 부분은 **확장 학습을 위한 후보 코드**이며,
> 사용자가 제공한 현재 verified 기준 코드를 대신하는 verified code가 아니다.

실제 실습에 적용하면 별도 Build/Run을 통해 확정해야 한다.

---

## 56. Filter Index를 `%8`로 쓸 수도 있다

```c
adc_filter_index =
    (adc_filter_index + 1u) % 8u;
```

가장 읽기 쉽다.

8이 Power-of-two이므로:

```c
adc_filter_index =
    (adc_filter_index + 1u) & 0x7u;
```

도 가능하다.

하지만 학습 코드에서는:

```text
if(index >= 8) index=0;
```

또는 `%8`이 의도를 더 명확하게 보여준다.

---

## 57. Filter Size를 8로 선택한 이유

과제에서 8개 sample이 지정되어 있다는 점이 첫 이유다.

추가로 8은:

```text
2^3
```

이므로:

```text
/8
↔ >>3
```

관계도 학습할 수 있다.

하지만 실제 제품 설계에서 Filter Size는:

```text
Noise spectrum
Sampling rate
허용 latency
Sensor dynamics
Control bandwidth
```

를 보고 결정해야 한다.

`8`이 항상 최적이라는 의미는 아니다.

---

## 58. Filter를 너무 크게 하면

예:

```text
8 → 32 → 64
```

로 커질수록 일반적으로 Random Noise averaging 효과는 커질 수 있다.

그러나:

```text
response delay 증가
memory 증가
과거 값 영향 증가
실제 빠른 변화도 Noise처럼 완화
```

된다.

POT를 빨리 돌렸는데 LED가 늦게 따라오는 현상이 나타날 수 있다.

---

## 59. Filter를 너무 작게 하면

예:

```text
N=2
```

이면:

```text
반응은 빠름
Noise 감소 효과는 작음
```

이다.

따라서 Filter는:

```text
Noise 억제
↔
Response speed
```

trade-off다.

ADC 하드웨어 기초 문서에서 C5를 크게 하면:

```text
Analog noise filter 강해짐
↔
response 느려짐
```

이라고 공부했던 것과 같은 설계 trade-off가 Digital 영역에서도 나타난다.

---

## 60. C5와 Moving Average를 다시 연결

Board:

```text
POT
 ↓
C5 analog filter
 ↓
ADC pin
 ↓
ADC
 ↓
Moving Average digital filter
```

이다.

두 Filter의 위치가 다르다.

```text
C5
→ ADC에 들어오기 전 실제 전압 파형을 filtering

Moving Average
→ 이미 Digital code가 된 후 software filtering
```

따라서 Moving Average는:

```text
ADC 입력 Pin에 이미 발생한 overvoltage/noise를 물리적으로 막음
```

같은 보호 기능을 하지 않는다.

Analog front-end와 Digital filter는 서로 대체 관계가 아니다.

---

## 61. 현재 Scaling/Moving Average 문서에서 반드시 설명할 수 있어야 하는 문장

#### 4096 vs 4095

> 4096은 12-bit ADC의 가능한 quantization level 수이고, 4095는 최대 code이다. Data Sheet의 1 LSB는 VREF span/4096으로 정의되지만, PWM endpoint mapping은 0~4095를 0~1000에 정확히 대응시키기 위해 4095를 분모로 사용한다.

#### mV 환산

> 현재 `adc_mv_pot`은 VREFH=5 V를 가정한 이상적인 LSB 기반 정수 환산값이며 실제 정밀 전압 측정값으로 보아서는 안 된다.

#### PWM

> FTM은 High-True EPWM이지만 Board Green LED는 Active-Low이므로 ADC 값이 커질수록 LED ON count를 늘리고 C1V는 반대로 감소시킨다.

#### Moving Average

> 8-sample Moving Average는 최근 8개의 Raw를 평균하는 Software Digital Filter이며, Noise 변동을 줄이는 대신 입력 변화에 대한 응답을 느리게 만든다.

#### Hardware Average와 차이

> ADC Hardware Average는 ADC 내부에서 여러 Conversion을 하나의 Average Result로 만들지만, Software Moving Average는 개별 Raw를 보존하고 Overlapping window를 자유롭게 구성할 수 있다.

---

## 62. Scaling/Moving Average 문서 확인 문제

1. 12-bit에서 왜 code 개수는 4096인데 최대값은 4095인가?
2. Data Sheet 기준 1 LSB 공식은 무엇인가?
3. VREF=5 V일 때 12-bit 1 LSB는 약 몇 mV인가?
4. 현재 mV 환산에서 왜 4096을 사용하는가?
5. Raw=4095일 때 현재 함수가 5000 mV가 아니라 약 4998 mV를 만드는 이유는?
6. Raw=4095라고 해서 실제 입력이 정확히 4.998779 V라고 단정할 수 없는 이유는?
7. PWM scaling에서는 왜 4095를 분모로 사용하는가?
8. PWM scaling에 4096을 쓰면 최대 ADC에서 LED ON count는 몇까지 가는가?
9. `(raw / 4096) * 5000` 순서가 잘못된 이유는?
10. `4095*5000`은 얼마이며 왜 uint32_t가 필요한가?
11. 정수 division의 truncation은 무엇인가?
12. `pwm_duty_percent`는 FTM High Duty인가 LED ON Duty인가?
13. ADC=0일 때 왜 C1V=1000인가?
14. C1V=1000, MOD=999일 때 FTM output은 왜 100% High인가?
15. 그 상태에서 Active-Low Green LED는 ON인가 OFF인가?
16. ADC=4095일 때 C1V는 얼마이며 LED 상태는?
17. ADC Raw 4096 levels를 PWM 1000-count scale로 줄이면 왜 여러 ADC code가 같은 PWM 값에 대응하는가?
18. Moving Average에서 Circular Buffer가 필요한 이유는?
19. Rolling Sum이 매번 8개를 다시 더하는 것보다 어떤 점이 다른가?
20. 초기 buffer가 모두 0인데 바로 `/8`하면 어떤 문제가 생기는가?
21. Startup count 방식은 이를 어떻게 해결하는가?
22. `sum/8`과 `sum>>3`은 어떤 조건에서 같은 결과인가?
23. 8개의 최대 ADC raw 합은 얼마인가?
24. Moving Average가 Noise를 줄이는 대신 잃는 것은 무엇인가?
25. 현재 Polling loop에서는 왜 8-sample window를 정확히 몇 ms라고 말할 수 없는가?
26. Sample period가 10 ms라면 8-sample window는 몇 ms인가?
27. Hardware Average 8과 Software Moving Average 8은 같은 것인가?
28. Hardware Average와 Moving Average의 window 구조에서 가장 중요한 차이는?
29. Calibration 32-average를 Sensor filtering으로 보면 안 되는 이유는?
30. C5 analog filtering과 Software Moving Average는 회로의 어느 위치에서 각각 동작하는가?


---

## 64. 출처 추적

| 내용 | 기준 자료 |
|---|---|
| 현재 ADC/PWM 계산 코드 | [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c) |
| ADC→PWM Application Data Path 계획 | 입력 학습 패키지의 문서화 계획 |
| ADC 1 LSB 정의 | S32K1xx Data Sheet Rev.15, ADC characteristics |
| ADC electrical error / source impedance | S32K1xx Data Sheet Rev.15 |
| Hardware Average | S32K144 RM §35.5.4.6 |
| EPWM High-True 동작 | S32K144 RM §38.5.7 |
| CnV=0 / CnV>MOD 경계 | S32K144 RM §38.5.7 |
| 현재 POT→PWM 구현 기준 | [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c) |

#### 일반 DSP 원리로 추가한 내용

다음은 S32K144 전용 기능이 아니라 일반 Digital Signal Processing 원리다.

- N-point Moving Average 식
- Circular Buffer
- Rolling Sum
- `(N-1)/2` sample group-delay 관점
- 독립 random noise 평균 시 `1/sqrt(N)` 표준편차 감소 모델

이 항목들은 MCU Register 정의가 아니라 Filter 알고리즘 이해를 위한 일반 이론으로 구분한다.

## 관련 문서

- [ADC Hardware Fundamentals](adc-hardware-fundamentals.md)
- [ADC Verification and Troubleshooting](adc-verification-and-troubleshooting.md)
- [FTM Counter, Channel and PWM](../ftm/ftm-counter-channel-and-pwm.md)
- [ADC/PWM Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
