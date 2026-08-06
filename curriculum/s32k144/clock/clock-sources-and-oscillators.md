---
title: S32K144 Clock Sources, Oscillators, and External Crystal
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
last_verified: 2026-08-06
---
# S32K144 Clock Sources, Oscillators, and External Crystal

S32K144의 Clock 기초, FIRC·SIRC·SOSC·SPLL의 역할, EVB의 Y3 8 MHz
Crystal 회로, PTB6·PTB7 Pin Multiplexing, Crystal 발진 원리와 `SOSCCFG`
설정을 정리한다.

> **검증 상태**
>
> - 초기 원문에는 현재 공개 기준으로 사용하기 부적절한 구 Draft 문서 참조가
>   포함되어 있다. 공개 저장소에서는 최신 공식 Reference Manual과 사용 중인
>   RTD Header를 Field별로 재대조하기 전까지 `document_checked: false`를 유지한다.
> - FIRC와 SOSC의 Transistor 수준 내부 회로는 공개 자료로 확인되지 않았으므로
>   일반적인 발진 원리와 확인된 Register 동작을 구분한다.

## 관련 문서

- [SPLL, Clock Tree와 Clock Domain](spll-clock-tree-and-clock-domains.md)
- [Clock·LPIT Polling 실습](../../../labs/s32k144/clock-lpit-polling-rgb-mode.md)
- [Clock·LPIT 기준 자료](../../../references/s32k144-clock-lpit-document-index.md)
- [GPIO Pin Control과 Register 구조](../gpio/gpio-registers-and-pin-control.md)

## Clock의 기초 개념

### Clock이란

Digital 회로는 Clock Edge를 기준으로 상태를 갱신한다.

```text
Clock Edge 1 → Register가 새 값 저장
Clock Edge 2 → Counter 감소
Clock Edge 3 → State Machine 다음 상태
```

주파수와 주기의 관계:

\[
T = \frac{1}{f}
\]

예:

| 주파수 | 1 Clock 주기 |
|---:|---:|
| 8 MHz | 125 ns |
| 40 MHz | 25 ns |
| 80 MHz | 12.5 ns |
| 160 MHz | 6.25 ns |
| 320 MHz | 3.125 ns |

40 MHz LPIT Clock에서는 1 Count가 25 ns다.

### Clock Source, Clock Signal, Clock Domain

- **Clock Source**: 반복 신호를 최초로 생성하는 원천
- **Clock Signal**: 실제 회로로 전달되는 반복 파형
- **Clock Domain**: 같은 Clock을 기준으로 상태를 갱신하는 회로 집단

예:

```text
FIRC           → Clock Source
FIRC_CLK       → Clock Signal
CPU가 FIRC 기반 Clock을 사용 → 하나의 Clock Domain
```

### Divider

Divider는 Clock 주파수를 낮춘다.

```text
160 MHz /2 = 80 MHz
160 MHz /4 = 40 MHz
80 MHz /3  = 26.67 MHz
```

이는 새로운 발진기를 만드는 것이 아니라 입력 Edge를 일정 규칙으로 나눠 출력하는 Digital 회로다.

### Multiplier

Multiplier는 PLL에서 기준 Clock보다 높은 주파수를 만들기 위한 배율 설정이다. 단순히 Pulse를 복사하는 것이 아니라 PLL 내부 VCO가 별도의 고속 Clock을 만들고 Feedback으로 속도를 맞춘다.

### Selector 또는 MUX

여러 Clock 후보 중 하나를 선택한다.

```text
SOSC ─┐
SIRC ─┤
FIRC ─┼─ Clock MUX → 선택된 Clock
SPLL ─┘
```

### Clock Gate

Clock 경로를 열거나 닫는다.

```text
Clock Source → [Gate] → Peripheral
                    ↑
                  Enable
```

- Gate Open: Clock 전달
- Gate Closed: Clock 차단

Gate는 주파수를 바꾸는 기능이 아니다. 이미 존재하는 Clock의 전달 여부를 제어한다.

---

## S32K144 Clock Source

S32K144에는 하나의 Clock Source만 있는 것이 아니다. 각 Source는 정확도, 기동 시간, 속도, 소비전력, 외부 부품 요구사항이 다르다.

| Source | 기본 성격 | 외부 부품 | 대표 목적 |
|---|---|---|---|
| FIRC | 내부 고속 RC Oscillator | 불필요 | Reset 직후 부팅, 일반 고속 실행 |
| SIRC | 내부 저속 RC Oscillator | 불필요 | 저전력·저속 실행 |
| SOSC | System Oscillator | Crystal 또는 외부 Clock 필요 | 정확한 기준 Clock |
| SPLL | PLL 출력 | SOSC/FIRC 같은 기준 필요 | 고속 System Clock 생성 |
| LPO | 내부 저전력 Oscillator | 불필요 | Watchdog, 저전력 시간 기준 |

### 왜 여러 Source가 필요한가

단일 Source만 사용하면 다음 요구를 모두 만족하기 어렵다.

- 전원 인가 후 빠르게 부팅해야 한다.
- UART, CAN처럼 정확한 Timing이 필요한 통신이 있다.
- CPU는 높은 연산 성능이 필요하다.
- 저전력 Mode에서는 고속 Clock을 끄고 싶다.
- CPU가 멈춰도 Watchdog이나 Wake-up Timer는 동작해야 한다.
- 외부 Crystal 고장 시 Clock Monitor와 대체 전략을 고려할 수 있어야 한다.

따라서 MCU는 “항상 가장 빠른 하나의 Clock”을 쓰는 대신 상황에 맞는 Source를 선택한다.

### Reset 직후 FIRC를 사용하는 이유

전원 인가 직후 외부 Crystal은 아직 안정적으로 발진하지 않았고 PLL도 Lock되지 않았다. 하지만 CPU는 이 Clock들을 설정할 Software를 먼저 실행해야 한다.

```text
전원 ON
    ↓
FIRC가 빠르게 기동
    ↓
CPU가 FIRC로 Startup Code 실행
    ↓
Software가 SOSC와 SPLL 설정
```

따라서 FIRC는 “다른 Clock을 준비시키기 위한 첫 실행 Clock” 역할을 한다.

### Source가 바뀌어도 MCU가 같은 프로그램을 실행하는 이유

CPU가 FIRC에서 SPLL로 전환될 때 프로그램 메모리가 바뀌는 것이 아니다. 동일한 CPU와 동일한 Flash의 코드를 다른 속도의 Clock으로 계속 실행한다.

```text
FIRC 기반 실행
    ↓ RCCR 변경
Clock MUX 전환
    ↓
SPLL 기반 실행
```

전환 전에는 반드시 새 Clock이 Valid인지 확인해야 한다. 그렇지 않으면 CPU에 공급되는 Clock이 끊기거나 허용 주파수를 초과할 수 있다.

---

## 보드 위 Y3 Crystal과 PTB6·PTB7

### `Y3`, `U17`, `R`, `C` 같은 이름

회로도는 각 부품에 Reference Designator를 붙인다.

| 접두사 | 일반적 의미 |
|---|---|
| U | IC, MCU, 전원 IC |
| Y | Crystal, Resonator, Oscillator |
| R | 저항 |
| C | 커패시터 |
| D | 다이오드, LED |
| Q | 트랜지스터 |
| SW | Switch |
| J | Connector |

S32K144EVB 회로도에서:

- `U17`: S32K144 MCU
- `Y3`: 보드 위 8 MHz Crystal
- `C126`, `C127`: Crystal Load Capacitor
- `R91`: Crystal Loop 주변 저항

`Y3`는 사용자가 보드 밖에 따로 연결한 것이 아니라 EVB PCB 위에 이미 납땜된 부품이다.

### 실제 연결

회로도 Sheet 6 기준 개념 구조:

```text
                         Y3 8 MHz
PTB7 / EXTAL ─────────────||──────────── PTB6 / XTAL
       │                                      │
     C126                                   C127
     12 pF                                  12 pF
       │                                      │
      GND                                    GND

PTB7 / EXTAL ─────────── R91 1 MΩ ───────── PTB6 / XTAL
```

회로도의 세부 부품 배치는 Revision에 따라 확인해야 하지만, 핵심은 PTB7/EXTAL과 PTB6/XTAL 사이에 Y3가 물리적으로 연결돼 있다는 점이다.

### `PTB7 / EXTAL / LPI2C0_SCL`의 의미

이 표기는 세 개의 Pin을 의미하지 않는다. 하나의 Package Pin과 하나의 Pad가 여러 내부 기능 후보를 갖는다는 뜻이다.

이 구조는 다음 네 층을 분리해서 봐야 한다.

```text
[Silicon 내부 Module]
GPIO B7 / SOSC EXTAL / LPI2C0 SCL
            ↓ 내부 선택 경로
[Pad 회로]
입력 Buffer, 출력 Driver, ESD 보호, Pull 회로
            ↓
[Package 물리 Pin]
PTB7이 배정된 실제 금속 단자
            ↓
[PCB Net와 부품]
Y3, C126, R91 또는 외부 Connector
```

#### Silicon 내부 기능 후보

```text
                             ┌─ GPIO B7 입력 경로 → PDIR[7]
                             │
외부 PTB7 Pad → 입력 Buffer ─┼─ LPI2C0 SCL 입력 경로
                             │
                             └─ SOSC EXTAL 아날로그 경로

GPIO B7 출력 Latch ──────────┐
LPI2C0 SCL Open-drain 제어 ──┼─ 출력 선택/제어 → Pad Driver
SOSC 특수 회로 ──────────────┘
```

이 그림은 개념도다. 실제 SOSC 경로는 일반 Digital GPIO MUX보다 특수한 Analog Pad 연결을 포함한다.

#### 완성된 EVB의 물리 배선

S32K144EVB에서는 PTB7과 PTB6 사이에 Y3 Crystal과 Load Network가 이미 납땜되어 있다.

```text
PTB7/EXTAL ─── Y3 8 MHz ─── PTB6/XTAL
     │                            │
   C126                         C127
     │                            │
    GND                          GND
```

따라서 Software가 PTB7을 LPI2C0_SCL로 선택하더라도 Y3와 Capacitor가 물리적으로 사라지지 않는다.

```text
LPI2C0 SCL Driver
      ↓
PTB7 Package Pin
      ├─ I2C 배선으로 쓰고 싶음
      └─ 실제 PCB에서는 Y3·C126 회로가 계속 연결됨
```

이는 정상적인 I2C Clock Line이 아니다. 현재 EVB에서는 PTB6/PTB7을 Crystal 용도로 사용하고, LPI2C는 PTA2/PTA3 등 보드가 제공하는 다른 경로를 사용하는 것이 적절하다.

### Chip의 기능 후보와 보드에서 실제 사용할 수 있는 기능은 다르다

MCU Data Sheet의 Pin Multiplexing 표는 **Silicon이 지원하는 후보**를 보여준다. 완성된 Board에서 실제로 자유롭게 쓸 수 있는지는 PCB Schematic과 실장 부품을 함께 확인해야 한다.

#### Custom Board A: 외부 Crystal을 사용하는 설계

```text
PTB7 = EXTAL
PTB6 = XTAL
Y3 장착
```

이 설계에서는 해당 두 Pin을 LPI2C로 사용하지 않는다.

#### Custom Board B: 내부 FIRC를 사용하는 설계

```text
Y3 미장착
PTB7 = LPI2C0_SCL
PTB6 = LPI2C0_SDA
System Clock = FIRC 기반
```

이 경우에는 외부 Crystal 정확도가 필요하지 않은지 UART, CAN, 시간 정확도 요구를 검토해야 한다.

#### Custom Board C: 외부 Crystal을 유지하고 다른 I2C Pin 사용

```text
PTB7/PTB6 = SOSC
PTA3/PTA2 = LPI2C0 SCL/SDA
```

현재 EVB에서는 이 접근이 가장 자연스럽다.

#### 중요한 결론

```text
Pin MUX 변경
≠ PCB 배선 변경
```

Software는 MCU 내부 연결을 선택할 수 있지만, Board 위 Copper Trace와 실장 부품은 바꾸지 못한다.

### MCU에 Clock은 반드시 필요하지만 Y3는 반드시 필요하지 않다

MCU가 동작하려면 Clock은 필요하다. 그러나 그 Clock이 반드시 외부 Y3에서 와야 하는 것은 아니다.

```text
외부 Y3 없이:
FIRC → System Clock → CPU 실행 가능

외부 Y3 사용:
Y3 + SOSC → SPLL → 더 정확하고 빠른 System Clock
```

따라서 PTB6/PTB7을 다른 기능으로 쓰려는 Custom Board라면 외부 Crystal을 장착하지 않고 FIRC를 사용할 수 있다. 단, 통신 정확도와 전체 요구사항을 검토해야 한다.

### EXTAL과 XTAL

이름은 일반 GPIO 방향처럼 단순하게 해석하면 안 된다.

- `EXTAL`: Oscillator Loop의 입력 측 노드 및 External Clock 입력 용도
- `XTAL`: Crystal Oscillator Driver의 출력 측 노드

Crystal Mode의 개념적 Loop:

```text
MCU 내부 발진 Driver
        ↓
      XTAL
        ↓
     Y3 Crystal
        ↓
      EXTAL
        ↓
MCU 내부 발진 증폭 회로
```

하지만 XTAL이 항상 완전한 0/3.3 V Digital 출력이고 EXTAL이 일반 Digital 입력이라는 뜻은 아니다. Crystal Mode에서는 둘 다 민감한 Analog Oscillator Node다.

### 세 가지 외부 Clock 구성

#### 구성 A: Passive Crystal

```text
MCU 내부 Driver ↔ XTAL ─ Crystal ─ EXTAL ↔ 내부 입력
```

- `EREFS=1`
- 현재 EVB의 Y3 방식

#### 구성 B: Ceramic Resonator

Crystal과 비슷한 수동 공진소자다. 보통 가격과 기동 특성이 유리할 수 있으나 정확도와 안정성은 선택한 Crystal보다 낮을 수 있다. 실제 수치는 부품 Data Sheet로 확인해야 한다.

#### 구성 C: Active Oscillator IC

```text
외부 Oscillator IC CLK_OUT → EXTAL
```

- 별도의 IC가 완성된 Square Wave를 출력
- `EREFS=0`
- MCU 내부 Crystal Feedback Loop를 사용하지 않음

---

## Crystal Oscillator가 실제로 발진하는 원리

### Crystal은 전원을 넣으면 스스로 Digital Clock을 내는 IC가 아니다

Quartz Crystal은 수동 공진소자다. 특정 주파수에서 기계적·전기적으로 강하게 공진한다.

비유:

- 소리굽쇠는 특정 음에서 잘 진동한다.
- 하지만 한 번 치고 놓으면 마찰로 진동이 줄어든다.
- 계속 같은 박자로 에너지를 보충하면 진동이 유지된다.

Crystal도 동일하다.

### 발진 Loop

```text
내부 증폭기/Driver
      ↓
XTAL Node
      ↓
Y3 Crystal
      ↓
EXTAL Node
      ↓
내부 증폭기 입력
      └──────── 다시 Driver로 Feedback
```

동작 과정:

1. 전원 인가 순간 열잡음, Transistor Noise, 전원 Transient가 존재한다.
2. 잡음에는 여러 주파수 성분이 섞여 있다.
3. Crystal은 8 MHz 부근에서 Feedback 조건을 가장 잘 만족한다.
4. 8 MHz 부근 성분이 한 바퀴 돌 때 증폭된다.
5. 다른 주파수 성분은 충분히 증폭되지 않아 약해진다.
6. 반복하면서 8 MHz 진폭이 성장한다.
7. 회로의 비선형 특성에 의해 진폭이 일정 수준에서 안정된다.
8. 내부 Comparator가 Analog 진동을 Digital Clock으로 변환한다.
9. SCG가 이를 `SOSC_CLK`로 사용한다.

### “손실된 에너지를 보충한다”의 의미

Crystal과 PCB는 이상적이지 않다. 다음 손실이 있다.

- Crystal 내부 기계적 마찰
- 전극과 배선 저항
- Crystal의 ESR
- PCB 및 Pin 부하
- Load Capacitor

따라서 진동 한 주기마다 에너지 일부가 열 등으로 사라진다.

```text
손실만 존재 → 진폭 감소 → 결국 발진 정지
```

MCU 내부 Driver는 VDD에서 에너지를 받아 Feedback 신호를 증폭한다.

```text
한 주기의 손실 에너지 ≈ Driver가 보충하는 에너지
→ 일정한 진폭으로 발진 유지
```

Crystal이 에너지를 만들어내는 것이 아니다. 에너지 원천은 MCU 전원이다.

### 왜 8 MHz만 남는가

초기 잡음:

```text
1 MHz + 3 MHz + 8 MHz + 12 MHz + 기타 성분
```

Crystal의 공진 특성:

```text
8 MHz 부근 → Loop 위상과 Gain 조건 만족 → 반복 증폭
다른 주파수 → 조건 불만족 → 감쇠
```

발진 조건을 매우 단순화하면:

- 한 바퀴 돌아온 신호의 위상이 원래와 맞아야 한다.
- Loop Gain이 시작 시점에 1보다 커야 한다.
- 안정화 후 유효 Gain은 1 부근이 된다.

### ESR

ESR은 Equivalent Series Resistance다. Crystal 손실을 전기적 저항 성분으로 나타낸 값이다.

- ESR이 작음: 손실이 작아 발진이 상대적으로 쉬움
- ESR이 큼: 손실이 커서 Driver가 더 큰 구동 여유를 가져야 함

### Load Capacitor와 PCB 기생용량

Crystal 양쪽의 Capacitor는 Crystal이 규정된 Load 조건에서 동작하도록 사용된다. PCB Trace, MCU Pin, Pad, Probe에도 의도하지 않은 작은 Capacitance가 존재한다.

이를 기생용량이라고 한다.

영향:

- 실제 Load Capacitance 변화
- 주파수 미세 이동
- 기동 시간 변화
- 발진 여유 감소
- Noise 유입 가능성 증가

따라서 Crystal은 EXTAL/XTAL Pin 가까이에 배치하고 Trace를 짧게 설계한다.

### “내부 Crystal Oscillator”라는 표현

이 표현은 Crystal 부품이 MCU Silicon 내부에 있다는 뜻이 아니다.

```text
MCU 내부:
- Driver
- Amplifier
- Comparator
- Control 회로

MCU 외부:
- Y3 Crystal
- Load Capacitor
- PCB 배선
```

이 전체 조합이 Crystal Oscillator System을 구성한다.

---

## `SOSCCFG`: RANGE, HGO, EREFS

사용 코드:

```c
IP_SCG->SOSCCFG = 0x00000024u;
```

주요 Field:

| Field | 값 | 의미 |
|---|---:|---|
| RANGE | 2 (`10b`) | Medium Frequency Crystal Range |
| HGO | 0 | Low-power Oscillator Operation |
| EREFS | 1 | Crystal Oscillator 경로 사용 |

### 왜 SOSC Enable 전에 설정하는가

Reference Manual은 SOSC가 Enable된 상태에서 `SOSCCFG` Write가 무시된다고 설명한다. 동작 중인 아날로그 Oscillator 조건을 갑자기 바꾸면 발진이 불안정해질 수 있기 때문이다.

순서:

```text
SOSC Disable
    ↓
RANGE/HGO/EREFS 설정
    ↓
SOSC Enable
    ↓
SOSCVLD 대기
```

### EREFS

- `EREFS=1`: 외부 Passive Crystal/Resonator + MCU 내부 발진 회로
- `EREFS=0`: 외부 Active Clock 신호를 EXTAL로 직접 입력

Reference Manual의 “internal crystal oscillator requested”는 외부 Crystal을 구동하는 내부 능동 회로를 요청한다는 의미다.

### RANGE가 필요한 이유

RANGE는 최종 Clock 값을 정하는 Divider가 아니다. 내부 Analog Oscillator 회로가 어떤 주파수 영역의 Crystal을 구동할지 알려주는 설정이다.

주파수별 한 주기:

| 주파수 | 주기 |
|---:|---:|
| 32 kHz | 약 31.25 µs |
| 1 MHz | 1 µs |
| 8 MHz | 125 ns |
| 40 MHz | 25 ns |

고주파 Crystal은 내부 Amplifier가 더 빠르게 반응해야 하며 필요한 Bandwidth, Bias, 구동 조건이 달라진다. Crystal의 ESR, Load Capacitance, 공진 특성도 부품마다 다르다.

2016 Reference Manual의 범위:

| Encoding | 범위 |
|---|---|
| `01b` | 32~40 kHz |
| `10b` | 1~8 MHz |
| `11b` | 8~32 MHz |

현재 Cookbook은 8 MHz EVB에 `RANGE=2`를 사용한다. 8 MHz는 문서 Revision에 따라 범위 경계로 표시될 수 있으므로 Custom Board에서는 최신 공식 문서와 Crystal Data Sheet를 함께 확인해야 한다.

잘못된 RANGE의 가능 현상:

- 발진 시작 실패
- `SOSCVLD`가 1이 되지 않음
- 발진 안정화 시간 증가
- 전압·온도 변화에서 불안정
- 필요 이상의 소비전력

### HGO

- `HGO=0`: Low-power Operation
- `HGO=1`: High-gain Operation

High Gain은 발진 구동 여유를 늘릴 수 있지만 항상 좋은 설정은 아니다.

High Gain 검토 상황의 의미:

- **Crystal 손실이 큼**: ESR이 높아 매 주기 잃는 에너지가 큼
- **PCB 기생용량이 큼**: 긴 Trace나 주변 구조로 Load가 증가
- **발진 시작 여유 부족**: Driver Gain이 Crystal 손실을 충분히 넘지 못함
- **Noise 환경이 나쁨**: Switching 신호나 Motor 전류가 Oscillator Node에 간섭

High Gain의 Trade-off:

- 소비전력 증가
- Crystal Drive Level 증가
- EMI 증가 가능성
- 부품 허용조건 검토 필요

현재 검증된 EVB 회로에서는 `HGO=0`을 사용한다.

### SOSCVLD

`SOSCEN=1`을 썼다고 즉시 안정적인 8 MHz가 생기는 것은 아니다.

```text
SOSCEN=1
    ↓
발진 기동
    ↓
진폭 성장
    ↓
Clock 안정 판정
    ↓
SOSCVLD=1
```

Software는 `SOSCVLD=1`이 될 때까지 기다린 후 SPLL 입력으로 사용한다.

---

## FIRC 내부 RC Oscillator

### FIRC에도 Crystal이 있는가

없다. FIRC는 외부 Crystal을 사용하지 않는다. 다른 Clock을 “가져와서” 분주하는 것도 아니다. MCU Silicon 내부의 자체 발진 회로가 전원과 내부 기준 회로를 이용해 Clock을 만든다.

```text
Board 전원
   ↓
MCU VDD와 내부 Regulator/Reference
   ↓
내부 Fast RC Oscillator
   ↓
FIRC 약 48 MHz
   ↓
SCG Clock Selector
   ↓
Reset 직후 System Clock
```

외부 Pin, EXTAL, XTAL, Y3는 필요하지 않다.

단, “RC Oscillator”라는 이름만으로 S32K144 내부에 정확히 저항 하나와 커패시터 하나가 연결된 단순 회로가 있다고 단정하면 안 된다. 공개 문서는 기능과 Trim Register를 설명하지만 Transistor 수준 구현은 공개하지 않는다. 실제 회로는 Current Source, 집적 Capacitor, Comparator, Bias 회로, Digital Trim 등을 포함할 수 있다.

```text
VDD
 ↓
MCU 내부 Regulator·Reference
 ↓
내부 RC 기반 발진 회로
 ↓
약 48 MHz FIRC Clock
```

외부 Pin도 사용하지 않는다.

### RC Oscillator 개념

RC는 Resistance와 Capacitance를 의미한다. 내부 Capacitor의 충전·방전 시간과 Comparator Threshold를 이용해 반복 신호를 만들 수 있다.

개념 동작:

```text
Capacitor 충전
    ↓ 상한 Threshold
Comparator 반전
    ↓
Capacitor 방전
    ↓ 하한 Threshold
Comparator 반전
    ↓
다시 충전
```

결과:

```text
Capacitor 전압: 삼각형 또는 지수형 반복 파형
Comparator 출력: Digital Clock
```

실제 S32K144 내부 Transistor 회로도는 공개되지 않았으므로 정확히 저항 하나와 커패시터 하나만 있다고 단정하면 안 된다. 실제로는 Current Source, Comparator, Trim 회로, 내부 Regulator 등이 결합될 수 있다.

### FIRC가 목표 48 MHz에 가까워지는 방법

RC Oscillator는 공정, 전압, 온도에 따라 주파수가 변한다. 제조 과정에서 주파수를 측정하고 Trim 값을 저장하여 목표값에 맞춘다.

```text
Chip 제조
    ↓
FIRC 측정
    ↓
Coarse/Fine Trim 계산
    ↓
비휘발성 정보 영역에 저장
    ↓
Reset 시 Trim 적용
```

### PVT

- Process: 제조 편차
- Voltage: 전원·Regulator 변화
- Temperature: 온도에 따른 저항·전류·Comparator 변화

따라서 FIRC는 Crystal보다 일반적으로 주파수 오차가 크다. 최신 Data Sheet의 정확한 허용오차는 Part·전압·온도 조건별 표를 따라야 한다.

### FIRC와 SOSC 비교

| 항목 | FIRC | SOSC + Y3 |
|---|---|---|
| 발생 위치 | MCU 내부 | 내부 Driver + 외부 Crystal |
| 외부 부품 | 없음 | 필요 |
| Pin 사용 | 없음 | PTB6/PTB7 |
| 기동 | 빠름 | 안정화 시간 필요 |
| 정확도 | 상대적으로 낮음 | 상대적으로 높음 |
| 대표 역할 | 부팅, 일반 실행 | 정확한 기준, PLL 기준 |

---

## 핵심 정리

- Reset 직후 CPU는 외부 Crystal이 아니라 내부 FIRC 기반 Clock으로 실행될 수 있다.
- EVB의 Y3는 MCU 외부이지만 보드에 이미 실장된 수동 Crystal이다.
- `PTB7 / EXTAL / LPI2C0_SCL`은 하나의 물리 Pad가 지원하는 기능 후보이며,
  Pin MUX 변경만으로 PCB에 연결된 Y3 회로가 제거되지는 않는다.
- `RANGE`, `HGO`, `EREFS`는 Crystal 구동 조건을 정하며 실제 8 MHz 값 자체는
  Y3가 결정한다.
- 확인되지 않은 아날로그 내부 회로는 추측으로 단정하지 않는다.
