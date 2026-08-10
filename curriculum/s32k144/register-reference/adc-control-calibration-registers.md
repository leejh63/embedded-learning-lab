---
title: S32K144 ADC Control, Compare and Calibration Registers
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

# S32K144 ADC Control, Compare and Calibration Registers

> [!NOTE]
> **Revision / verification boundary**
>
> 저장소의 현재 S32K144 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2와
> S32K1xx Data Sheet Rev.15이다. 이 문서의 상세 section 번호와 일부 직접 대조 내용에는
> 입력 학습 패키지에서 사용한 S32K144 standalone 자료 및 Rev.13 교차검수 흔적이 남아 있다.
> 따라서 설명 깊이와 최신 Revision 검증 완료 상태를 동일하게 취급하지 않는다.
> Rev.14.2 본문, 현재 RTD header, 실제 MCU Mask Set과의 최종 대조는 `OPEN-008` 추적 대상으로 둔다.

> [!WARNING]
> **현재 동작 코드의 Calibration은 기능 동작 확인과 정확도 절차 준수를 분리해서 본다.**
>
> 입력 패키지의 Rev.13 교차검수에서는 Data Sheet 수준의 ADC 정확도를 목표로 할 때
> Calibration 전에 VREF 안정화, Calibration용 ADCK 제한, 그리고
> `CLPS`, `CLP3`, `CLP2`, `CLP1`, `CLP0`, `CLPX`, `CLP9`의 사전 Clear 절차가 확인되었다.
> 현재 실제 Build/Run된 `main.c`는 32-sample Hardware Average로 Calibration을 수행하지만
> 위 CLPx 사전 Clear를 수행하지 않는다.
>
> 따라서 현재 기준 코드는 **POT→ADC→PWM Functional PASS** 증거로 유지한다.
> 다만 ADC absolute accuracy 또는 Calibration procedure compliance를 PASS로 표시하지 않는다.
> 검증하지 않은 수정 코드를 기존 기준 코드 대신 정본으로 교체하지 않는다.

## 0. 목적과 범위

기본 변환 Register 문서에서는 현재 동작 코드의 기본 변환 경로를 다음 Register를 중심으로 분석했다.

```text
PCC_ADC0
  ↓
SC1A
  ↓
CFG1
  ↓
CFG2
  ↓
RA
```

이 문서에서는 그 위에 붙는 **ADC 동작 정책과 보정 기능**을 분석한다.

```text
SC2
 ├─ Trigger 방식
 ├─ Conversion Active 상태
 ├─ Automatic Compare
 ├─ DMA Request Enable
 └─ Reference 선택

SC3
 ├─ Calibration
 ├─ One-shot / Continuous
 └─ Hardware Averaging

CV1 / CV2
 └─ Automatic Compare 기준값

Calibration Registers
 ├─ BASE_OFS
 ├─ OFS
 ├─ USR_OFS
 ├─ XOFS / YOFS
 ├─ G / UG
 ├─ CLPS
 ├─ CLP3 / CLP2 / CLP1 / CLP0
 ├─ CLPX / CLP9
 └─ CLPx_OFS
```

구현 기준은 계속 [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c)이다.

현재 일반 ADC 변환 설정:

```text
Trigger        = Software
Mode           = One-shot
Completion     = Polling
Result Read    = CPU
Compare        = OFF
DMA            = OFF
HW Average     = OFF
Reference      = VREFH / VREFL
Startup Cal    = ON, 32-sample averaging
```

#### 이번 문서에서 반복하지 않는 내용

이전 Stage에서 이미 다룬 다음 내용은 필요한 연결만 사용한다.

- POT / Source Impedance / Sample & Hold
- SAR 원리
- 12-bit / 4096 level / 0~4095
- PCC 기본 원리
- SC1A의 ADCH / AIEN / COCO
- CFG1 MODE / ADIV / ADICLK
- CFG2 SMPLTS
- RA result format
- 일반 NVIC 구조
- eDMA TCD 자체의 기초

Cookbook/API/Header/RTD 차이 및 그로 인한 빌드 실패 과정도 계속 제외한다.

---

## 1. 현재 코드에서 SC2와 SC3가 어디에 있는가

현재 `ADC0_Init()`의 관련 부분:

```c
/* Calibration */
IP_ADC0->SC3 =
      ADC_SC3_CAL_MASK
    | ADC_SC3_AVGE_MASK
    | ADC_SC3_AVGS(
          ADC_CAL_AVGS_32);

while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}

/* 이후 일반 ADC 설정 */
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
```

여기서 SC2와 SC3의 최종 일반 변환 상태는:

```text
SC2 = 0
SC3 = 0
```

에 가깝다.

하지만 `0`이라고 해서 "아무 기능도 없음"이라는 뜻은 아니다.

```text
SC2.ADTRG = 0  → Software Trigger
SC2.ACFE  = 0  → Compare OFF
SC2.DMAEN = 0  → DMA OFF
SC2.REFSEL= 00 → Primary VREFH/VREFL

SC3.ADCO  = 0  → One-shot
SC3.AVGE  = 0  → HW Average OFF
SC3.CAL   = 0  → Calibration inactive
```

즉 **Reset/Zero 상태 자체에도 명확한 기능 의미가 있다.**

---

## 2. ADC_SC2 — ADC의 “변환 주변 정책” Register

Reference Manual은 SC2가 다음 기능을 포함한다고 정의한다.

```text
- Conversion Active 상태
- Hardware / Software Trigger 선택
- Automatic Compare
- DMA request
- Voltage Reference
- Multiplexed Hardware Trigger 상태/오류
```

Register offset:

```text
ADC base + 0x90
```

Reset:

```text
0x00000000
```

---

## 3. SC2 전체 Field

| Bit | Field | Access 성격 | 역할 |
|---:|---|---|---|
| 27:24 | `TRGSTERR` | status / W1C 계열 | Multiplexed Hardware Trigger 누락 오류 |
| 19:16 | `TRGSTLAT` | status | Latched Hardware Trigger 상태 |
| 14:13 | `TRGPRNUM` | status | 현재 처리 중인 Trigger 번호 |
| 7 | `ADACT` | RO | Conversion 또는 HW Average 진행 상태 |
| 6 | `ADTRG` | RW | Software / Hardware Trigger 선택 |
| 5 | `ACFE` | RW | Automatic Compare Enable |
| 4 | `ACFGT` | RW | Compare 방향/경계 포함 조건 |
| 3 | `ACREN` | RW | Single threshold / Range compare 선택 |
| 2 | `DMAEN` | RW | Conversion Complete DMA Request Enable |
| 1:0 | `REFSEL` | RW | ADC Reference pair 선택 |

Reserved bit는 변경하지 않는다.

---

## 4. SC2.ADACT — “ADC가 지금 바쁜가?”

Field:

```text
bit 7 ADACT
```

의미:

```text
0 → Conversion 진행 중 아님
1 → Conversion 또는 Hardware Averaging 진행 중
```

`ADACT`는 CPU가 Set하는 Control Bit가 아니라 **ADC Hardware 상태**이다.

현재 Software Trigger 흐름:

```text
SC1A.ADCH = 12 Write
        ↓
Conversion 시작
        ↓
ADACT = 1
        ↓
Sample / SAR
        ↓
Conversion 완료
        ↓
ADACT = 0
```

Hardware Average를 사용할 경우:

```text
4/8/16/32개 Conversion 전체가 끝날 때까지
ADACT = 1
```

상태가 유지된다.

#### COCO와 ADACT의 차이

```text
ADACT
= "ADC가 지금 작업 중인가?"

COCO
= "해당 SC1n/Result slot의 완료 조건이 충족되었는가?"
```

현재 One-shot / Compare OFF / Average OFF에서는 두 값이 거의 반대로 움직이는 것처럼 보이지만,
기능을 확장하면 동일한 개념이 아니다.

#### Debugger 활용

변환 직후:

```text
SC1A.ADCH = 12
ADACT = 1
COCO = 0
```

완료 후 RA를 읽기 전:

```text
ADACT = 0
COCO = 1
```

를 기대할 수 있다.

---

## 5. SC2.ADTRG — Software Trigger vs Hardware Trigger

Field:

```text
bit 6 ADTRG
```

```text
0 → Software Trigger
1 → Hardware Trigger
```

현재 코드:

```c
IP_ADC0->SC2 =
    ADC_SC2_ADTRG(0u);
```

따라서:

```text
ADTRG = 0
```

이다.

이때:

```text
SC1A Write
→ Conversion Start
```

이다.

Hardware Trigger에서는:

```text
ADTRG = 1
```

후 ADC의 Hardware Trigger 입력 `ADHWT`와 Trigger select event `ADHWTSn` 조건이 만족될 때 변환이 시작된다.

이 상세 경로는 Trigger/Polling/Interrupt 문서/3B에서 PDB/TRGMUX와 함께 다룬다.

#### 매우 중요한 Calibration 제약

Reference Manual의 Calibration 동작에서는:

```text
ADTRG = 0
→ CAL set 가능, Calibration 자동 시작

ADTRG = 1
→ CAL이 정상적으로 Set되지 않음
```

으로 정의된다.

따라서 Hardware Trigger 기반 Application도 **Calibration 단계에서는 Software Trigger 조건이 필요**하다.

---

## 6. SC2.ACFE — Automatic Compare Enable

Field:

```text
bit 5 ACFE
```

```text
0 → Compare OFF
1 → Compare ON
```

현재:

```text
ACFE = 0
```

따라서 모든 정상 Conversion 결과가 Compare 조건 없이 RA로 전달된다.

Compare를 Enable하면 ADC는 단순 변환기가 아니라:

```text
Analog Input
   ↓
ADC Conversion
   ↓
Digital Result
   ↓
Hardware Threshold / Range 판정
   ↓
조건을 만족한 경우에만
COCO / Result transfer
```

구조로 사용할 수 있다.

---

## 7. CV1 / CV2 — Compare 기준값

Register:

```text
CV1 offset = 0x88
CV2 offset = 0x8C
```

둘 다 Result Register와 같은 방식으로 ADC mode에 맞는 유효 bit를 사용한다.

현재 12-bit에서는 일반적으로 비교에 의미 있는 값은 12-bit 변환 결과와 동일한 scale로 생각하면 된다.

예:

```text
VREF = 5 V
12-bit

2.5 V 부근 threshold
≈ 2048
```

를 CV1에 넣어 threshold monitor로 사용할 수 있다.

`CV2`는:

```text
ACREN = 1
```

인 Range Compare에서만 사용한다.

---

## 8. ACFGT / ACREN — Compare 조건을 조합하는 방식

Field:

```text
ACFGT bit4
ACREN bit3
```

이다.

`ACFE=1`이 전제다.

### 8.1 ACREN = 0 — 단일 Threshold

CV1만 사용한다.

#### ACFGT = 0

```text
Result < CV1
```

일 때 Compare True.

#### ACFGT = 1

```text
Result >= CV1
```

일 때 Compare True.

예:

```text
CV1 = 3000

ACFE=1
ACREN=0
ACFGT=1
```

이면:

```text
ADC Raw >= 3000
```

일 때만 Compare True다.

---

## 9. ACREN = 1 — Range Compare

CV1과 CV2 둘 다 사용한다.

조건은 **CV1과 CV2의 대소 관계까지 포함하여 총 4가지**가 된다.

Reference Manual의 6개 Compare mode를 표로 정리하면:

| ACFGT | ACREN | CV1/CV2 관계 | Compare True 조건 |
|---:|---:|---|---|
| 0 | 0 | 무관 | Result < CV1 |
| 1 | 0 | 무관 | Result >= CV1 |
| 0 | 1 | CV1 <= CV2 | Result < CV1 **OR** Result > CV2 |
| 0 | 1 | CV1 > CV2 | Result < CV1 **AND** Result > CV2 |
| 1 | 1 | CV1 <= CV2 | Result >= CV1 **AND** Result <= CV2 |
| 1 | 1 | CV1 > CV2 | Result >= CV1 **OR** Result <= CV2 |

즉 `ACFGT`를 단순히:

```text
0 = Less
1 = Greater
```

로만 외우면 Range mode에서 이해가 깨진다.

---

## 10. Automatic Compare의 가장 중요한 Side Effect

Compare OFF:

```text
Conversion 완료
        ↓
RA 갱신
        ↓
COCO = 1
```

Compare ON + 조건 True:

```text
Conversion 완료
        ↓
Compare True
        ↓
RA 갱신
        ↓
COCO = 1
```

Compare ON + 조건 False:

```text
Conversion 완료
        ↓
Compare False
        ↓
RA로 Result 전달 안 함
        ↓
COCO도 Set 안 함
```

이 부분은 현재 Polling 코드를 그대로 둔 상태에서 Compare를 켤 때 매우 중요하다.

현재:

```c
while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}
```

인데 Compare 조건이 False라면:

```text
ADC Hardware는 Conversion 자체를 끝냈음
하지만 COCO는 0
CPU는 while에서 계속 기다림
```

이 될 수 있다.

즉 **Compare 기능을 Enable하고 기존 COCO Polling 패턴을 그대로 사용하면 의도적으로 Blocking될 수 있다.**

Compare는 단순한 "결과 비교 보조 기능"이 아니라 완료 조건 자체를 바꿀 수 있다.

---

## 11. Automatic Compare의 활용 예

예: 온도센서가 임계값을 넘었을 때만 CPU에 알리고 싶다고 가정한다.

```text
Sensor
  ↓
ADC
  ↓
Hardware Compare
  ↓
Threshold 만족?
 ├─ NO → CPU 깨우지 않음
 └─ YES
      ↓
     COCO
      ↓
 AIEN=1이면 Interrupt
      ↓
     CPU
```

특히 Wait / Normal Stop에서도 ADC Compare + Interrupt 조합을 이용해 조건 충족 시 MCU를 깨우는 구조가 가능하다.

현재 POT 밝기 실습에는 필요하지 않지만 저전력 센서 모니터링에서 매우 실용적인 기능이다.

---

## 12. SC2.DMAEN — ADC와 eDMA의 연결점

Field:

```text
bit 2 DMAEN
```

```text
0 → DMA request OFF
1 → DMA request ON
```

Reference Manual의 정확한 조건:

> `DMAEN=1`이고 ADC Conversion Complete event로 어떤 `SC1n[COCO]`가 Assert되면 ADC DMA Request를 Assert한다.

즉:

```text
ADC Conversion
      ↓
COCO Set 조건 충족
      ↓
SC2.DMAEN = 1 ?
      ↓ YES
ADC DMA Request
      ↓
DMAMUX
      ↓
eDMA Channel
```

현재:

```text
DMAEN = 0
```

이므로 CPU가 직접 RA를 읽는다.

ADC-DMA 파이프라인 문서에서는:

```text
ADC Rn → SRAM buffer
```

를 CPU 대신 eDMA가 수행하도록 연결한다.

#### Compare와 DMA의 관계

DMA Request는 COCO에 연결되어 있다.

따라서 Compare가 Enabled되어 조건이 False라면:

```text
COCO 안 뜸
→ ADC DMA Request도 발생하지 않음
```

이 된다.

이 조합을 모르고 쓰면 "ADC는 변환하는데 DMA가 가끔 안 온다"는 현상을 만들 수 있다.

---

## 13. SC2.REFSEL — ADC 기준 전압 선택

Field:

```text
bits 1:0 REFSEL
```

Reference Manual:

```text
00 → Primary reference: VREFH / VREFL
01 → Alternate reference: VALTH 계열
10 → Reserved
11 → Reserved
```

S32K144 chip-specific ADC 정보에서는:

```text
Primary   = VREFH / VREFL
Alternate = VALTH / VREFL
```

로 연결된다.

현재:

```text
REFSEL = 00
```

이다.

즉 ADC 하드웨어 기초 문서에서 공부한:

```text
Raw =
Vin / (VREFH - VREFL)
```

의 기준은 현재 Primary Reference pair다.

#### 중요

`REFSEL`을 바꾸면 단순히 Register 값 하나만 바뀌는 것이 아니라:

```text
같은 Vin
+
다른 Reference
→ 다른 Raw
```

가 될 수 있다.

따라서 mV 환산 상수도 Reference와 일치해야 한다.

---

## 14. TRGSTLAT / TRGSTERR / TRGPRNUM — Hardware Trigger용 Status

현재 Software Trigger에서는 사실상 관찰 가치가 낮다.

하지만 Hardware Trigger를 사용하면 중요하다.

### `TRGSTLAT[19:16]`

각 Multiplexed Trigger Request가 Latched되어 있는지 나타낸다.

```text
bit16 → trigger request 0
bit17 → trigger request 1
...
```

### `TRGPRNUM[14:13]`

현재 ADC가 처리 중인 Trigger number를 나타낸다.

단, 해당 Trigger의 `TRGSTLAT` 상태와 함께 해석해야 한다.

### `TRGSTERR[27:24]`

Hardware Trigger Request가 이미 Latched되어 있거나 처리 중이라 새 Request가 놓친 경우를 나타낸다.

개별 bit가 각 Trigger Request에 대응하며, **1을 써서 Clear**한다.

즉 Hardware Trigger가 너무 빠르게 들어오거나 ADC가 이를 처리하지 못하면:

```text
새 Trigger
   ↓
기존 Trigger 아직 latched / processing
   ↓
Miss
   ↓
TRGSTERR
```

를 통해 확인할 수 있다.

이것은 Trigger/Interrupt/DMA 확장 문서에서 Sampling 주기 설계와 직접 연결한다.

---

## 15. ADC_SC3 — Calibration / Continuous / Hardware Average

Register offset:

```text
ADC base + 0x94
```

Reset:

```text
0x00000000
```

Field:

| Bit | Field | 역할 |
|---:|---|---|
| 7 | `CAL` | Self Calibration Start / Active |
| 3 | `ADCO` | Continuous Conversion Enable |
| 2 | `AVGE` | Hardware Average Enable |
| 1:0 | `AVGS` | Hardware Average Sample 수 |

---

## 16. SC3.CAL — Self Calibration

Field:

```text
bit7 CAL
```

Software가:

```text
CAL = 1
```

을 요청하면 Calibration Sequence가 시작된다.

동작 중:

```text
CAL = 1
```

을 유지하고, 완료되면 Hardware가:

```text
CAL = 0
```

으로 Clear한다.

현재 코드:

```c
IP_ADC0->SC3 =
      ADC_SC3_CAL_MASK
    | ADC_SC3_AVGE_MASK
    | ADC_SC3_AVGS(3u);
```

즉:

```text
CAL  = 1
AVGE = 1
AVGS = 11
```

이다.

---

## 17. Calibration 시작 시 기존 Conversion은 어떻게 되는가

`CAL=1`을 Set하면 진행 중인 일반 Conversion은 Abort된다.

따라서 Calibration은 Runtime 중 아무 때나 가볍게 켜는 기능이 아니다.

또 Calibration이 시작된 뒤에는:

```text
- ADC Register Write 금지
- Stop mode 진입 금지
```

가 중요하다.

Calibration 중 ADC Register를 Write하거나 Stop mode에 들어가면 Calibration이 Abort되어 결과가 무효가 될 수 있다.

---

## 18. 왜 Calibration은 32-sample Average가 필수인가

Reference Manual은 Calibration에서:

```text
AVGE = 1
AVGS = 11
→ 32 samples
```

를 **mandatory** 조건으로 둔다.

현재 코드가 정확히 이 조건을 사용한다.

Calibration은 단일 외부 센서 값을 안정화하려는 작업이 아니라 ADC 내부 Offset/Gain/Capacitor mismatch 등에 대한 보정값을 계산하는 과정이다.

한 번의 내부 측정값만 사용하면:

```text
thermal noise
conversion noise
internal variation
```

등의 영향이 Calibration parameter에 바로 섞일 수 있다.

32-sample Hardware Average는 Calibration 계산의 안정성을 높이는 데 사용된다.

중요:

```text
Calibration 32-sample Average
≠
Application Sensor Filtering
```

이다.

---

## 19. SC3.ADCO — One-shot vs Continuous

Field:

```text
bit3 ADCO
```

```text
0 → One conversion
    또는 AVGE=1이면 한 세트의 Average conversion

1 → Continuous conversion
    또는 AVGE=1이면 Average set를 계속 반복
```

현재:

```text
ADCO = 0
```

이다.

따라서 현재 `ADC0_ReadChannel(12)`은:

```text
SC1A Write
  ↓
Conversion 1회
  ↓
COCO
  ↓
끝
```

이다.

#### ADCO=1이면

```text
Trigger 1회
  ↓
Conversion
  ↓
Conversion
  ↓
Conversion
  ↓
...
```

계속 같은 SC1 register가 지정한 Channel을 변환한다.

Continuous Conversion은 Trigger/Interrupt/DMA 확장 문서에서 Polling / Interrupt / DMA 조합별로 비교한다.

---

## 20. SC3.AVGE / AVGS — Hardware Averaging

### AVGE

```text
0 → Average OFF
1 → Average ON
```

### AVGS

| AVGS | 평균 Sample 수 |
|---|---:|
| `00` | 4 |
| `01` | 8 |
| `10` | 16 |
| `11` | 32 |

현재 일반 POT 변환:

```text
AVGE = 0
```

Calibration 동안만:

```text
AVGE=1
AVGS=11
```

이다.

---

## 21. Hardware Average가 동작할 때 COCO는 언제 뜨는가

예: AVGE=1, AVGS=01 → 8-sample average.

```text
1회 변환 → accumulator
2회 변환 → accumulator
3회 변환 → accumulator
...
8회 변환
   ↓
Average 계산
   ↓
RA로 Average Result 전달
   ↓
COCO=1
```

따라서:

```text
개별 Conversion 완료마다 COCO=1
```

이 아니다.

Hardware Average 전체 세트가 완료되어야 COCO가 Set된다.

`ADACT`는 이 전체 과정 중 계속 1이다.

---

## 22. Hardware Average + Compare

둘을 동시에 사용할 수 있다.

이 경우 Compare 대상은:

```text
개별 Raw
```

가 아니라:

```text
Averaged Result
```

이다.

즉:

```text
8개 변환
   ↓
Average
   ↓
Compare
   ↓
조건 True
   ↓
RA / COCO
```

순서가 된다.

조건이 False라면 RA transfer / COCO가 발생하지 않을 수 있다.

---

## 23. Hardware Average vs Software Moving Average

둘 다 Noise를 줄이는 목적에 사용할 수 있지만 구조가 다르다.

### ADC Hardware Average

```text
Trigger
  ↓
ADC Hardware가 N번 변환
  ↓
내부 accumulator
  ↓
평균
  ↓
하나의 RA 결과
  ↓
CPU
```

장점:

- CPU가 N개의 Raw를 직접 처리하지 않음
- ADC 내부에서 완료
- Interrupt/DMA 이벤트 수도 줄일 수 있음

단점:

- 개별 Sample 값이 Software에 보이지 않음
- Filter 구조를 마음대로 바꾸기 어려움
- Average set 완료까지 latency 증가

### Software 8-sample Moving Average

```text
Raw0
Raw1
...
Raw7
  ↓
SRAM buffer
  ↓
CPU
  ↓
Moving Average
```

장점:

- 개별 Raw 보존 가능
- Rolling average / median / IIR 등으로 확장 가능
- Debug/분석 유리

단점:

- CPU/Memory 사용
- 데이터 전달 경로 필요

ADC→PWM Application Data Path에서는 현재 요구사항대로 **Raw 8개 Software Moving Average**를 구현하는 구조를 중심으로 다룬다.

---

## 24. Calibration이 실제로 무엇을 보정하는가

Reference Manual은 Calibration 완료 시 다음을 자동 생성한다고 정의한다.

```text
Offset correction value  → OFS
Gain calibration value   → G
Calibration values       → CLPx
```

즉 Calibration은 단순히:

```text
"ADC가 정상인지 테스트"
```

만 하는 것이 아니라 실제 Conversion path에 사용할 보정 parameter를 만든다.

개념:

```text
Ideal ADC
Vin
 ↓
Perfect code
```

실제 ADC:

```text
Vin
 ↓
Internal offset / gain / capacitor mismatch
 ↓
Raw error
```

Calibration:

```text
Internal calibration sequence
   ↓
OFS / G / CLPx 계산
   ↓
향후 Conversion 보정
```

---

## 25. ADC_BASE_OFS

Offset:

```text
0x98
```

Reset:

```text
0x00000040
```

핵심 Field:

```text
BA_OFS
```

Calibration algorithm이 `OFS`를 계산할 때 사용하는 Base Offset value다.

일반 Application이 POT 값을 읽을 때 매 Conversion마다 직접 조작하는 Register가 아니다.

현재 코드도 직접 접근하지 않는다.

---

## 26. ADC_OFS — Calibration-generated Offset Correction

Offset:

```text
0x9C
```

`OFS`는 Calibration Algorithm이 생성한 Offset Error Correction value를 담는다.

Reference Manual의 핵심 동작:

```text
Conversion result
        ↓
OFS 보정값 subtraction
        ↓
Result 범위 saturation 처리
        ↓
Rn
```

즉 OFS는 단순 "오차 기록용"이 아니라 실제 Conversion result correction path에 들어간다.

Calibration 완료 후 Hardware가 자동 설정한다.

#### OFS를 사용자가 덮어쓸 수는 있는가?

가능하지만, Calibration이 만든 값과 다른 값을 쓰면 ADC accuracy specification을 만족하지 못할 수 있다.

따라서 일반 실습에서는:

```text
읽어서 관찰
→ 가능

임의 변경
→ 권장하지 않음
```

으로 본다.

---

## 27. ADC_USR_OFS — Application-level Offset

Offset:

```text
0xA0
```

사용자가 정의하는 Offset Error Correction value다.

`OFS`가 ADC 자체 Calibration-generated correction에 가깝다면:

```text
USR_OFS
→ Application / board / sensor 경로의 추가 Offset 보정
```

용도로 볼 수 있다.

예를 들어 실제 센서 연결 전체가 항상 +10 code 정도 bias를 가진다고 측정·검증했다면,
User Offset 기능을 고려할 수 있다.

하지만 현재 POT 실습에서는 사용하지 않는다.

---

## 28. XOFS / YOFS

Offset:

```text
XOFS = 0xA4
YOFS = 0xA8
```

ADC 내부 Error Correction Algorithm에 사용되는 X/Y offset parameter다.

현재 사용자 코드에서는 직접 변경하지 않는다.

이 Register들은 "POT 입력 X/Y 좌표" 같은 의미가 아니다.

ADC 내부 보정 모델의 parameter다.

---

## 29. ADC_G — Calibration Gain

Offset:

```text
0xAC
```

`G`는 전체 Conversion의 Gain Error Correction을 담는다.

Reference Manual은 Calibration Algorithm이 이 값을 결정하고 업로드한다고 정의한다.

개념적으로:

```text
Ideal slope
ADC code
  │
  │       /
  │      /
  │     /
  │    /
  └──────── Vin

Actual slope error
  │
  │      /
  │     /
  │    /
  │   /
  └──────── Vin
```

처럼 전체 scale의 기울기 오차를 보정하는 parameter다.

Offset과 구분:

```text
Offset error
→ 전체 특성이 좌우/상하로 밀림

Gain error
→ Full-scale 기울기가 달라짐
```

---

## 30. ADC_UG — User Gain

Offset:

```text
0xB0
```

사용자가 Final Calibration Gain을 추가 조정할 수 있는 Register다.

현재 코드에서는 사용하지 않는다.

Calibration-generated `G`와 User `UG`를 임의로 바꾸는 것은 ADC 전체 scale에 영향을 줄 수 있으므로,
실제 계측 근거 없이 변경하면 안 된다.

---

## 31. CLPx — ADC 내부 Calibration Value Group

Calibration은 다음 7개 주요 Calibration value를 생성한다.

```text
CLPS
CLP3
CLP2
CLP1
CLP0
CLPX
CLP9
```

Reference Manual의 field width:

```text
CLPS  [6:0]
CLP3  [9:0]
CLP2  [9:0]
CLP1  [8:0]
CLP0  [7:0]
CLPX  [6:0]
CLP9  [6:0]
```

`CLPX`, `CLP9`에는 별도의 compare/evaluation enable bit가 존재한다.

이 값들은 Calibration 종료 시:

```text
CAL 1 → 0
```

되는 시점에 자동 설정된다.

---

## 32. CLPx를 왜 Application이 임의로 바꾸면 안 되는가

Reference Manual은 Calibration 이후 사용자가 CLPx를 덮어쓰면 **Linearity Error Specification을 만족하지 못할 수 있다**고 경고한다.

즉 CLPx는 일반 Threshold나 Sensor Calibration value가 아니다.

```text
ADC 내부 capacitor / conversion path 특성
```

에 대응하는 Calibration parameter다.

현재 실습에서는:

```text
Debugger에서 값 관찰
```

까지만 권장한다.

---

## 33. CLPx_OFS — Capacitor Offset Correction Value

다음 Offset group도 존재한다.

```text
CLPS_OFS
CLP3_OFS
CLP2_OFS
CLP1_OFS
CLP0_OFS
CLPX_OFS
CLP9_OFS
```

Reference Manual은 이를 Calibration value와 관련된 **Capacitor Offset Correction** parameter로 정의한다.

이 역시 일반 Application에서 직접 조작하는 값이라기보다 ADC 내부 Self-calibration 구조의 일부다.

---

## 34. Calibration 완료 시 실제 상태 변화

현재:

```c
IP_ADC0->SC3 =
      CAL
    | AVGE
    | AVGS(32);
```

실행 후 Hardware 흐름을 개념적으로 정리하면:

```text
CPU
 │
 │ SC3.CAL=1
 │ AVGE=1
 │ AVGS=32
 ▼
ADC Calibration Hardware
 │
 ├─ Calibration sequence
 ├─ 32-sample averaging
 ├─ Offset calculation
 ├─ Gain calculation
 └─ CLPx calculation
 │
 ▼
Registers Updated
 │
 ├─ OFS
 ├─ G
 └─ CLPx
 │
 ▼
CAL = 0
COCO = 1
```

현재 코드가:

```c
while (COCO == 0)
{
}
```

로 Calibration 완료를 기다리는 이유가 이것이다.

---

## 35. Calibration에서 COCO와 AIEN도 재사용된다

Calibration 완료 시에도:

```text
SC1n.COCO = 1
```

이 된다.

또 `SC1n.AIEN=1`이면 Calibration 완료 Interrupt도 발생시킬 수 있다.

즉 COCO / AIEN은 일반 Sensor Conversion에만 쓰이는 신호가 아니다.

```text
ADC의 "result/completion event" 경로
```

를 Calibration도 재사용한다.

현재 코드는 AIEN=0이므로 Calibration 완료도 Polling한다.

---

## 36. Calibration 전 설정 순서 — 현재 코드에서 주목할 부분

Reference Manual 권장:

Calibration 전에 다음을 Application 요구에 맞게 설정한다.

```text
- ADC clock source/frequency
- voltage reference
- sample time
- high-speed/low-power 관련 설정
```

현재 코드 실제 순서:

```text
FIRCDIV / PCC 설정
       ↓
Calibration
       ↓
CFG1
CFG2
SC2
       ↓
일반 Conversion
```

즉 Calibration 전 명시적으로 설정되는 것은 Functional Clock path이고,
CFG1/CFG2/SC2는 Reset value를 사용한다.

---

## 37. 현재 코드가 동작하는 이유와 잠재적 유지보수 위험

현재 Calibration 시점의 Reset Default와 이후 일반 설정을 비교하면:

```text
CFG1.ADICLK
Calibration: reset 00
General:     00
→ 동일

CFG1.ADIV
Calibration: reset 00
General:     00
→ 동일

CFG2.SMPLTS
Calibration: reset 12
General:     12
→ 동일

SC2.ADTRG
Calibration: reset 0
General:     0
→ 동일

SC2.REFSEL
Calibration: reset 00
General:     00
→ 동일
```

`MODE`는 이후 12-bit로 바뀌지만 RM은 Resolution mode를 Calibration 중에는 무시한다고 정의한다.

따라서 **현재 구현이 동작하는 사실과 Calibration 원리가 충돌하지 않는다.**

하지만 향후 코드가 다음처럼 바뀐다면:

```text
ADIV 변경
SMPLTS 변경
REFSEL 변경
```

Calibration은 여전히 이전 Reset Default 조건에서 실행되고 실제 Conversion은 다른 조건에서 동작할 수 있다.

따라서 유지보수 관점에서는 다음 순서가 더 명시적이다.

```text
ADC 일반 Clock / Reference / Sample configuration
       ↓
Calibration
       ↓
Normal operation state
```

이 문서는 현재 동작 코드를 자동 수정하지 않고 **설계 개선 포인트**로 기록한다.

---

## 38. Calibration을 매번 해야 하는가

RM은 Reset 후 정확도 specification을 만족하려면:

```text
Self Calibration 실행
또는
유효 Calibration value를 Register에 복원
```

할 것을 요구한다.

Calibration은 시간이 걸릴 수 있으므로, 초기 Calibration 결과를 Flash에 저장하고 이후 부팅에서 복원하여 latency를 줄이는 방법도 설명한다.

단 현재 학습에서는:

```text
Boot 시 Calibration 직접 실행
```

이 가장 단순하고 검증하기 쉽다.

---

## 39. Calibration Register Debugger 관찰 추천

Calibration 전/후를 비교하면 유용한 Register:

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

절차:

```text
1. Calibration 시작 전 Breakpoint
2. 위 Register 기록
3. CAL=1 Write
4. 완료 Polling
5. CAL=0 / COCO=1 확인
6. OFS / G / CLPx 다시 기록
```

주의:

- 값을 **관찰만** 한다.
- 임의 수정하지 않는다.
- 실제 값은 Silicon/조건에 따라 달라질 수 있으므로 특정 숫자를 정상값으로 외우지 않는다.

---

## 40. SC2 / SC3를 현재 코드 기준으로 한 줄 요약

현재 일반 POT Conversion:

```text
SC2
ADACT = Hardware status
ADTRG = 0  Software Trigger
ACFE  = 0  Compare OFF
ACFGT = 0
ACREN = 0
DMAEN = 0  DMA OFF
REFSEL= 00 Primary VREFH/VREFL

SC3
CAL  = 0
ADCO = 0  One-shot
AVGE = 0  Hardware Average OFF
AVGS = 00 (AVGE=0이므로 일반 변환에 영향 없음)
```

Startup Calibration 중:

```text
SC3
CAL  = 1
ADCO = 0
AVGE = 1
AVGS = 11 → 32 samples
```

---

## 41. 기능 조합을 분리해서 이해하기

ADC를 사용할 때 다음 네 축을 따로 봐야 한다.

```text
1. Trigger
2. Conversion repetition
3. Completion handling
4. Result movement
```

SC2/SC3 관점에서 예를 들면:

#### 현재

```text
Trigger      = SC2.ADTRG=0 → Software
Repeat       = SC3.ADCO=0  → One-shot
Completion   = SC1.COCO Polling
Transfer     = CPU reads RA
```

#### 예시 A

```text
Software Trigger
Continuous
Interrupt
CPU Read
```

#### 예시 B

```text
Hardware Trigger
One-shot per trigger
DMA
SRAM buffer
```

SC2/SC3 하나의 bit만 보고 전체 ADC 방식을 "Polling 방식", "DMA 방식"이라고 부르면 구조를 놓치기 쉽다.

이 네 축은 Trigger/Interrupt/DMA 확장 문서에서 확장한다.

---

## 42. Failure Injection / 문제 분석

### 42.1 `ADTRG=1`로 바꾸고 현재 SC1A Write 코드 그대로 사용

현재는 Hardware Trigger mode가 되므로:

```text
SC1A Write만으로 기존과 같은 Software conversion 시작을 기대하면 안 됨
```

Hardware Trigger source가 별도로 필요하다.

증상:

```text
COCO가 안 올라옴
→ Polling 무한 대기
```

가능.

---

### 42.2 `ACFE=1` + 조건 False + 기존 COCO Polling

```text
Conversion 완료
Compare False
COCO=0
RA update 없음
```

현재 while문은 빠져나오지 못할 수 있다.

Compare 실험 시 Timeout 또는 Interrupt 기반 조건 모니터링 구조가 더 적절하다.

---

### 42.3 `DMAEN=1`만 켠다

이것만으로 SRAM에 데이터가 자동 저장되는 것은 아니다.

추가 필요:

```text
DMAMUX route
eDMA Channel enable
TCD source/destination
transfer size
iteration count
```

즉:

```text
SC2.DMAEN
= ADC가 DMA Request를 낼 수 있게 하는 ADC 쪽 출구

DMAMUX/eDMA
= 그 Request를 받아 실제 Data를 옮기는 쪽
```

이다.

---

### 42.4 `ADCO=1`

Trigger 이후 Conversion이 계속 반복된다.

현재 함수가 단일 Conversion을 가정하고:

```text
COCO wait
RA read
return
```

하는 구조와 동작 관계를 다시 생각해야 한다.

Continuous를 사용하면서 다른 Channel로 바꾸려면 진행 중 Conversion / SC1A write abort semantics도 다시 고려해야 한다.

---

### 42.5 `AVGE=1`, `AVGS=11`

COCO가 32번의 개별 Conversion마다 뜨는 것이 아니다.

32개 평균이 끝난 뒤 Average Result에 대해 Set된다.

따라서 응답 latency가 증가한다.

---

### 42.6 Calibration 중 ADC Register Write

Calibration Abort / Invalid calibration result 가능.

CAL sequence가 시작된 후에는 완료까지 ADC Register를 건드리지 않는 것이 원칙이다.

---

## 43. Debugger 확인표

| 확인 시점 | ADACT | CAL | COCO | 예상 의미 |
|---|---:|---:|---:|---|
| ADC Idle | 0 | 0 | 보통 0 | 대기 |
| 일반 Conversion 진행 | 1 | 0 | 0 | Sample/SAR 진행 |
| 일반 완료, RA read 전 | 0 | 0 | 1 | Result 준비 |
| HW Average 진행 | 1 | 0 | 0 | Average set 진행 |
| Calibration 진행 | 진행 상태 관찰 | 1 | 0 | Calibration 중 |
| Calibration 완료 | 0 계열 | 0 | 1 | Calibration result 준비 |

정확한 순간 상태는 Debug halt timing에 따라 달라질 수 있으므로,
"항상 이 값"이라기보다 상태 전이 확인용으로 사용한다.

---

## 44. 이 문서에서 반드시 구분할 세 종류의 “평균/보정”

### Calibration Average

```text
SC3.CAL=1
AVGE=1
AVGS=32
```

목적:

```text
ADC 내부 Calibration parameter 생성
```

### Application Hardware Average

```text
CAL=0
AVGE=1
AVGS=4/8/16/32
```

목적:

```text
여러 ADC Conversion을 내부에서 평균하여
하나의 Sensor Result 생성
```

### Software Moving Average

```text
CAL=0
AVGE=0
ADC Raw 여러 개를 SRAM에 보관
CPU가 최근 N개 평균
```

목적:

```text
Application-level digital filtering
```

서로 완전히 다른 사용 목적이다.

---

## 45. 현재 코드에서 추가로 Watch할 가치가 있는 Register

기본 변환 Register 문서:

```text
SC1A
CFG1
CFG2
RA
```

제어·보정 Register 문서 추가:

```text
SC2
 ├─ ADACT
 ├─ ADTRG
 ├─ ACFE
 ├─ ACFGT
 ├─ ACREN
 ├─ DMAEN
 └─ REFSEL

SC3
 ├─ CAL
 ├─ ADCO
 ├─ AVGE
 └─ AVGS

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

현재 Compare OFF이므로 `CV1/CV2` 값은 동작 결과에는 영향을 주지 않는다.

---

## 46. 제어·보정 Register 문서 확인 문제

1. `ADACT=1`은 CPU가 Set한 Control bit인가, Hardware Status인가?
2. `ADTRG=0`에서 실제 Software Trigger가 되는 Register write는 무엇인가?
3. `ADTRG=1`이면 현재 `SC1A.ADCH=12` write만으로 동일한 방식의 변환이 시작되는가?
4. Calibration을 시작할 때 `ADTRG`가 왜 0이어야 하는가?
5. `ACFE=0`일 때 `ACFGT/ACREN` 값은 실제 결과에 영향을 주는가?
6. `ACREN=0, ACFGT=1`이면 어떤 Compare 조건인가?
7. `CV1=1000`, `CV2=3000`, `ACREN=1`, `ACFGT=1`이면 어떤 Raw 범위가 Compare True인가?
8. Compare 조건 False일 때 RA와 COCO는 어떻게 되는가?
9. 기존 COCO Polling에서 Compare를 잘못 켜면 왜 무한 대기가 가능할까?
10. `DMAEN=1`만 설정하면 ADC 값이 자동으로 `adc_buffer[]`에 들어가는가?
11. ADC DMA Request는 어떤 ADC event에 연결되는가?
12. `REFSEL=00`은 어떤 reference pair를 사용한다는 의미인가?
13. `ADCO=1`은 Trigger source를 Hardware로 바꾸는 bit인가?
14. `AVGE=1`, `AVGS=10`이면 몇 개의 Conversion을 평균하는가?
15. Hardware Average 중 COCO는 개별 Conversion마다 Set되는가?
16. Calibration에서 32-sample average를 사용하는 이유는 일반 Sensor moving average와 같은가?
17. Calibration 완료 후 자동으로 생성되는 대표 Register 세 그룹은?
18. OFS와 G는 각각 어떤 종류의 ADC error를 보정하는가?
19. CLPx는 일반 Application threshold value인가?
20. 현재 코드에서 Calibration 이전 명시 설정과 이후 일반 설정의 차이를 어떻게 평가해야 하는가?

---

## 47. 추천 실험 — 아직 코드는 변경하지 않고 Register만 관찰

현재 동작 코드를 그대로 사용한다.

### 실험 A — Calibration 전/후 Register

기록:

```text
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

Calibration 전/후 비교.

### 실험 B — 일반 Conversion ADACT

Breakpoint를:

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH(channel);
```

직후와 Polling 종료 직전에 배치하고:

```text
ADACT
COCO
```

변화를 관찰.

### 실험 C — SC2 / SC3 최종 상태

일반 Loop 진입 후:

```text
ADTRG=0
ACFE=0
DMAEN=0
REFSEL=0
ADCO=0
AVGE=0
CAL=0
```

을 Register View에서 확인.

실제 Compare / Continuous / Hardware Average 변형은 문서 후속 Trigger/Filtering 실험으로 미룬다.

---

## 48. 출처 추적

| 내용 | 기준 자료 |
|---|---|
| 현재 ADC/PWM 코드 | [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c) |
| `ADC_SC2` Field | S32K144 RM §35.4.6 |
| `ADC_SC3` Field | S32K144 RM §35.4.7 |
| `ADC_CV1/CV2` | S32K144 RM §35.4.5 |
| Automatic Compare 6 modes | S32K144 RM §35.5.5, Table 35-4 |
| Hardware Average | S32K144 RM §35.5.4.6 |
| Calibration | S32K144 RM §35.5.6 |
| User Offset | S32K144 RM §35.5.7 |
| Reference Selection | S32K144 RM §35.3.3, §35.5.2 |
| Hardware Trigger basic behavior | S32K144 RM §35.5.3 |
| ADC DMA support | S32K144 RM §35.1.2, SC2[DMAEN] |
| Calibration Registers | S32K144 RM §35.4.8~§35.4.28 |

---

## 관련 문서

- [ADC Core Conversion Registers](adc-core-conversion-registers.md)
- [ADC Hardware Fundamentals](../adc/adc-hardware-fundamentals.md)
- [ADC Trigger, Polling and Interrupt](../adc/adc-trigger-polling-and-interrupt.md)
- [ADC DMAMUX and eDMA Pipeline](../adc/adc-dmamux-edma-pipeline.md)
- [ADC/PWM Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
- [ADC Document Index](../../../references/s32k144-adc-document-index.md)
