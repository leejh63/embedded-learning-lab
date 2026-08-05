---
title: S32K144 GPIO Pin Control and Register Architecture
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
  code_tested: true
  register_checked: false
  hardware_tested: true
  measured: false
  fault_tested: false
last_verified: 2026-08-05
---

# S32K144 GPIO Pin Control and Register Architecture

S32K144EVB-Q100의 SW2·SW3와 RGB LED 회로를 기준으로 `PCC`, `PORT`, `GPIO`
레지스터가 실제 핀 전압과 코드 동작으로 연결되는 과정을 정리한다.

> **검증 상태**
>
> - SW2 입력과 Blue LED 제어, SW3 Rising Edge와 Red LED 토글은 구현 상태를 기준으로 정리했다.
> - 실제 Register View 기록과 계측기 측정값은 아직 없다.
> - 초기 원문은 2016년 Draft Reference Manual을 사용했다. 현재 공식 문서는
>   S32K1xx MCU Family Reference Manual Rev. 14.2이므로, 관련 Field와 설명을
>   최신 문서와 항목별로 다시 대조하기 전까지 `document_checked: false`를 유지한다.

## 관련 문서

- [GPIO 입력·출력 Polling 실습](../../../labs/s32k144/gpio-input-output-polling.md)
- [GPIO Polling 및 Rising Edge 예제](../../../examples/s32k144/gpio-polling-edge-toggle/)
- [GPIO 기준 자료 목록](../../../references/s32k144-gpio-document-index.md)
## 학습 목적

이번 실습의 목적은 단순히 버튼으로 LED를 켜는 것이 아니다. 다음 계층을 하나의 흐름으로 연결하는 것이 목적이다.

```text
보드 회로
  → MCU Pad의 실제 전압
  → PORT 모듈의 Pin Multiplexing 및 전기적 옵션
  → GPIO 모듈의 방향·입력·출력 레지스터
  → CPU의 Polling 코드
  → 소프트웨어 Rising Edge 검출
  → GPIO 출력 래치 토글
  → 실제 RGB LED 전류와 발광
```

실습 완료 후 다음 질문에 답할 수 있어야 한다.

1. `PORT`와 `GPIO`는 왜 별도 모듈인가?
2. `PCC` Clock Gate를 켜지 않으면 무엇이 동작하지 않는가?
3. `PCR[MUX]`와 `PDDR`는 각각 무엇을 결정하는가?
4. `PDIR`와 `PDOR`는 왜 별도 레지스터인가?
5. `PSOR`, `PCOR`, `PTOR`는 `PDOR`와 어떤 관계인가?
6. Blue/Red LED는 왜 출력 `0`에서 켜지는가?
7. SW3를 계속 누르고 있어도 Red LED가 한 번만 토글되는 이유는 무엇인가?
8. 소프트웨어 Rising Edge 검출과 PORT 하드웨어 Edge Interrupt는 무엇이 다른가?
9. `PFE` Passive Filter와 PORT Digital Filter는 무엇이 다른가?
10. 버튼 바운싱이 발생하면 현재 코드가 왜 여러 번 토글될 수 있는가?

---

## 대상 환경

| 항목 | 기록 |
|---|---|
| MCU | S32K144 |
| 보드 | S32K144EVB-Q100 |
| 보드 회로도 | S32K144EVB Evaluation Board Schematics Rev. C1 |
| 도면 내부 날짜 | 2021-10-28 |
| NXP 공개 등록일 | 2021-11-25 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| Compiler | 추가 확인 필요 |
| Debug Interface | 추가 확인 필요 |
| 전원 공급 조건 | 추가 확인 필요 |
| 측정 장비 | 현재 없음 |

### 현재 개발 환경이 코드에 미치는 영향

Cookbook은 S32 Design Studio v3.3과 당시의 S32K144 예제 헤더 구조를 기준으로 작성되었다. 현재 실습 환경은 **S32 Design Studio 3.6.6**과 **S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06**이므로, 예제의 개념은 같아도 헤더 파일과 Register Instance 이름이 다를 수 있다.

Cookbook 예:

```c
PCC->PCCn[PCC_PORTC_INDEX]
PTC->PDDR
PORTC->PCR[12]
```

현재 프로젝트:

```c
IP_PCC->PCCn[PCC_PORTC_INDEX]
IP_PTC->PDDR
IP_PORTC->PCR[12]
```

현재 코드에서 `IP_`가 붙은 이름은 이 프로젝트에 포함된 RTD Header가 제공하는 Peripheral Register Block Symbol이다. 따라서 이번 실습은 AUTOSAR Driver API를 호출하는 방식이 아니라, **RTD가 제공한 MCU Register Definition Header를 이용해 Register에 직접 접근하는 방식**이다.

표시된 `AUTOSAR R21-11`은 RTD Package가 따르는 AUTOSAR Release 기준을 나타내며, `3.0.0`은 표시된 RTD Version이다. `QLP06`은 설치 화면에 표시된 Package/Build Label로 기록하되, 제공된 자료만으로 그 약어의 정확한 확장 의미는 단정하지 않는다.

---

## 기준 자료와 문서 제한

### 기준 자료

1. NXP, **S32K1xx Series Cookbook**, AN5413 Rev. 5, 12/2020
   - Section 2.1 Hello World
   - Section 2.6 ADC 예제의 RGB LED 핀 정의
2. NXP, **S32K144EVB-Q100 Schematic**, Rev. C1, Sheet 6
   - USER BUTTONS
   - RGB LED
3. NXP, **S32K1xx MCU Family Reference Manual**, Rev. 14.2, 2026-02-10
   - Signal Multiplexing and Pin Assignment
   - PORT
   - PCC
   - GPIO
4. NXP, **S32K1xx MCU Family Data Sheet**, Rev. 15, 2026-03-05
   - Section 5: Voltage and current operating requirements
   - Section 6: I/O parameters

### 자료별 사용 우선순위

이번 문서에서는 자료의 역할을 다음처럼 구분한다.

1. **회로 연결**: S32K144EVB-Q100 Schematic
2. **실습 원형과 코드 흐름**: S32K1xx Cookbook
3. **Register 구조와 동작 원리**: S32K1xx MCU Family Reference Manual Rev. 14.2
4. **전압·전류·입력 임계값 등 전기적 수치**: 최신 S32K1xx Data Sheet
5. **현재 코드의 Symbol과 Header 구조**: 사용 중인 RTD 3.0.0 Header

초기 원문은 프로젝트에 포함된 **2016년 Draft Reference Manual**을 기준으로 작성되었다. GitHub 반영본의 기준 문서는 현재 NXP가 공개한 **Rev. 14.2**로 변경한다. 다만 이 개정본의 모든 관련 절과 현재 RTD Header를 아직 항목별로 재대조하지 않았으므로 `document_checked: false`를 유지한다. Register 설명과 현재 RTD Header가 충돌하면 S32K144 Part Number, 최신 Reference Manual, Errata 및 RTD Header를 함께 확인한다.

### 현재 확인된 GPIO 전기적 기준

실제 보드의 `VDD` 선택 상태는 아직 기록되지 않았으므로 3.3 V와 5.0 V 조건을 구분한다.

#### 3.3 V I/O 범위

| 항목 | Data Sheet 기준 |
|---|---:|
| I/O 전원 범위 | 2.7~4.0 V |
| 입력 High 최소값 `VIH` | `0.7 × VDD` |
| 입력 Low 최대값 `VIL` | `0.3 × VDD` |
| 입력 Hysteresis 최소값 | `0.06 × VDD` |
| 내부 Pull-up | 20~60 kΩ |
| 내부 Pull-down | 20~60 kΩ |

`VDD = 3.3 V`라면 다음과 같다.

```text
VIH(min) = 0.7 × 3.3 V = 2.31 V
VIL(max) = 0.3 × 3.3 V = 0.99 V
Vhys(min) = 0.06 × 3.3 V = 0.198 V
```

일반/High-drive 지원 Pad에서 `DSE=0`일 때 Data Sheet의 보장 조건은 대략 다음과 같다.

```text
Source capability: 3.5 mA 이상, VOH = VDD - 0.8 V 조건
Sink capability:   3.0 mA 이상, VOL = 0.8 V 조건
```

PTD0과 PTD15는 High-drive 설정을 지원하는 Pin 목록에 포함된다. `DSE=1`일 때 3.3 V 조건의 보장값은 Source 14 mA, Sink 12 mA 조건으로 제시되어 있다. 이것은 절대 최대 전류가 아니라 지정된 출력 전압을 만족하는 Drive Capability 조건이다.

#### 5.0 V I/O 범위

| 항목 | Data Sheet 기준 |
|---|---:|
| I/O 전원 범위 | 4.0~5.5 V |
| 입력 High 최소값 `VIH` | `0.65 × VDD` |
| 입력 Low 최대값 `VIL` | `0.35 × VDD` |
| 입력 Hysteresis 최소값 | `0.06 × VDD` |
| 내부 Pull-up | 20~50 kΩ |
| 내부 Pull-down | 20~50 kΩ |

`VDD = 5.0 V`라면 다음과 같다.

```text
VIH(min) = 0.65 × 5.0 V = 3.25 V
VIL(max) = 0.35 × 5.0 V = 1.75 V
Vhys(min) = 0.06 × 5.0 V = 0.30 V
```

`DSE=0`일 때 5 V 조건의 보장값은 Source/Sink 각각 5 mA 조건이며, High-drive Pin에서 `DSE=1`이면 Source/Sink 20 mA 조건이 제시된다.

#### 절대 최대값과 정상 동작값의 구분

Data Sheet의 Absolute Maximum Rating은 정상 설계 목표가 아니다.

```text
I/O Pin 연속 DC 전압 절대 범위: -0.8~5.8 V
Pin당 연속 주입 전류 절대 범위: -3~+3 mA
```

이 범위는 손상 한계와 관련된 Stress Rating이다. 정상 회로는 반드시 Operating Requirement와 I/O DC Specification 안에서 설계해야 한다.

> **주의:** Injection current는 GPIO가 LED나 부하를 정상적으로 Source/Sink하는 출력 전류와 같은 의미가 아니다. Clamp 구조로 유입되는 비정상 전류 한계로 구분해서 해석한다.

---
## 회로 분석

### SW2와 SW3 입력 회로

회로도 Sheet 6의 USER BUTTONS 회로는 다음 구조다.

#### SW2

```text
VDD
 |
 SW2
 |
 +------ BTN0 ------ PTC12
 |
 +------ C16 0.1 uF ------ GND
 |
 R44 10 kΩ
 |
GND
```

#### SW3

```text
VDD
 |
 SW3
 |
 +------ BTN1 ------ PTC13
 |
 +------ C28 0.1 uF ------ GND
 |
 R74 10 kΩ
 |
GND
```

두 버튼은 동일한 기본 구조를 사용한다.

| 버튼 상태 | Pad 전압 | 논리값 |
|---|---:|---:|
| 해제 | Pull-down에 의해 GND 부근 | 0 |
| 누름 | 스위치를 통해 VDD 부근 | 1 |

#### 외부 Pull-down 저항의 역할

버튼을 누르지 않았을 때 입력 핀을 아무 곳에도 연결하지 않으면 입력이 부유할 수 있다. 부유 입력은 주변 노이즈와 누설 전류에 따라 0 또는 1로 불안정하게 읽힐 수 있다.

`R44`, `R74`의 10 kΩ Pull-down은 해제 상태를 확실한 0으로 만든다.

버튼을 눌렀을 때 Pull-down에 흐르는 정상 전류는 다음 관계를 가진다.

```text
I = VDD / 10 kΩ
```

정확한 전류는 현재 VDD 전압을 측정한 뒤 계산한다.

#### 외부 커패시터의 역할

각 버튼 입력에는 0.1 uF 커패시터가 GND 방향으로 연결되어 있다.

Pull-down 저항과 커패시터의 명목 시정수는 다음과 같다.

```text
τ = R × C
  = 10 kΩ × 0.1 uF
  = 약 1 ms
```

이 회로는 입력의 빠른 변화를 완화하는 RC Low-pass 역할을 한다. 다만 다음 이유로 이것만으로 완전한 디바운싱을 보장한다고 단정해서는 안 된다.

- 실제 스위치 바운싱 지속시간은 버튼과 누르는 조건에 따라 달라진다.
- 상승과 하강 경로의 등가 저항이 완전히 같지 않다.
- MCU 입력 임계전압과 히스테리시스 특성에 따라 논리 전환 시점이 달라진다.
- 현재 코드의 `PFE` Passive Filter도 함께 영향을 준다.
- 실제 파형 확인 없이 “바운싱이 완전히 제거됐다”고 판단할 수 없다.

### RGB LED 출력 회로

회로도 Sheet 6의 RGB LED D11은 각 색상의 Anode가 VDD 쪽에 연결된 구조다. 각 Cathode는 220 Ω 저항을 통해 MCU 핀으로 연결된다.

```text
VDD
 |
LED 내부 Red 소자
 |
R97 220 Ω
 |
RGB_RED
 |
PTD15
```

```text
VDD
 |
LED 내부 Blue 소자
 |
R95 220 Ω
 |
RGB_BLUE
 |
PTD0
```

따라서 MCU가 전류를 공급하는 Source 방식이 아니라, Low 출력으로 전류를 GND 방향으로 흡수하는 Sink 방식이다.

| `PDOR` 출력 | 핀 전압 | LED 양단 전압 | LED |
|---:|---:|---:|---|
| 0 | Low | 형성됨 | ON |
| 1 | High | 매우 작음 | OFF |

이 때문에 Blue LED와 Red LED는 **Active-Low**다.

LED 전류의 근사 관계는 다음과 같다.

```text
I_LED ≈ (VDD - V_F) / 220 Ω
```

`V_F`는 LED 색상과 실제 부품에 따라 달라진다. MCU 핀의 허용 Sink 전류와 실제 LED 전류는 최신 Data Sheet를 통해 별도로 검증해야 한다.

### 하드웨어 손상 주의

SW2와 SW3 버튼은 누르면 입력 노드를 VDD에 연결한다.

따라서 PTC12 또는 PTC13을 실수로 GPIO 출력 Low로 설정한 상태에서 버튼을 누르면, MCU 출력 드라이버와 VDD가 직접 충돌할 수 있다. 버튼 경로에는 출력 보호를 위한 충분한 직렬 저항이 보이지 않으므로 다음을 지켜야 한다.

> **PTC12와 PTC13은 반드시 입력으로 설정된 것을 확인한 뒤 버튼을 누른다.**

---

## MCU 내부 구조: PORT와 GPIO의 차이

### PORT 모듈

`PORTC`, `PORTD`는 Pad의 연결 방식과 전기적 옵션을 담당한다.

주요 기능:

- Pin Multiplexing
- Internal Pull-up / Pull-down
- Drive Strength
- Passive Input Filter
- Pin Interrupt / DMA 조건
- Digital Filter 설정
- Pin 설정 Lock

대표 레지스터:

```text
PORTC->PCR[12]
PORTC->PCR[13]
PORTD->PCR[0]
PORTD->PCR[15]
```

### GPIO 모듈

`PTC`, `PTD`는 Pin이 GPIO 기능으로 선택된 뒤의 논리 입출력을 담당한다.

주요 기능:

- 입력 또는 출력 방향 선택
- 핀 논리 입력 읽기
- 출력 래치 값 저장
- 출력 bit Set / Clear / Toggle
- GPIO 입력 경로 Disable

대표 레지스터:

```text
PTC->PDIR
PTC->PDDR

PTD->PDOR
PTD->PSOR
PTD->PCOR
PTD->PTOR
PTD->PDDR
```

### 내부 흐름

#### SW2 기본 과제

```text
SW2
 → BTN0 회로
 → PTC12 Pad
 → PORTC_PCR12의 MUX/PFE
 → 입력 동기화 회로
 → GPIOC_PDIR[12]
 → CPU Polling
 → GPIOD_PCOR/PSOR
 → GPIOD_PDOR[0]
 → PTD0 출력 드라이버
 → Blue LED
```

#### SW3 변형 과제

```text
SW3
 → BTN1 회로
 → PTC13 Pad
 → PORTC_PCR13의 MUX/PFE
 → GPIOC_PDIR[13]
 → sw3_prev / sw3_now 비교
 → Rising Edge 검출
 → GPIOD_PTOR[15]
 → GPIOD_PDOR[15] 반전
 → PTD15 출력 드라이버
 → Red LED
```

---

## PCC 레지스터 심화

### 사용 코드

```c
IP_PCC->PCCn[PCC_PORTC_INDEX] |= PCC_PCCn_CGC_MASK;
IP_PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;
```

### PCC의 역할

PCC(Peripheral Clock Controller)는 주변장치별 Clock Gate와, 지원되는 주변장치의 Functional Clock Source 및 Divider를 관리한다.

현재 실습에서 사용하는 `PCC_PORTC`, `PCC_PORTD`는 PORT 모듈의 Clock을 켜기 위해 사용한다.

초기 원문이 사용한 2016년 Draft Reference Manual의 PCC Memory Map 기준:

| PCC Register | Offset | Reset 값 |
|---|---:|---:|
| `PCC_PORTC` | `0x12C` | `0x80000000` |
| `PCC_PORTD` | `0x130` | `0x80000000` |

Reset 값 `0x80000000`은 일반적으로 다음 상태를 뜻한다.

- `PR = 1`: 해당 주변장치가 MCU에 존재
- `CGC = 0`: Clock Gate 비활성
- `INUSE = 0`: 사용 상태가 아님

`CGC = 1`로 설정하면 값은 일반적으로 `0xC0000000` 형태가 된다.

### 주요 Field

| Bit | Field | 접근 | 역할 |
|---:|---|---|---|
| 31 | `PR` | Read Only | 주변장치 존재 여부 |
| 30 | `CGC` | Read/Write | 주변장치 Clock Gate |
| 29 | `INUSE` | Read Only | 주변장치 사용 상태 |

#### `PR`

```text
0: Peripheral이 이 MCU에 존재하지 않음
1: Peripheral이 존재함
```

#### `CGC`

```text
0: Clock Disabled
1: Clock Enabled
```

#### `INUSE`

```text
0: Peripheral 미사용
1: Peripheral 사용 중
```

`INUSE = 1`인 상태에서는 일부 Clock 설정 변경이 제한될 수 있다.

### PORT Clock이 필요한 이유

Reference Manual은 입력 Pin Synchronizer가 PORT 모듈과 공유된다고 설명한다.

PORT 모듈이 비활성화되면 다음 문제가 생긴다.

- `PORTx_PCRn`을 정상적으로 설정할 수 없음
- GPIO 입력 Synchronizer가 동작하지 않음
- `PDIR` 값이 갱신되지 않을 수 있음
- PORT Interrupt 및 Digital Filter를 사용할 수 없음

#### 중요한 세부사항

GPIO의 `PDDR`, `PDOR`, `PSOR`, `PCOR`, `PTOR` 자체는 PORT Clock이 꺼져도 내부 레지스터 값이 갱신될 수 있다고 Manual에 설명되어 있다.

하지만 실제 출력 핀을 GPIO로 사용하려면 `PCR[MUX] = GPIO` 설정이 필요하다. 입력은 PORT Synchronizer도 필요하다. 따라서 실제 초기화에서는 PORT Clock을 먼저 활성화하는 것이 맞다.

---

## PORT_PCRn 레지스터 심화

### 사용 코드

```c
IP_PORTC->PCR[SW2_PIN] = 0x00000110u;
IP_PORTC->PCR[SW3_PIN] = 0x00000110u;

IP_PORTD->PCR[BLUE_LED_PIN] = 0x00000100u;
IP_PORTD->PCR[RED_LED_PIN]  = 0x00000100u;
```

### 주요 Bit Field

| Bit | Field | 기능 |
|---:|---|---|
| 24 | `ISF` | Interrupt Status Flag, W1C |
| 19:16 | `IRQC` | Interrupt / DMA 조건 |
| 15 | `LK` | PCR 하위 설정 Lock |
| 10:8 | `MUX` | Pin 기능 선택 |
| 6 | `DSE` | Output Drive Strength |
| 4 | `PFE` | Passive Input Filter |
| 1 | `PE` | Internal Pull Enable |
| 0 | `PS` | Pull-up / Pull-down 선택 |

### `0x00000110` 해석

```text
0x00000110
= 0x00000100 + 0x00000010
```

| Field | 값 | 의미 |
|---|---:|---|
| `MUX[10:8]` | `001` | Alternative 1, GPIO |
| `PFE[4]` | `1` | Passive Input Filter 활성 |
| `DSE[6]` | `0` | Low Drive Strength |
| `PE[1]` | `0` | 내부 Pull 비활성 |
| `PS[0]` | `0` | PE=0이므로 실질적 영향 없음 |
| `IRQC[19:16]` | `0000` | Interrupt/DMA 비활성 |
| `LK[15]` | `0` | 설정 Lock 안 함 |

PTC12와 PTC13은 입력으로 사용하므로 `PFE = 1`을 사용한다.

### `0x00000100` 해석

| Field | 값 | 의미 |
|---|---:|---|
| `MUX[10:8]` | `001` | GPIO |
| `PFE[4]` | `0` | Passive Filter 비활성 |
| `DSE[6]` | `0` | Low Drive Strength |
| `PE[1]` | `0` | 내부 Pull 비활성 |
| `IRQC[19:16]` | `0000` | Interrupt/DMA 비활성 |
| `LK[15]` | `0` | Lock 안 함 |

PTD0와 PTD15는 출력이므로 입력 필터를 사용하지 않는다.

### `MUX`

```text
000: Alternative 0, Disabled 또는 Analog
001: Alternative 1, GPIO
010~111: Pin별 Peripheral 기능
```

PTC13의 경우 MCU Pin 자체는 GPIO 외에도 FTM 및 LPUART 기능을 지원할 수 있다. 하지만 `MUX = 001`로 설정했으므로 현재는 GPIO로 연결된다.

#### 잘못 설정했을 때

- `MUX = 000`: Digital GPIO 경로가 비활성되어 `PDIR`가 0으로 읽힐 수 있음
- 다른 ALT 선택: PDDR/PDOR를 변경해도 핀이 GPIO 출력으로 움직이지 않음
- 지원하지 않는 MUX Slot: 예상하지 못한 기능 또는 비활성 상태가 될 수 있음

### `PFE` Passive Filter

```text
0: Passive Input Filter Disabled
1: Digital Input일 때 Passive Input Filter Enabled
```

이 필터는 Pad 근처의 짧은 노이즈 펄스를 완화하기 위한 기능이다.

> `PFE`는 완전한 버튼 디바운싱 기능이 아니다.

정확한 필터 특성은 Data Sheet 확인이 필요하다.

### `PE`와 `PS`

#### `PE`

```text
0: Internal Pull-up/Pull-down 비활성
1: Internal Pull 활성
```

#### `PS`

```text
PE=1인 경우:
0: Pull-down
1: Pull-up
```

현재 보드는 외부 10 kΩ Pull-down이 있으므로 내부 Pull은 사용하지 않는다.

내부 Pull-up을 잘못 켜면 외부 Pull-down과 분압을 형성할 수 있어 해제 상태 전압이 기대와 달라질 수 있다.

### `DSE`

```text
0: Low Drive Strength
1: High Drive Strength
```

이 설정은 Digital Output에서만 의미가 있다. High Drive가 항상 좋은 것은 아니다.

High Drive 사용 시 가능한 영향:

- 더 큰 부하 구동 가능성
- 빠른 Edge
- 더 큰 순간 전류
- EMI 증가
- Overshoot / Ringing 증가 가능성

현재 LED 구동은 보드의 저항을 통해 이루어지므로 기본 Low Drive를 사용한다. 실제 허용 전류는 Data Sheet로 확인한다.

### `IRQC`

현재 실습은 Polling이므로 `IRQC = 0000`이다.

`IRQC`로 가능한 기능:

| 값 | 기능 |
|---:|---|
| `0000` | Interrupt Status Flag 비활성 |
| `0001` | Rising Edge에서 DMA Request |
| `0010` | Falling Edge에서 DMA Request |
| `0011` | Either Edge에서 DMA Request |
| `1000` | Logic 0 Level Interrupt |
| `1001` | Rising Edge Interrupt |
| `1010` | Falling Edge Interrupt |
| `1011` | Either Edge Interrupt |
| `1100` | Logic 1 Level Interrupt |

현재 코드의 Rising Edge는 CPU가 `sw3_prev`와 `sw3_now`를 비교하는 **소프트웨어 검출**이다.

다음 단계에서 `IRQC = 1001`로 설정하면 PORT 하드웨어가 Rising Edge를 검출하여 Interrupt를 발생시키는 방식으로 바꿀 수 있다.

### `ISF`

`ISF`는 설정한 Edge 또는 Level 조건이 발생했음을 기록한다.

- `0`: 검출되지 않음
- `1`: 검출됨
- W1C: 1을 써서 Clear

Level Interrupt에서는 입력이 계속 Assert 상태면 Clear 직후 다시 Set될 수 있다.

### `LK`

```text
0: PCR[15:0] 수정 가능
1: PCR[15:0]을 다음 Reset까지 Lock
```

초기화 후 실수로 Pin MUX나 Pull 설정이 바뀌는 것을 막을 수 있다. 한 번 Lock하면 System Reset 전까지 해제할 수 없으므로 학습 단계에서는 사용하지 않는다.

### Whole Register 대입의 장단점

```c
IP_PORTC->PCR[SW2_PIN] = 0x00000110u;
```

장점:

- 최종 설정값이 명확함
- 이전 설정을 제거하고 동일한 상태를 재현함

단점:

- 기존 Interrupt 설정, Pull 설정, Lock 설정 등을 모두 덮어씀
- 코드만 보고 각 Bit의 의미를 파악하기 어려움
- Device/Version 변경 시 Magic Number 유지보수가 어려움

학습 후에는 다음처럼 Field Macro 기반 표현을 검토한다.

```c
IP_PORTC->PCR[SW2_PIN] =
    PORT_PCR_MUX(1u) |
    PORT_PCR_PFE_MASK;
```

실제 Macro 이름은 현재 RTD Header에서 확인한다.

---

## GPIO 레지스터 전체 구조

초기 원문 기준 GPIO Port Register Offset:

| Offset | Register | 접근 | Reset |
|---:|---|---|---:|
| `0x00` | `PDOR` | R/W | `0x00000000` |
| `0x04` | `PSOR` | Write Only, Read Zero | `0x00000000` |
| `0x08` | `PCOR` | Write Only, Read Zero | `0x00000000` |
| `0x0C` | `PTOR` | Write Only, Read Zero | `0x00000000` |
| `0x10` | `PDIR` | Read Only | `0x00000000` |
| `0x14` | `PDDR` | R/W | `0x00000000` |
| `0x18` | `PIDR` | R/W | `0x00000000` |

---

## PDDR — Port Data Direction Register

### 사용 코드

```c
IP_PTC->PDDR &= ~(SW2_MASK | SW3_MASK);
IP_PTD->PDDR |= (BLUE_LED_MASK | RED_LED_MASK);
```

### 동작

각 Bit가 같은 번호의 Port Pin 방향을 결정한다.

```text
PDDR[n] = 0: GPIO Input
PDDR[n] = 1: GPIO Output
```

현재 설정:

| Pin | PDDR Bit | 값 | 방향 |
|---|---:|---:|---|
| PTC12 | 12 | 0 | Input |
| PTC13 | 13 | 0 | Input |
| PTD0 | 0 | 1 | Output |
| PTD15 | 15 | 1 | Output |

#### Mask 값

```text
SW2_MASK      = 1 << 12 = 0x00001000
SW3_MASK      = 1 << 13 = 0x00002000
BLUE_LED_MASK = 1 << 0  = 0x00000001
RED_LED_MASK  = 1 << 15 = 0x00008000
```

```text
SW2_MASK | SW3_MASK = 0x00003000
BLUE_LED_MASK | RED_LED_MASK = 0x00008001
```

### Reset 상태

PDDR Reset 값은 0이므로 기본적으로 입력이다. 하지만 Reset 상태에 의존하지 않고 명시적으로 방향을 설정하는 것이 좋다.

### 잘못 설정했을 때

- LED Pin을 입력으로 설정: `PDOR`는 바뀌어도 실제 핀을 구동하지 않음
- Button Pin을 출력으로 설정: 버튼 누름 시 VDD와 출력 Driver 충돌 가능
- MUX가 GPIO가 아닌 상태: PDDR 설정이 실제 핀 기능에 반영되지 않음

---

## PDIR — Port Data Input Register

### 사용 코드

```c
input_state = IP_PTC->PDIR;
```

### 동작

PDIR은 각 Pad의 Digital Logic 상태를 읽는 Read Only Register다.

```text
PDIR[n] = 0: Pin Logic Low
PDIR[n] = 1: Pin Logic High
```

현재 코드에서는 Port C 전체를 한 번 읽고 필요한 Bit만 Mask한다.

```c
if ((input_state & SW2_MASK) != 0u)
{
    /* SW2 High */
}
```

### PDIR가 0으로 읽힐 수 있는 조건

다음 조건에서는 실제 외부 전압이 High여도 0으로 읽힐 수 있다.

- Pin이 Digital 기능으로 설정되지 않음
- `PCR[MUX] = 000` Analog/Disabled
- 해당 Port Control Module이 비활성
- `PIDR[n] = 1`
- 구현되지 않은 Pin Bit
- Pin 자체가 실제로 Low

### PDIR와 PDOR의 차이

| Register | 의미 |
|---|---|
| `PDIR` | 외부 Pad에서 감지된 실제 Digital Input |
| `PDOR` | GPIO Output Driver가 출력해야 할 값이 저장된 Latch |

출력 Pin에서도 PDIR를 읽을 수 있는 경우가 있지만, PDOR와 PDIR는 동일한 목적의 레지스터가 아니다.

### 입력 비동기성

외부 버튼 신호는 CPU Clock과 무관한 시점에 변한다. Manual은 입력이 비동기로 Assert될 수 있다고 설명한다.

PORT 입력 경로에는 Synchronizer가 존재하며, Polling 코드가 읽는 값은 그 Digital 입력 경로를 통과한 값이다.

---

## PDOR — Port Data Output Register

### 기능

PDOR은 각 GPIO 출력 Pin에 전달할 논리값을 저장하는 출력 Latch다.

```text
PDOR[n] = 0: GPIO Output Low
PDOR[n] = 1: GPIO Output High
```

단, 실제 Pad가 이 값을 출력하려면 다음 조건이 필요하다.

```text
PCR[MUX] = GPIO
PDDR[n] = 1
```

### PDOR 값과 LED 상태

| Bit | `PDOR` | Pin | LED |
|---:|---:|---:|---|
| 0 | 0 | PTD0 Low | Blue ON |
| 0 | 1 | PTD0 High | Blue OFF |
| 15 | 0 | PTD15 Low | Red ON |
| 15 | 1 | PTD15 High | Red OFF |

### 초기화 순서가 중요한 이유

PDOR Reset 값은 0이다. Active-Low LED는 출력 Low에서 켜진다.

따라서 다음 순서로 초기화하면 순간 점등이 발생할 수 있다.

```text
1. PDDR을 Output으로 먼저 변경
2. PDOR는 Reset 값 0
3. LED 순간 ON
4. 이후 PSOR로 OFF
```

현재 코드는 다음 순서를 사용한다.

```text
1. PSOR로 PDOR Bit를 1로 Preload
2. PDDR을 Output으로 전환
3. MUX를 GPIO로 설정
```

이 방식은 초기 Glitch를 줄이는 데 유리하다.

---

## PSOR — Port Set Output Register

### 사용 코드

```c
IP_PTD->PSOR = BLUE_LED_MASK;
IP_PTD->PSOR = BLUE_LED_MASK | RED_LED_MASK;
```

### 동작

```text
PSOR[n]에 0 쓰기: PDOR[n] 변화 없음
PSOR[n]에 1 쓰기: PDOR[n] = 1
```

예:

```c
IP_PTD->PSOR = (1UL << 0);
```

결과:

```text
PDOR[0] = 1
PTD0 = High
Blue LED = OFF
```

### Write-only Read-zero

PSOR은 Write-only 성격이며 읽으면 0으로 보인다.

따라서 다음 코드는 권장하지 않는다.

```c
IP_PTD->PSOR |= BLUE_LED_MASK;
```

위 코드는 CPU 관점에서 다음 Read-Modify-Write가 될 수 있다.

```text
1. PSOR 읽기 → 0
2. 0 OR MASK
3. PSOR에 다시 쓰기
```

기능상 동작할 수 있지만 읽는 과정이 불필요하고 의도를 흐린다.

다음처럼 직접 대입한다.

```c
IP_PTD->PSOR = BLUE_LED_MASK;
```

---

## PCOR — Port Clear Output Register

### 사용 코드

```c
IP_PTD->PCOR = BLUE_LED_MASK;
```

### 동작

```text
PCOR[n]에 0 쓰기: PDOR[n] 변화 없음
PCOR[n]에 1 쓰기: PDOR[n] = 0
```

예:

```c
IP_PTD->PCOR = (1UL << 0);
```

결과:

```text
PDOR[0] = 0
PTD0 = Low
Blue LED = ON
```

---

## PTOR — Port Toggle Output Register

### 사용 코드

```c
IP_PTD->PTOR = RED_LED_MASK;
```

### 동작

```text
PTOR[n]에 0 쓰기: PDOR[n] 변화 없음
PTOR[n]에 1 쓰기: PDOR[n] = NOT PDOR[n]
```

Red LED 예:

```text
기존 PDOR[15] = 1 → PTOR[15] = 1 → PDOR[15] = 0 → LED ON
기존 PDOR[15] = 0 → PTOR[15] = 1 → PDOR[15] = 1 → LED OFF
```

### PTOR의 장점

다음 방식은 Read-Modify-Write가 필요하다.

```c
IP_PTD->PDOR ^= RED_LED_MASK;
```

반면 PTOR는 한 번의 Write로 특정 Bit를 반전한다.

```c
IP_PTD->PTOR = RED_LED_MASK;
```

장점:

- 코드 의도가 명확함
- 한 번의 Register Write
- 같은 Port의 다른 Output Bit를 보존
- ISR이나 다른 실행 흐름과의 Read-Modify-Write 충돌 가능성을 줄임

---

## PIDR — Port Input Disable Register

현재 코드에서는 직접 설정하지 않으며 Reset 값 0을 사용한다.

```text
PIDR[n] = 0:
    Digital Input 경로 사용 가능

PIDR[n] = 1:
    General-purpose Input 경로 Disable
    대응 PDIR[n]은 0으로 읽힘
```

용도:

- 사용하지 않는 Input Buffer 비활성
- 불필요한 입력 Switching과 소비전력 감소 가능
- Output 전용 Pin의 입력 감지 경로 차단

PTC12와 PTC13은 PDIR를 읽어야 하므로 `PIDR[12]`, `PIDR[13]`은 0이어야 한다.

---

## PSOR/PCOR/PTOR와 Atomic Bit 조작

### PDOR 직접 Read-Modify-Write

```c
IP_PTD->PDOR |= BLUE_LED_MASK;
```

CPU 동작:

```text
1. PDOR 전체 읽기
2. 특정 Bit 변경
3. PDOR 전체 쓰기
```

이 사이에 ISR 또는 다른 실행 흐름이 같은 PDOR를 변경하면 서로의 변경을 덮어쓸 수 있다.

### Set/Clear/Toggle Register 사용

```c
IP_PTD->PSOR = BLUE_LED_MASK;
IP_PTD->PCOR = BLUE_LED_MASK;
IP_PTD->PTOR = RED_LED_MASK;
```

선택한 Bit만 Hardware가 조작한다. 같은 Port의 다른 Bit에는 0을 쓰므로 변화가 없다.

현재 단일 Main Loop에서는 Race Condition이 발생하지 않지만, 향후 Interrupt 또는 RTOS 환경까지 고려하면 이러한 조작 Register 사용 습관이 유리하다.

---
## PFE와 Digital Filter의 차이

### 현재 사용 — PCR[PFE]

```c
IP_PORTC->PCR[SW2_PIN] = 0x00000110u;
IP_PORTC->PCR[SW3_PIN] = 0x00000110u;
```

`PFE = 1`은 Passive Input Filter를 켠다.

- Pin별 설정
- 짧은 노이즈 완화 목적
- 정확한 특성은 Data Sheet 확인 필요
- Filter Width를 Software로 직접 설정하지 않음

### 별도 기능 — PORT Digital Filter

PORT 모듈은 다음 Register로 Programmable Digital Filter를 제공한다.

| Register | 기능 |
|---|---|
| `PORT_DFER` | Pin별 Digital Filter Enable |
| `PORT_DFCR` | Filter Clock 선택 |
| `PORT_DFWR` | Filter Width 설정 |

Digital Filter의 특징:

- 같은 Port 내 Filter Clock과 Width를 공유
- Clock Source로 Bus Clock 또는 LPO 선택 가능
- 설정된 Clock Cycle 수 이하의 Glitch를 흡수
- Filter 변경 전 해당 Port Filter를 모두 Disable해야 함
- 최대 Filter 지연은 Synchronization 지연과 Width 설정의 영향을 받음

`PFE`와 Digital Filter를 동시에 사용할 수 있지만, 각각의 동작과 지연을 구분해서 측정해야 한다.

### 버튼 디바운싱과의 관계

현재 보드에는 이미 다음이 존재한다.

```text
외부 10 kΩ + 0.1 uF RC 회로
+ PCR[PFE] Passive Filter
```

따라서 스위치 바운싱이 상당히 완화될 수 있다. 그러나 현재 코드에는 명시적인 Software Debounce가 없다.

실제 확인 방법:

1. SW3를 20회 누른다.
2. Red LED 토글 횟수를 기록한다.
3. 기대 횟수와 실제 횟수를 비교한다.

---

## 초기화 순서 분석

현재 권장 순서:

```text
1. PORT Clock 활성화
2. Button Pin PDDR를 Input으로 설정
3. Button Pin PCR를 GPIO + Filter로 설정
4. LED PDOR를 High로 Preload
5. LED PDDR를 Output으로 설정
6. LED PCR를 GPIO로 설정
7. SW3 초기 상태 저장
8. Polling Loop 진입
```

### 왜 Clock을 먼저 켜는가?

PCR 접근과 입력 Synchronizer 동작에 필요하다.

### 왜 출력 래치를 먼저 설정하는가?

Active-Low LED의 Reset 출력 래치 값 0으로 인한 순간 점등을 줄인다.

### 왜 SW3 이전 상태를 초기화하는가?

부팅 순간 버튼 상태를 가짜 Edge로 오인하지 않기 위해서다.

---
## 학습 결과 확인 문제

1. `PCC_PORTC[CGC]`는 GPIOC 자체의 모든 Clock을 켜는가, PORTC Pin Control 모듈을 켜는가?
2. `PCR[MUX] = GPIO`인데 `PDDR = 0`이면 Pin은 어떻게 동작하는가?
3. `PDDR = 1`인데 `PCR[MUX]`가 UART라면 PDOR 변경이 실제 핀에 반영되는가?
4. PDOR Reset 값이 0인 것이 Active-Low LED 초기화에 어떤 영향을 주는가?
5. PSOR에 `0x00008001`을 쓰면 어떤 Bit가 어떻게 변하는가?
6. PCOR에 0을 쓰면 PDOR는 어떻게 되는가?
7. PTOR에 1을 쓴 Bit와 0을 쓴 Bit는 각각 어떻게 되는가?
8. PDIR가 실제 Pin 전압과 다를 수 있는 조건을 세 가지 이상 설명하라.
9. `PFE = 1`이 Software Debounce를 대체하지 못하는 이유는 무엇인가?
10. `IRQC = 1001`과 현재 `prev/now` 비교 방식의 차이를 설명하라.
11. SW3 Pin을 출력 Low로 설정한 상태에서 버튼을 누르면 왜 위험한가?
12. `PDOR ^= MASK`보다 `PTOR = MASK`가 동시성 관점에서 유리한 이유는 무엇인가?
13. 버튼 회로의 10 kΩ과 0.1 uF가 만드는 명목 시정수는 얼마인가?
14. Red와 Blue LED를 동시에 켜면 왜 혼합색으로 보이는가?
15. Polling Loop에 긴 Blocking 작업을 추가하면 버튼 인식에 어떤 문제가 생기는가?

---
## 최종 요약

이번 실습에서 확인한 핵심 흐름은 다음과 같다.

```text
PCC:
PORT 모듈 Clock 활성화

PORT_PCR:
Pin을 GPIO로 연결하고 입력 Filter 및 전기적 옵션 설정

PDDR:
GPIO 방향 결정

PDIR:
실제 Digital 입력 상태 읽기

PDOR:
출력 Latch 저장

PSOR:
선택 Bit를 1로 Set

PCOR:
선택 Bit를 0으로 Clear

PTOR:
선택 Bit를 반전
```

Blue LED는 SW2의 현재 Level에 따라 계속 갱신한다.

Red LED는 SW3의 현재 상태만 보는 것이 아니라 이전 상태와 비교하여 `0 → 1` Rising Edge를 검출하고, 그 순간 `PTOR[15]`를 한 번만 실행한다.

현재 단계에서 Edge 검출은 완료했지만 Software Debounce는 적용하지 않았다. 보드의 외부 RC 회로와 MCU의 Passive Filter가 바운싱을 일부 완화할 수 있으나, 측정 장비가 없는 현재 단계에서는 실제 파형을 확정하지 않는다. 우선 반복 버튼 입력에 대한 기능 결과를 기록하고, 추후 장비 확보 시 파형 기반 검증을 추가한다.
## 저장소 적용 메모

이 문서는 개념과 레지스터 분석만 담당한다. 보드별 실행 절차, 예상 Register 값,
디버거 확인 순서 및 결과 기록은 관련 실습 문서에서 관리한다. 전체 `main.c`는
예제 디렉터리에 두어 동일 코드가 여러 문서에 중복되지 않도록 한다.
