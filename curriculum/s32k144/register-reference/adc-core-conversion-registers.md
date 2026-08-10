---
title: S32K144 ADC Core Conversion Registers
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
last_verified: 2026-08-10
---

# S32K144 ADC Core Conversion Registers

> [!NOTE]
> **Revision / verification boundary**
>
> 저장소의 현재 S32K144 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2와
> S32K1xx Data Sheet Rev.15이다. 이 문서의 상세 section 번호와 일부 직접 대조 내용에는
> 입력 학습 패키지에서 사용한 S32K144 standalone 자료 및 Rev.13 교차검수 흔적이 남아 있다.
> 따라서 설명 깊이와 최신 Revision 검증 완료 상태를 동일하게 취급하지 않는다.
> Rev.14.2 본문, 현재 RTD header, 실제 MCU Mask Set과의 최종 대조는 `OPEN-008` 추적 대상으로 둔다.

## 0. 문서 목적

이 문서는 현재 보드에서 실제 동작이 확인된 [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c)를 기준으로,
ADC가 어떤 Register를 통해 설정되고, CPU의 Register Write가 ADC Hardware에 어떤 동작을
발생시키는지를 Register Field 수준까지 추적한다.

이 문서의 범위는 다음과 같다.

```text
PCC_ADC0
   ↓
ADC_SC1A
   ↓
ADC_CFG1
   ↓
ADC_CFG2
   ↓
ADC_RA
```

추가로 ADC 전체 Register Map의 구조와 현재 코드 실행 순서를 연결한다.

다음 내용은 제어·보정 Register 문서로 넘긴다.

- `ADC_SC2` 전체 Field
- `ADC_SC3` 전체 Field
- `ADC_CV1 / ADC_CV2`
- Calibration 상세 Register
- `OFS`, `G`, `CLPS`, `CLP0/1/2/3/X/9`
- Continuous Conversion
- Hardware Averaging 상세
- Automatic Compare

#### 이 문서에서 반복하지 않는 내용

이전 학습에서 이미 충분히 다룬 다음 내용은 필요한 부분만 연결한다.

- SCG 전체 구조
- FIRC/SOSC/SPLL 일반 원리
- PCC 일반 구조
- Memory-mapped I/O 일반 원리
- Polling 일반 개념
- FTM/PWM 기본 구조

#### 제외 사항

Cookbook과 현재 프로젝트의 Header/API/RTD 인터페이스 차이,
그 차이 때문에 발생했던 Build 실패 과정은 학습 내용에서 제외한다.

---

## 1. 현재 코드에서 ADC가 맡는 역할

현재 데이터 흐름:

```text
R13 POT
   ↓
PTC14 / ADC0_SE12
   ↓
ADC Sample & Hold
   ↓
SAR Conversion
   ↓
ADC_RA
   ↓
CPU
   ↓
adc_raw_pot
   ↓
PWM scaling
```

중요한 점은 ADC가 단순히 `adc_raw_pot`라는 C 변수를 만들어 주는 장치가 아니라는 것이다.

실제 Hardware 흐름:

```text
CPU가 ADC Register 설정
        ↓
ADC 내부 Hardware 상태 변경
        ↓
SC1A에 Channel Write
        ↓
ADC Hardware가 Sampling 시작
        ↓
SAR Conversion
        ↓
RA에 결과 저장
        ↓
COCO Set
        ↓
CPU가 RA Read
```

현재 코드 기준:

```c
adc_raw_pot =
    ADC0_ReadChannel(
        ADC_POT_CHANNEL);
```

이 한 줄 뒤에는 위의 전체 Hardware 흐름이 존재한다.

---

## 2. ADC Register Map을 먼저 보는 이유

S32K144 ADC0에는 하나의 설정 Register만 존재하는 것이 아니다.

주요 Register 구조:

```text
SC1A ~ SC1P
    │
    ├─ Channel 선택
    ├─ Conversion Complete
    └─ Interrupt Enable

CFG1
    │
    ├─ ADC Clock 선택
    ├─ ADC Clock Divider
    └─ Resolution

CFG2
    │
    └─ Sample Time

RA ~ RP
    │
    └─ Conversion Result

CV1 / CV2
    │
    └─ Automatic Compare

SC2
    │
    ├─ Software / Hardware Trigger
    ├─ DMA
    ├─ Compare
    └─ Reference

SC3
    │
    ├─ Calibration
    ├─ Continuous Conversion
    └─ Hardware Averaging

Calibration Registers
    │
    ├─ Offset
    ├─ Gain
    └─ Calibration Parameters
```

현재 코드의 일반 POT Conversion은 사실상 다음 다섯 Register를 중심으로 이해할 수 있다.

```text
PCC_ADC0
CFG1
CFG2
SC1A
RA
```

`SC2`, `SC3`도 현재 코드에서 사용하지만 이 둘은 기능 범위가 넓기 때문에 제어·보정 Register 문서에서 별도로 상세 분석한다.

---

## 3. 현재 코드의 ADC 초기화 순서

현재 코드:

```c
static void ADC0_Init(void)
{
    IP_SCG->FIRCDIV =
        SCG_FIRCDIV_FIRCDIV2(
            ADC_FIRCDIV2_DIV8);

    IP_PCC->PCCn[PCC_ADC0_INDEX] &=
        ~PCC_PCCn_CGC_MASK;

    IP_PCC->PCCn[PCC_ADC0_INDEX] =
        (IP_PCC->PCCn[PCC_ADC0_INDEX]
         & ~PCC_PCCn_PCS_MASK)
        | PCC_PCCn_PCS(
              ADC_PCC_CLOCK_SOURCE);

    IP_PCC->PCCn[PCC_ADC0_INDEX] |=
        PCC_PCCn_CGC_MASK;

    IP_ADC0->SC3 =
          ADC_SC3_CAL_MASK
        | ADC_SC3_AVGE_MASK
        | ADC_SC3_AVGS(
              ADC_CAL_AVGS_32);

    while ((IP_ADC0->SC1[0] &
            ADC_SC1_COCO_MASK) == 0u)
    {
    }

    IP_ADC0->SC1[0] =
        ADC_SC1_ADCH_MASK;

    IP_ADC0->CFG1 =
          ADC_CFG1_MODE(
              ADC_MODE_12BIT)
        | ADC_CFG1_ADIV(
              ADC_ADIV_DIV1);

    IP_ADC0->CFG2 =
        ADC_CFG2_SMPLTS(
            ADC_SAMPLE_TIME);

    IP_ADC0->SC2 =
        ADC_SC2_ADTRG(0u);

    IP_ADC0->SC3 = 0u;
}
```

현재 설정 결과를 요약하면:

| 항목 | 현재 값 |
|---|---|
| ADC Functional Clock Source | FIRCDIV2 |
| FIRC | 48 MHz |
| FIRCDIV2 | /8 |
| ADC Input Clock | 6 MHz |
| CFG1.ADICLK | `00`, ALTCLK1 |
| CFG1.ADIV | `/1` |
| ADCK | 6 MHz |
| CFG1.MODE | `01`, 12-bit |
| CFG2.SMPLTS | 12 |
| 실제 Sample Time | 13 ADCK |
| Sample 시간 | 약 2.17 us |
| Trigger | Software |
| 일반 Conversion | One-shot |
| 일반 HW Average | OFF |
| 결과 Register | RA (`R[0]`) |

---

## 4. PCC_ADC0 — ADC에 Clock을 연결하는 입구

### 4.1 현재 코드

```c
IP_PCC->PCCn[PCC_ADC0_INDEX] &=
    ~PCC_PCCn_CGC_MASK;

IP_PCC->PCCn[PCC_ADC0_INDEX] =
    (IP_PCC->PCCn[PCC_ADC0_INDEX]
     & ~PCC_PCCn_PCS_MASK)
    | PCC_PCCn_PCS(
          ADC_PCC_CLOCK_SOURCE);

IP_PCC->PCCn[PCC_ADC0_INDEX] |=
    PCC_PCCn_CGC_MASK;
```

현재 `ADC_PCC_CLOCK_SOURCE`:

```c
#define ADC_PCC_CLOCK_SOURCE (3u)
```

따라서 ADC0는 PCC를 통해 FIRCDIV2를 Functional Clock으로 공급받는다.

---

### 4.2 PCC_ADC0 Field

S32K144 Reference Manual의 `PCC_ADC0` 구조:

| Bit | Field | Access | 의미 |
|---:|---|---|---|
| 31 | `PR` | RO | ADC0 Peripheral 존재 여부 |
| 30 | `CGC` | RW | Clock Gate Control |
| 29 | `INUSE` | RO | Peripheral 사용/Clock 설정 Lock 상태 |
| 28:27 | Reserved | - | 예약 |
| 26:24 | `PCS` | RW | Peripheral Clock Source Select |
| 23:0 | Reserved | - | 예약 |

Reset 값은 RM 기준 `0xC0000000`으로 제시된다.

#### `PR`

```text
0 → 해당 Peripheral이 Device에 없음
1 → 해당 Peripheral이 Device에 존재
```

S32K144에서 ADC0가 존재하므로 1이다.

#### `CGC`

```text
0 → ADC0 Clock Gate Disable
1 → ADC0 Clock Gate Enable
```

중요한 제약:

> `PCS`를 변경하려면 먼저 `CGC=0`이어야 한다.

현재 코드가 먼저:

```c
&= ~PCC_PCCn_CGC_MASK;
```

를 수행하는 이유가 이것이다.

#### `INUSE`

Read-only 상태 Field이다.

```text
0 → Peripheral이 Clock 설정을 잠그고 있지 않음
1 → Peripheral이 사용 중이며 Clock 설정 변경 제한
```

`INUSE=1`이면 기존 Clock configuration을 변경할 수 없다.

#### `PCS`

현재 코드에서는:

```text
PCS = 3
→ FIRCDIV2
```

이다.

ADC0가 사용할 수 있는 Peripheral Functional Clock 후보는 chip clock distribution 기준:

```text
SPLLDIV2_CLK
FIRCDIV2_CLK
SIRCDIV2_CLK
SOSCDIV2_CLK
```

이다.

---

## 5. 현재 ADC Clock 경로

현재 코드의 ADC Clock만 다시 그리면:

```text
FIRC
48 MHz
   ↓
SCG_FIRCDIV[FIRCDIV2]
encoding = 4
   ↓
/8
   ↓
FIRCDIV2 = 6 MHz
   ↓
PCC_ADC0[PCS] = 3
   ↓
ADC ALTCLK1 path
   ↓
CFG1[ADICLK] = 00
   ↓
CFG1[ADIV] = 00
   ↓
/1
   ↓
ADCK = 6 MHz
```

여기서 구분해야 한다.

```text
PCC.PCS
→ ADC에 어떤 외부 Functional Clock 계열을 공급할지 결정

CFG1.ADICLK
→ ADC IP 내부 Alternate Clock 입력 중 어떤 것을 ADCK 생성에 사용할지 결정

CFG1.ADIV
→ 선택된 ADC 입력 Clock을 내부에서 추가 분주
```

현재 `CFG1`에서 `ADICLK`를 직접 쓰지 않았기 때문에 0으로 남는다.

즉:

```text
ADICLK = 00
→ ALTCLK1
```

이다.

---

## 6. ADC_SC1n — 가장 중요한 ADC Register

### 6.1 SC1이 하나가 아니다

S32K144 ADC에는:

```text
SC1A
SC1B
SC1C
...
SC1P
```

총 16개의 SC1 Register가 있다.

이에 대응하여:

```text
RA
RB
RC
...
RP
```

16개의 Result Register가 존재한다.

대응 관계:

```text
SC1A ↔ RA
SC1B ↔ RB
...
SC1P ↔ RP
```

현재 C Header 표현:

```c
IP_ADC0->SC1[0]
IP_ADC0->R[0]
```

즉 현재 코드는:

```text
SC1A
↕
RA
```

만 사용한다.

---

## 7. 왜 현재 Software Trigger에서는 SC1A만 쓰는가

Reference Manual의 중요한 동작 규칙:

```text
Software Trigger Mode
SC2.ADTRG = 0
```

에서 **SC1A Write**는 Conversion을 시작한다.

반면:

```text
SC1B ~ SC1P
```

에 Write해도 Software Trigger Conversion을 시작하지 않는다.

즉 현재:

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH(channel);
```

은 단순히 Channel Number를 저장하는 코드가 아니다.

실제 의미:

```text
CPU가 SC1A에 Channel Write
        ↓
ADC Hardware가 Write Event 감지
        ↓
ADCH 값이 11111이 아닌지 확인
        ↓
Software Trigger Conversion 시작
```

따라서 이 한 줄은:

```text
Channel Select
+
Conversion Start
```

두 역할을 동시에 수행한다.

---

## 8. ADC_SC1n Field 구조

`SC1n` 주요 Field:

| Bit | Field | Access | 역할 |
|---:|---|---|---|
| 7 | `COCO` | RO | Conversion Complete Flag |
| 6 | `AIEN` | RW | ADC Conversion Complete Interrupt Enable |
| 5 | Reserved | - | 예약 |
| 4:0 | `ADCH` | RW | ADC Input Channel Select |

Reset:

```text
SC1A ~ SC1P = 0x0000001F
```

즉 Reset 직후:

```text
ADCH = 11111
```

이며 ADC Conversion Subsystem이 Disable된 상태이다.

---

## 9. SC1.ADCH — Channel 선택과 Conversion 시작

### 9.1 현재 POT Channel

현재:

```c
#define ADC_POT_CHANNEL (12u)
```

그리고:

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH(channel);
```

이므로:

```text
ADCH = 01100b
→ AD12
```

를 선택한다.

Board 기준:

```text
AD12
→ ADC0_SE12
→ PTC14
→ R13 POT
```

이다.

---

### 9.2 특수 Channel도 존재한다

일부 `ADCH` 값은 외부 Pin이 아니라 내부 Signal을 선택한다.

RM 기준 중요한 예:

```text
11010 → Temperature Sensor
11011 → Band Gap
11101 → VREFSH
11110 → VREFSL
11111 → ADC Conversion Subsystem Disable
```

단, 실제 Device에서 사용 가능한 Channel은 Chip-specific mapping을 확인해야 한다.

---

### 9.3 ADCH = 11111이 중요한 이유

```text
ADCH = 11111
```

이면 Successive Approximation Converter Subsystem이 꺼지고 입력 Channel에서 격리된다.

현재 코드:

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH_MASK;
```

는 사실상:

```text
ADCH = 31
→ 유효 Channel 선택 안 함
→ Conversion 시작 금지
```

의 의미로 사용된다.

---

## 10. SC1 Write의 부작용 — 진행 중 Conversion Abort

이 Field는 단순 Configuration Register처럼 취급하면 안 된다.

Reference Manual에서 중요한 규칙:

> SC1A가 현재 Conversion을 제어하는 중 다시 SC1A에 Write하면 현재 Conversion은 Abort된다.

Software Trigger Mode에서는 그 Write에 유효 `ADCH`가 들어 있으면 새 Conversion이 시작된다.

즉:

```text
기존 Conversion 진행 중
        ↓
CPU가 SC1A 다시 Write
        ↓
현재 Conversion Abort
        ↓
새 ADCH가 유효하면
새 Conversion Start
```

따라서 다음과 같은 구조는 위험할 수 있다.

```c
ADC start channel 12
ADC가 아직 변환 중
ADC start channel 5
```

두 번째 Write가 첫 번째 Conversion을 끝까지 기다리는 것이 아니다.

첫 번째 Conversion이 Abort될 수 있다.

현재 코드는 COCO를 기다린 후 다음 `ADC0_ReadChannel()`을 실행하므로 이 문제를 피한다.

---

## 11. SC1.COCO — Conversion Complete Flag

### 11.1 현재 코드

```c
while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}
```

현재 일반 Conversion 조건:

```text
Compare OFF
Hardware Average OFF
```

이므로 ADC Conversion 하나가 정상 완료되고 Result가 RA로 전달되면:

```text
COCO = 1
```

이 된다.

---

### 11.2 누가 COCO를 Set하는가

```text
CPU가 COCO=1로 Write하는 것이 아님
```

ADC Hardware가 Conversion 완료 조건을 만족했을 때 Set한다.

```text
Sampling
   ↓
SAR
   ↓
Result 생성
   ↓
RA로 결과 Transfer
   ↓
COCO = 1
```

따라서 Debugger에서 COCO가 바뀌는 것은 ADC Hardware 상태 변화를 관찰하는 것이다.

---

### 11.3 COCO가 항상 "한 번 변환 완료"라는 뜻은 아니다

이 부분은 이후 기능 확장 시 중요하다.

#### 현재

```text
AVGE = 0
ACFE = 0
```

이면:

```text
Conversion 하나 완료
→ COCO=1
```

#### Hardware Averaging 사용 시

예를 들어 8회 Average:

```text
1회 완료 → COCO 아직 0
2회 완료 → COCO 아직 0
...
8회 완료
→ 평균 결과 RA로 이동
→ COCO=1
```

#### Automatic Compare 사용 시

Compare가 Enable된 경우 Compare 조건이 참이어야 결과가 RA로 전달되고 COCO가 Set될 수 있다.

즉 COCO의 정확한 의미는 설정에 따라 달라진다.

현재 코드에서는 가장 단순한:

```text
한 Conversion 완료
```

와 거의 같은 의미로 사용된다.

---

## 12. COCO Clear 조건

COCO는 다음 두 가지 중요한 동작에서 Clear된다.

```text
1. 대응하는 SC1n Register Write
2. 대응하는 Rn Register Read
```

현재 흐름:

```text
SC1A Write
→ COCO Clear / 새 Conversion 시작

Conversion 완료
→ COCO Set

RA Read
→ COCO Clear
```

이를 코드와 대응시키면:

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH(channel);   // COCO clear + new conversion

while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}

result =
    IP_ADC0->R[0];           // RA read, COCO clear
```

따라서 Debugger에서 `R[0]`을 직접 읽는 행위도 Hardware 상태에 영향을 줄 수 있다는 점을 기억해야 한다.

Debugger Register View의 자동 Refresh가 어떤 방식으로 Peripheral Register를 읽는지는 Debug 환경에 따라 다르므로,
Flag 관찰 시에는 Read side effect가 있는 Register를 조심해야 한다.

---

## 13. SC1.AIEN — 현재는 사용하지 않는 Interrupt Enable

Field:

```text
AIEN = ADC Interrupt Enable
```

```text
0 → Conversion Complete Interrupt Disable
1 → COCO Set 시 Interrupt Request Assert
```

현재 코드:

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH(channel);
```

에는 `AIEN` bit를 OR하지 않기 때문에:

```text
AIEN = 0
```

이다.

따라서 현재:

```text
COCO Set
→ Interrupt는 발생하지 않음
→ CPU가 Polling으로 확인
```

한다.

Trigger/Interrupt/DMA 확장 문서에서는 이 Field를 1로 바꾸고 ADC Interrupt와 NVIC를 연결한다.

---

## 14. 현재 Polling 흐름을 Register 수준으로 해석

```text
CPU
 │
 │ SC1A.ADCH = 12
 ▼
ADC Hardware
 │
 ├─ PTC14 Channel 연결
 ├─ Sampling
 ├─ Hold
 ├─ SAR
 └─ Result → RA
 │
 ▼
SC1A.COCO = 1
 ▲
 │ CPU가 SC1A 계속 Read
 │
CPU Polling 탈출
 │
 │ RA Read
 ▼
adc_raw_pot
```

핵심:

```text
SC1A Write
→ Start Event

COCO
→ Hardware Status

RA
→ Result Storage
```

이다.

---

## 15. ADC_CFG1 — ADC 변환 방식과 Clock 조건

현재 코드:

```c
IP_ADC0->CFG1 =
      ADC_CFG1_MODE(
          ADC_MODE_12BIT)
    | ADC_CFG1_ADIV(
          ADC_ADIV_DIV1);
```

현재 raw 결과:

```text
MODE   = 01
ADIV   = 00
ADICLK = 00
CLRLTRG= 0
```

따라서 Register 값은 실질적으로 `0x00000004`가 된다.

---

## 16. CFG1 Field 구조

| Bit | Field | 역할 |
|---:|---|---|
| 8 | `CLRLTRG` | Hardware Trigger Handler에 Latched된 Trigger Clear |
| 7 | Reserved | 예약 |
| 6:5 | `ADIV` | ADCK Divider |
| 4 | Reserved | 예약 |
| 3:2 | `MODE` | ADC Resolution |
| 1:0 | `ADICLK` | ADC Input Clock Select |

Reset:

```text
CFG1 = 0x00000000
```

---

## 17. CFG1.ADICLK

Encoding:

```text
00 → ADC_ALTCLK1
01 → ADC_ALTCLK2
10 → ADC_ALTCLK3
11 → ADC_ALTCLK4
```

현재 코드에서는 `ADICLK`를 명시적으로 OR하지 않는다.

따라서:

```text
ADICLK = 00
→ ALTCLK1
```

이다.

현재 Chip Clock 구조에서 PCC로 선택한 FIRCDIV2가 ADC conversion clock path로 공급되고,
ALTCLK1 경로를 사용한다.

중요한 사고방식:

```text
ADICLK = 00
≠ FIRC를 직접 선택한다
```

정확하게는:

```text
ADICLK = ALTCLK1 선택
PCC가 ALTCLK path에 어떤 Clock을 공급하는지 별도 결정
```

이다.

---

## 18. CFG1.ADIV — ADCK Divider

Encoding:

| ADIV | 실제 Divider |
|---|---:|
| `00` | /1 |
| `01` | /2 |
| `10` | /4 |
| `11` | /8 |

현재:

```text
ADC input clock = 6 MHz
ADIV = 00
```

따라서:

```text
ADCK = 6 MHz / 1
     = 6 MHz
```

이다.

만약:

```text
ADIV = 01
```

로 변경한다면:

```text
ADCK = 3 MHz
```

가 된다.

그 결과:

- Sample 1 cycle 시간 증가
- 전체 Conversion 시간 증가
- Conversion Rate 감소
- ADC Clock이 전기적/Timing 허용 범위를 만족하는지 다시 확인 필요

---

## 19. CFG1.MODE — Resolution

Encoding:

| MODE | Resolution |
|---|---|
| `00` | 8-bit |
| `01` | 12-bit |
| `10` | 10-bit |
| `11` | Reserved |

현재:

```text
MODE = 01
→ 12-bit
```

따라서:

```text
2^12 = 4096 levels
Raw = 0 ~ 4095
```

이다.

만약 MODE를 8-bit로 바꾸면 RA의 유효 Data Bit도 바뀐다.

```text
12-bit → D11:D0
10-bit → D9:D0
8-bit  → D7:D0
```

상위 미사용 Bit는 0이다.

---

## 20. CFG1.CLRLTRG — 현재는 거의 관여하지 않는 Field

`CLRLTRG`는 Hardware Trigger Handler 내부에 Latched된 Trigger를 Clear하는 용도이다.

특징:

```text
Write 1
→ 처리 중인 하나를 제외한 Latched Trigger Clear
→ Self-clear

Write 0
→ 영향 없음
```

현재:

```text
Software Trigger
```

이므로 정상 POT Polling 흐름에서는 사용하지 않는다.

하지만 Trigger/Interrupt/DMA 확장 Hardware Trigger/PDB/TRGMUX를 공부할 때 중요해진다.

---

## 21. CFG1 변경 시 주의사항

ADC가 Conversion 중일 때 `CFG1` 같은 ADC 설정 Register를 변경하면 현재 Conversion이 유효하지 않게 되고 Abort될 수 있다.

따라서 일반적인 설계 원칙:

```text
Conversion Idle 확인
        ↓
CFG1 변경
        ↓
새 설정으로 Conversion 시작
```

이 적절하다.

현재 코드는 CFG1을 초기화 단계에서 설정하고 Runtime에는 변경하지 않으므로 안전하다.

---

## 22. ADC_CFG2 — Sample Time

현재:

```c
IP_ADC0->CFG2 =
    ADC_CFG2_SMPLTS(
        ADC_SAMPLE_TIME);
```

```c
#define ADC_SAMPLE_TIME (12u)
```

따라서:

```text
SMPLTS = 12
```

이다.

---

## 23. CFG2 Field 구조

CFG2에서 현재 핵심 Field:

```text
bits 7:0 = SMPLTS
```

나머지는 Reserved이다.

Reset:

```text
CFG2 = 0x0000000C
```

즉 Reset 기본 Sample Time도 12이다.

---

## 24. SMPLTS Encoding

RM 정의:

```text
실제 Sample Cycle = SMPLTS + 1
```

지원 범위:

```text
2 ~ 256 ADCK cycles
```

`1 cycle` Sample은 지원하지 않는다.

현재:

```text
SMPLTS = 12
```

따라서:

```text
Sample = 13 ADCK
```

이다.

---

## 25. 현재 실제 Sample 시간 계산

현재:

```text
ADCK = 6 MHz
```

1 ADCK:

\[
T_{ADCK} = 1 / 6,000,000
\]

약:

```text
166.67 ns
```

13 cycles:

\[
13 × 166.67 ns
\]

약:

```text
2.17 us
```

따라서 현재 Sample & Hold의 Sampling Phase는 약 2.17 us이다.

주의:

```text
2.17 us
≠ 전체 ADC Conversion 시간
```

이다.

전체 Conversion에는:

- Sampling
- SAR approximation
- Result transfer

등이 포함된다.

---

## 26. 왜 Sample Time을 Register로 조절하는가

ADC 하드웨어 기초 문서에서 학습한 Source Impedance와 직접 연결된다.

```text
높은 Source Impedance
        ↓
ADC 내부 Sample Capacitor 충전이 느림
        ↓
더 긴 Sample Time이 필요할 수 있음
```

반대로:

```text
낮은 Source Impedance
        ↓
Sample Capacitor가 빠르게 Settling
        ↓
짧은 Sample Time으로 Conversion Rate 확보 가능
```

따라서 `SMPLTS`는 단순 Delay가 아니다.

```text
외부 Analog Source의 전기적 특성
↔
ADC 내부 Sampling 조건
```

을 연결하는 Register이다.

---

## 27. CFG2 잘못 설정 시 예상 증상

#### 너무 짧음

가능한 현상:

```text
POT 실제 전압
        ↓
Sample Capacitor가 아직 충분히 Settling 안 됨
        ↓
실제보다 다른 Raw
```

특히 Source Impedance가 높을수록 문제가 커질 수 있다.

#### 너무 김

정확도 측면에서 항상 문제가 되는 것은 아니지만:

- Conversion 처리량 감소
- Response latency 증가
- Continuous Sampling Rate 감소

가 발생할 수 있다.

즉:

```text
무조건 길수록 좋음
```

은 아니다.

---

## 28. ADC_Rn — Conversion Result Register

ADC에는:

```text
RA ~ RP
```

16개의 Result Register가 있다.

각각:

```text
SC1A ↔ RA
SC1B ↔ RB
...
SC1P ↔ RP
```

관계이다.

현재:

```c
IP_ADC0->SC1[0]
IP_ADC0->R[0]
```

를 쓰므로:

```text
SC1A ↔ RA
```

만 사용한다.

---

## 29. RA의 주소 관계

ADC Register Base 기준:

```text
RA offset = 0x48
RB offset = 0x4C
...
RP offset = 0x84
```

각 Result Register 간격:

```text
4 bytes
```

이다.

C 구조체에서는:

```c
IP_ADC0->R[0]
IP_ADC0->R[1]
...
```

형태로 접근한다.

---

## 30. Rn Data Format

12-bit single-ended:

```text
bits 31:12 = 0
bits 11:0  = ADC result
```

즉 unsigned right-justified이다.

예:

```text
ADC result = 0xABC
```

Register:

```text
0x00000ABC
```

형태가 된다.

10-bit:

```text
bits 11:10 = 0
bits 9:0   = result
```

8-bit:

```text
bits 11:8 = 0
bits 7:0  = result
```

이다.

따라서 현재 `uint32_t`로 읽더라도 12-bit Mode에서는 실제 의미 있는 값은 하위 12 bit이다.

---

## 31. Rn은 Read-only

Reference Manual:

```text
Rn = Read-only
```

Writing하면 정상적인 Data Write가 아니라 Bus Transfer Error 대상이 된다.

즉 다음과 같은 코드는 금지:

```c
IP_ADC0->R[0] = 1234u;
```

ADC Result Register는 CPU가 결과를 넣는 Register가 아니다.

```text
ADC Hardware가 Write
CPU가 Read
```

하는 Register이다.

---

## 32. R[0] Read와 COCO의 관계

현재:

```c
result =
    IP_ADC0->R[0];
```

이 단순 Read에는 Side Effect가 있다.

```text
RA Read
→ SC1A.COCO Clear
```

따라서 정상 흐름:

```text
COCO == 1 확인
        ↓
RA Read
        ↓
Conversion Result 확보
        ↓
COCO = 0
```

이다.

이 점 때문에 Polling 함수가 반복 호출될 때 매 Conversion의 상태가 자연스럽게 새로 시작된다.

---

## 33. 현재 ADC0_ReadChannel() 완전 해석

현재 코드:

```c
static uint32_t ADC0_ReadChannel(uint32_t channel)
{
    uint32_t result;

    IP_ADC0->SC1[0] =
        ADC_SC1_ADCH(channel);

    while ((IP_ADC0->SC1[0] &
            ADC_SC1_COCO_MASK) == 0u)
    {
    }

    result =
        IP_ADC0->R[0];

    adc_conversion_count++;

    return result;
}
```

Hardware 의미를 한 줄씩 해석한다.

---

### 33.1 `SC1A.ADCH = channel`

```text
CPU Write
        ↓
COCO Clear
        ↓
Channel MUX Select
        ↓
Software Trigger
        ↓
Sampling Start
```

현재 `channel=12`이면:

```text
PTC14 / ADC0_SE12
```

가 선택된다.

---

### 33.2 `while(COCO == 0)`

CPU가 계속 SC1A를 Read한다.

```text
ADC Hardware:
Sampling → SAR 진행

CPU:
COCO?
COCO?
COCO?
...
```

Hardware가 Conversion을 수행하는 동안 CPU는 이 Loop에 묶여 있다.

---

### 33.3 Conversion 완료

ADC Hardware:

```text
SAR Result
   ↓
RA
   ↓
COCO=1
```

CPU Polling 조건이 False가 되어 Loop를 빠져나온다.

---

### 33.4 `R[0] Read`

```text
CPU가 RA Read
        ↓
result 변수에 복사
        ↓
COCO Clear
```

그 후:

```c
adc_conversion_count++;
```

이 증가한다.

이 변수는 현재 `ADC0_ReadChannel()` 호출에 의해 완료된 Application Conversion 횟수를 센다.

Calibration 내부 Conversion은 이 함수로 수행되지 않으므로 포함되지 않는다.

---

## 34. 현재 일반 Conversion의 상태 머신

현재 구현을 간단한 상태 머신으로 보면:

```text
IDLE
 │
 │ SC1A write
 ▼
CHANNEL SELECT
 │
 ▼
SAMPLING
 │
 ▼
HOLD / SAR
 │
 ▼
RESULT TRANSFER
 │
 ▼
COCO = 1
 │
 │ RA read
 ▼
COCO = 0
 │
 ▼
IDLE
```

CPU와 Hardware를 분리하면:

```text
CPU                           ADC Hardware

SC1A.ADCH=12
  │ ------------------------> Start
                              Sampling
                              SAR
                              RA Write
                              COCO=1
  │ <------------------------ Status

while(COCO==0)

RA Read
  │ ------------------------> COCO Clear

return result
```

이 그림이 현재 ADC Polling 코드의 핵심이다.

---

## 35. Register Reset 값과 현재 코드의 관계

주요 Reset 값:

| Register | Reset |
|---|---:|
| `SC1A~P` | `0x0000001F` |
| `CFG1` | `0x00000000` |
| `CFG2` | `0x0000000C` |
| `RA~RP` | `0x00000000` |
| `SC2` | `0x00000000` |
| `SC3` | `0x00000000` |

이것이 의미하는 초기 상태:

```text
SC1.ADCH = 31
→ Conversion Disable

CFG1.MODE = 00
→ 8-bit reset default

CFG1.ADIV = 00
→ /1

CFG1.ADICLK = 00
→ ALTCLK1

CFG2.SMPLTS = 12
→ 13 ADCK

SC2.ADTRG = 0
→ Software Trigger

SC3.ADCO = 0
→ One-shot

SC3.AVGE = 0
→ HW Average OFF
```

현재 코드는 Reset Default에만 의존하지 않고 필요한 설정을 명시적으로 다시 작성한다.

단, `CFG2.SMPLTS=12`는 Reset 기본값과 동일하다.

---

## 36. 현재 Calibration 순서와 Register Reset Default

현재 코드는 PCC Clock을 구성한 직후 Calibration을 먼저 실행한다.

즉 실제 순서:

```text
PCC/FIRCDIV 설정
        ↓
SC3.CAL + AVGE + AVGS
        ↓
Calibration 완료
        ↓
CFG1.MODE / ADIV
CFG2.SMPLTS
SC2.ADTRG
설정
```

Reference Manual은 Calibration 전에 ADC의 Clock, Reference, Sample Time 등
Calibration에 영향을 줄 설정을 Application 요구에 맞춰 구성할 것을 권고한다.

현재 코드에서 Calibration 전에 명시적으로 쓰지 않은 Register들은 Reset Default를 사용한다.

현재 최종 일반 Conversion 설정과 비교:

```text
CFG1.ADICLK:
Calibration 시 Reset 00
일반 Conversion 00
→ 동일

CFG1.ADIV:
Calibration 시 Reset 00
일반 Conversion 00
→ 동일

CFG2.SMPLTS:
Calibration 시 Reset 12
일반 Conversion 12
→ 동일

SC2.ADTRG:
Calibration 시 Reset 0
일반 Conversion 0
→ 동일

SC2.REFSEL:
Calibration 시 Reset 0
일반 Conversion 0
→ 동일

CFG1.MODE:
Calibration 시 Reset 8-bit
일반 Conversion 12-bit
```

그러나 RM은 Calibration 중 Resolution Mode를 무시한다고 설명한다.

따라서 현재 코드가 실제 동작하는 이유와 Calibration 조건이 서로 모순되는 것은 아니다.

다만 더 명시적인 초기화 설계라면:

```text
ADC configuration
        ↓
Calibration
        ↓
Normal conversion
```

순서가 의도를 읽기 쉽고 RM 권고와 더 직접적으로 대응한다.

이 항목은 Header/API 버전 문제가 아니라 **초기화 순서의 설계 가독성/명시성에 대한 검토 사항**이다.

제어·보정 Register 문서에서 Calibration 상세와 함께 다시 정리한다.

---

## 37. Debugger에서 확인할 값

현재 기본 변환 Register 문서에서 가장 가치 있는 Register:

```text
PCC_ADC0
ADC_SC1A
ADC_CFG1
ADC_CFG2
ADC_RA
```

---

### 37.1 초기화 완료 직후

예상 의미:

```text
PCC_ADC0.CGC = 1
PCC_ADC0.PCS = FIRCDIV2 선택 값

CFG1.MODE = 01
CFG1.ADIV = 00
CFG1.ADICLK = 00

CFG2.SMPLTS = 12

SC1A.ADCH = 31 또는 마지막 상태
```

현재 코드에서는 Calibration 이후 `SC1A=ADCH_MASK`로 만들고,
일반 설정을 수행한다.

---

### 37.2 POT Conversion 시작 직후

```text
SC1A.ADCH = 12
COCO = 0
```

ADC는 Conversion 중이다.

---

### 37.3 Conversion 완료 후 RA Read 전

이 시점을 Breakpoint로 잡을 수 있다면:

```text
SC1A.COCO = 1
RA = 0 ~ 4095
```

이다.

---

### 37.4 RA Read 후

```text
result = ADC Raw
SC1A.COCO = 0
```

가 된다.

---

## 38. 추천 Breakpoint 위치

`ADC0_ReadChannel()`을 다음처럼 관찰한다.

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH(channel);     // BP-A

while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}

result =
    IP_ADC0->R[0];             // BP-B

adc_conversion_count++;        // BP-C
```

#### BP-A 직전

확인:

- 이전 `COCO`
- 이전 `ADCH`
- 이전 `RA`

#### SC1A Write 직후

확인:

- `ADCH=12`
- `COCO=0`
- `SC2.ADACT`는 제어·보정 Register 문서에서 확인

#### BP-B

Polling을 빠져나왔으므로:

```text
COCO=1
```

이어야 한다.

#### BP-C

RA를 이미 읽었으므로:

```text
COCO=0
result = 방금 읽은 Raw
```

상태를 기대한다.

---

## 39. 실패 조건별 Register 추적

### 39.1 POT를 돌려도 Raw가 안 변함

확인 순서:

```text
SC1A.ADCH == 12 ?
        ↓
CFG1.MODE == 01 ?
        ↓
PCC_ADC0 Clock 정상 ?
        ↓
COCO는 반복해서 Set되는가?
        ↓
RA는 변하는가?
```

RA 자체가 변하지 않는다면 ADC input/Channel/Reference/Sampling 쪽을 본다.

RA는 변하지만 `adc_raw_pot`이 안 변한다면 Software 변수/Breakpoint/최적화 쪽을 본다.

---

### 39.2 COCO가 계속 0

가능한 원인 범주:

- ADC Functional Clock 문제
- Conversion이 실제로 시작되지 않음
- 잘못된 ADCH
- Conversion이 계속 Abort됨
- 설정 Register를 Conversion 중 계속 Write
- Calibration/Trigger 상태 문제

현재 Polling에는 Timeout이 없으므로:

```text
COCO가 영원히 0
→ CPU가 while에서 영구 정지
```

할 수 있다.

실전 설계에서는 Timeout/오류복구를 추가할 가치가 있다.

---

### 39.3 값이 예상보다 낮음

가능한 원인:

- 실제 Vin이 낮음
- VREF 가정 불일치
- Sample Time 부족
- Source Impedance 영향
- Analog noise
- Calibration 문제
- POT 끝단/저항/보드 회로 오차

Register 쪽에서는:

```text
MODE
SMPLTS
ADCK
REFSEL
Calibration 관련 값
```

을 순서대로 확인한다.

---

### 39.4 MODE를 바꿨는데 Scaling이 이상함

예:

```text
MODE = 8-bit
```

이면 Raw 최대는:

```text
255
```

인데 Software는 아직:

```text
ADC_MAX_CODE = 4095
```

를 사용한다.

그러면 ADC는 정상이어도 Scaling 결과가 잘못된다.

즉 Register 변경은 Application Scaling과 함께 변경해야 한다.

---

## 40. 현재 코드에서 Register와 Software 상수 대응

| 코드 상수 | Hardware 의미 |
|---|---|
| `ADC_POT_CHANNEL=12` | `SC1A.ADCH=01100`, AD12 |
| `ADC_MODE_12BIT=1` | `CFG1.MODE=01` |
| `ADC_ADIV_DIV1=0` | `CFG1.ADIV=00` |
| `ADC_SAMPLE_TIME=12` | `CFG2.SMPLTS=12`, 실제 13 ADCK |
| `ADC_PCC_CLOCK_SOURCE=3` | `PCC_ADC0.PCS`에서 FIRCDIV2 |
| `ADC_FIRCDIV2_DIV8=4` | FIRC 48 MHz → FIRCDIV2 6 MHz |
| `ADC_CODE_COUNT=4096` | 12-bit Quantization Level 수 |
| `ADC_MAX_CODE=4095` | 12-bit 최대 Raw Code |

---

## 41. 현재 코드에서 CPU가 직접 하는 것 / Hardware가 하는 것

### CPU

```text
PCC Clock 설정
CFG1 설정
CFG2 설정
SC1A.ADCH Write
COCO Read
RA Read
Raw → mV 계산
Raw → PWM 계산
```

### ADC Hardware

```text
Channel MUX 적용
Input Sampling
Sample/Hold
Successive Approximation
Conversion Result 생성
RA Write
COCO Set
RA Read에 따른 COCO Clear
```

이 둘을 섞지 않는 것이 ADC Register 학습의 핵심이다.

---

## 42. 기본 변환 Register 문서에서 반드시 설명할 수 있어야 하는 문장

#### SC1A

> Software Trigger Mode에서 SC1A의 ADCH에 유효 Channel을 Write하면 Channel 선택과 Conversion 시작이 동시에 일어나며, Conversion이 완료되면 ADC Hardware가 COCO를 Set한다.

#### COCO

> COCO는 CPU가 만드는 Flag가 아니라 ADC Hardware가 Conversion 완료 조건에 따라 Set하는 Status Flag이며, 대응 SC1 Write 또는 Rn Read로 Clear된다.

#### CFG1

> CFG1은 ADC의 Resolution과 내부 ADCK 생성 조건을 결정하며, 현재 코드에서는 MODE=01로 12-bit, ADIV=00으로 /1, ADICLK=00으로 ALTCLK1을 사용한다.

#### CFG2

> CFG2의 SMPLTS는 Sample & Hold가 입력에 연결되는 Sampling 시간을 ADCK cycle 단위로 설정하며, 현재 값 12는 실제 13 ADCK, ADCK 6 MHz에서는 약 2.17 us이다.

#### RA

> RA는 SC1A가 제어한 Conversion 결과를 ADC Hardware가 저장하는 Read-only Result Register이며, 현재 12-bit Mode에서 하위 12 bit에 unsigned right-justified 값 0~4095가 저장된다.

---

## 43. 기본 변환 Register 문서 확인 문제

1. 왜 `SC1A.ADCH=12` Write는 단순 Channel 설정이 아니라 Conversion Trigger이기도 한가?
2. `SC1B`에 Channel 12를 Write하면 현재 Software Trigger 방식에서 Conversion이 시작되는가?
3. Conversion 진행 중 `SC1A`에 다른 Channel을 Write하면 기존 Conversion은 어떻게 되는가?
4. `COCO=1`은 누가 Set하는가?
5. `COCO`는 어떤 두 가지 대표 동작에서 Clear되는가?
6. 현재 `AIEN=0`인데 COCO가 1이 될 수 있는가?
7. `AIEN=1`이면 Conversion 자체가 달라지는가, 완료 통보 방식이 달라지는가?
8. `CFG1.MODE=01`은 몇 bit Conversion인가?
9. `CFG1.ADIV=01`로 바꾸면 현재 6 MHz 입력에서 ADCK는 얼마인가?
10. 현재 `CFG1.ADICLK=00`은 "FIRC 직접 선택"이라는 뜻인가?
11. `CFG2.SMPLTS=12`가 왜 12 cycle이 아니라 13 cycle인가?
12. 현재 Sample Time 약 2.17 us는 전체 Conversion Time인가?
13. Source Impedance가 높을 때 SMPLTS를 늘리는 이유는 무엇인가?
14. 12-bit Mode의 RA에서 의미 있는 bit는 어디인가?
15. 왜 `R[0]`에 Software가 값을 Write하면 안 되는가?
16. `R[0]`을 읽었을 때 COCO에는 어떤 변화가 생기는가?
17. MODE를 8-bit로 바꾸고 `ADC_MAX_CODE=4095`를 그대로 두면 어떤 문제가 생기는가?
18. COCO Polling에 Timeout이 없을 때 ADC Hardware Fault가 발생하면 CPU에 어떤 현상이 생길 수 있는가?

---

## 44. Debug 기록 양식

| 항목 | POT 최소 | POT 중간 | POT 최대 |
|---|---:|---:|---:|
| `SC1A.ADCH` | 12 | 12 | 12 |
| `CFG1.MODE` | 1 | 1 | 1 |
| `CFG1.ADIV` | 0 | 0 | 0 |
| `CFG2.SMPLTS` | 12 | 12 | 12 |
| `adc_raw_pot` |  |  |  |
| `adc_mv_pot` |  |  |  |
| `COCO` 완료 시 | 1 | 1 | 1 |

현재 측정장비가 없다면 실제 Pin 전압은 아직 기록하지 않고,
Debugger에서 관찰 가능한 값만 기록한다.

---

## 45. 출처 추적

이 문서의 Register 의미는 다음 자료를 기준으로 작성한다.

| 내용 | 기준 자료 |
|---|---|
| ADC0 현재 구현 | [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c) |
| ADC SC1n | S32K144 Reference Manual §35.4.1 |
| ADC CFG1 | S32K144 Reference Manual §35.4.2 |
| ADC CFG2 | S32K144 Reference Manual §35.4.3 |
| ADC Rn | S32K144 Reference Manual §35.4.4 |
| ADC Conversion Control | S32K144 Reference Manual §35.5.4 |
| ADC Clock Path | S32K144 Reference Manual §6.6.5 / Figure 6-9 |
| PCC ADC0 | S32K144 Reference Manual §29.5.21 |
| ADC Electrical Limits | S32K1xx Data Sheet ADC Electrical Specifications |

## 관련 문서

- [ADC Hardware Fundamentals](../adc/adc-hardware-fundamentals.md)
- [ADC Control and Calibration Registers](adc-control-calibration-registers.md)
- [ADC Trigger, Polling and Interrupt](../adc/adc-trigger-polling-and-interrupt.md)
- [ADC/PWM Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
- [ADC Document Index](../../../references/s32k144-adc-document-index.md)
