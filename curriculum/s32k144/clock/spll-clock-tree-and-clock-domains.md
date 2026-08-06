---
title: S32K144 SPLL, Clock Tree, and Clock Domains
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
# S32K144 SPLL, Clock Tree, and Clock Domains

SOSC 8 MHz를 기준으로 SPLL VCO 320 MHz와 SPLL 160 MHz를 만들고,
CORE·SYS·BUS·FLASH·Peripheral Clock으로 분배하는 과정을 정리한다. 또한
SCG와 PCC의 역할, Interface Clock과 Functional Clock, 서로 다른 Clock
Domain 사이의 Bus Handshake를 설명한다.

> 원문의 Register 값과 계산은 유지했지만, 최신 공식 Reference Manual과 현재
> RTD Header의 Encoding을 항목별로 다시 대조하기 전까지 검증 완료로 표시하지
> 않는다.

## 관련 문서

- [Clock Source와 Oscillator](clock-sources-and-oscillators.md)
- [LPIT Architecture와 Register](../lpit/lpit-architecture-registers-and-modes.md)
- [Clock·LPIT Polling 실습](../../../labs/s32k144/clock-lpit-polling-rgb-mode.md)
- [Clock·LPIT 기준 자료](../../../references/s32k144-clock-lpit-document-index.md)

## SPLL, VCO, PREDIV, MULT

### PLL이 필요한 이유

보드에는 비교적 낮고 안정적인 8 MHz Crystal을 사용하면서 CPU는 80 MHz로 실행하고 싶다.

외부에 고주파 Crystal을 배치하면 PCB 고주파 Noise와 설계 부담이 커진다. 따라서 낮은 기준 Clock을 내부 PLL로 증폭한다.

### VCO

VCO는 Voltage Controlled Oscillator다. PLL 내부의 별도 고속 발진기다.

```text
8 MHz가 직접 320 MHz로 변형되는 것이 아님

8 MHz → 정확한 기준
VCO   → 실제 고속 Clock 생성
PLL   → VCO 속도를 기준에 맞게 조정
```

Feedback 개념:

```text
기준 8 MHz ─→ Phase/Frequency Comparator ←─ VCO 320 MHz /40
                         ↓
                    VCO 제어
```

- VCO/40이 8 MHz보다 느리면 VCO를 빠르게 조정
- VCO/40이 8 MHz보다 빠르면 VCO를 느리게 조정
- 같아지면 VCO는 320 MHz 부근에서 Lock

### `SPLLCFG`

```c
IP_SCG->SPLLCFG = 0x00180000u;
```

현재 보유한 S32K144 Reference Manual의 `SCG_SPLLCFG`에서 이 값과 직접 관련된 Field는 다음 두 개다.

| Field | Bit | 값 | 실제 의미 |
|---|---:|---:|---|
| `MULT` | 20:16 | 24 (`11000b`) | Encoding 표에서 ×40 |
| `PREDIV` | 10:8 | 0 (`000b`) | Encoding 표에서 ÷1 |

```text
0x00180000
      ↓ bit 20:16 추출
0x18 = 24
      ↓ MULT Encoding
실제 Multiply Factor = 40
```

Cookbook의 이 예제는 먼저 SOSC를 활성화한 후 SPLL을 설정한다. 따라서 이 과제의 PLL 기준 Clock 경로는 SOSC 8 MHz다. 다른 S32K 계열이나 다른 Revision의 SCG에는 Source 선택 방식이 다를 수 있으므로, 다른 MCU의 Register 구성을 S32K144에 그대로 적용하면 안 된다.

### PREDIV

PLL에 들어가기 전 기준 Clock을 나눈다.

Encoding:

| Field | 실제 Divider |
|---:|---:|
| 0 | /1 |
| 1 | /2 |
| 2 | /3 |
| ... | ... |
| 7 | /8 |

수식:

\[
Divider = PREDIV + 1
\]

현재:

\[
8\text{ MHz}/(0+1)=8\text{ MHz}
\]

왜 Field 0이 /1인가:

- /0은 불가능하다.
- 3-bit 값 0~7로 실제 /1~/8을 표현하기 위한 Encoding이다.

### MULT

Reference Manual의 표:

| MULT Field | 실제 배율 |
|---:|---:|
| 0 | ×16 |
| 1 | ×17 |
| ... | ... |
| 24 | ×40 |
| ... | ... |
| 31 | ×47 |

수식 표현:

\[
Multiply\ Factor = MULT + 16
\]

목표 배율이 40이므로:

\[
MULT = 40 - 16 = 24
\]

중요:

- MULT가 24부터 시작하는 것이 아니다.
- Field 최소값은 0이다.
- Field 0을 ×16으로 Encoding한 것이다.
- 왜 Hardware 설계자가 최소 배율을 정확히 16으로 정했는지는 Reference Manual이 설계 배경까지 설명하지 않는다.

### 최종 SPLL 계산

\[
VCO\_CLK = \frac{8\text{ MHz}}{0+1}\times(24+16)
\]

\[
VCO\_CLK = 8\text{ MHz}\times40 = 320\text{ MHz}
\]

SPLL 출력은 VCO의 절반:

\[
SPLL\_CLK = 320\text{ MHz}/2 = 160\text{ MHz}
\]

전체:

```text
SOSC 8 MHz
    ↓ PREDIV /1
PLL Reference 8 MHz
    ↓ MULT ×40
VCO 320 MHz
    ↓ 내부 고정 /2
SPLL_CLK 160 MHz
```

### 왜 Enabled 상태에서 설정을 바꾸지 않는가

Reference Manual은 SPLL이 Enable된 동안 `SPLLCFG` Write를 무시한다고 설명한다.

동작 중 배율을 바꾸면:

- PLL Lock 상실
- 순간적으로 짧거나 긴 Clock Pulse
- CPU/Bus/Flash 최대 주파수 초과 가능
- Peripheral Timing 붕괴

올바른 순서:

```text
SPLL Disable
    ↓
PREDIV/MULT 설정
    ↓
SPLL Enable
    ↓
SPLLVLD 대기
    ↓
System Clock Source로 선택
```

### SPLLDIV

```c
IP_SCG->SPLLDIV = 0x00000302u;
```

현재 Cookbook 해석:

```text
SPLLDIV1 = /2 → 80 MHz
SPLLDIV2 = /4 → 40 MHz
```

Peripheral들은 이 분주 Clock을 PCC를 통해 선택할 수 있다.

### Cookbook 주석 오기

Cookbook의 일부 주석:

```text
MULT=24: 4+24=40
```

이는 산술적으로 틀리다. 공식 표에 따른 정확한 해석은:

```text
24 + 16 = 40
```

또한 `DIVSLOW=2` 설정은 Flash 약 26.67 MHz이므로 일부 코드 주석의 20 MHz와 일치하지 않는다. Register Field와 공식 계산을 우선해야 한다.

---

## CPU·System·Bus·Flash Clock이 분리된 이유

S32K144 내부에는 CPU 하나만 있는 것이 아니다.

```text
CPU Core
Crossbar
DMA
NVIC
Flash
SRAM
Peripheral Bridge
GPIO/PORT
UART/SPI/I2C/CAN
ADC
Timer
Watchdog
```

각 Block의 최대 동작 속도, 전력, 정확도 요구가 다르다. 모든 회로를 하나의 고속 Clock으로 동작시키면 불필요한 소비전력이 증가하고 느린 회로의 Timing 규격을 위반할 수 있다.

### CORE_CLK

Cortex-M4F CPU Core의 실행 기준 Clock이다.

현재:

\[
CORE\_CLK = 160\text{ MHz}/2 = 80\text{ MHz}
\]

1 Cycle:

\[
1/80\text{ MHz}=12.5\text{ ns}
\]

주의:

- 80 MHz라고 모든 C 문장이 12.5 ns에 끝나는 것은 아니다.
- 명령어 종류, Pipeline, Flash Wait State, Bus 접근에 따라 여러 Cycle이 필요하다.

### SYS_CLK

Crossbar, DMA, NVIC, GPIO 등 System 영역의 Clock이다. 현재 S32K144 설정에서는 CORE_CLK와 같은 Divider 결과인 80 MHz를 사용한다.

같은 주파수라도 이름을 나누는 이유는 도달하는 Hardware Block이 다르기 때문이다.

```text
CORE_CLK → CPU 내부
SYS_CLK  → System Interconnect와 고속 System Module
```

### BUS_CLK

Peripheral Bridge와 여러 Peripheral Register Interface에 사용된다.

현재:

\[
BUS\_CLK=40\text{ MHz}
\]

1 Cycle:

\[
25\text{ ns}
\]

LPIT, PORT, LPUART, LPSPI, ADC 등의 Register Interface는 BUS_CLK Domain에 속하는 경우가 많다.

### FLASH_CLK와 DIVSLOW

Flash Cell은 CPU Register나 SRAM보다 Read 동작이 복잡하다.

```text
주소 선택
Word Line 활성화
Flash Cell 전류 감지
Sense Amplifier 판정
ECC 처리
Data 반환
```

따라서 Flash를 CPU와 같은 80 MHz로 직접 동작시키면 Timing 규격을 위반할 수 있다.

현재:

\[
FLASH\_CLK=80\text{ MHz}/3\approx26.67\text{ MHz}
\]

`DIVSLOW`의 존재 이유:

- Flash 최대 주파수 제한 준수
- Slow Clock Domain Timing 보장
- 소비전력 감소

`DIVSLOW Field=2`는 실제 /3이다.

### 왜 Bus를 CPU보다 느리게 하는가

CPU 내부 경로는 짧고 반복적으로 최적화된다.

```text
Register → ALU → Register
```

Peripheral Bus 경로는 더 많은 Logic과 배선을 통과할 수 있다.

```text
CPU
 → Crossbar
 → Arbitration
 → Address Decoder
 → Peripheral Bridge
 → Clock Gate
 → Target Selector
 → Peripheral Register
 → Response MUX
```

이 경로에는 다음 요소가 증가한다.

- 배선 길이
- 배선 정전용량
- Fan-out
- 조합논리 단계
- 많은 Target 연결

Clock 한 주기 안에 Address, Data, Control이 목적지에 도착하고 Setup Time을 만족해야 한다.

예:

```text
경로 Delay = 20 ns
80 MHz Cycle = 12.5 ns → 한 Cycle에 부족
40 MHz Cycle = 25 ns   → 한 Cycle에 가능
```

이는 일반 Digital IC 원리이며, S32K144 내부의 실제 배선 Delay 값은 공개 문서로 확인할 수 없다. 확정되는 것은 Data Sheet가 Normal RUN에서 Bus 최대 40 MHz를 규정한다는 사실이다.

### “그냥 CPU가 두 번 쉬면 되는 것 아닌가?”

개념적으로 맞다. 느린 Bus Transaction을 CPU가 기다리는 것이 Wait State 또는 Stall의 핵심이다.

```text
CPU 80 MHz: 12.5 ns Cycle
BUS 40 MHz: 25 ns Cycle
```

CPU가 Peripheral Write를 시작했지만 Bus 완료 응답이 아직 없으면 CPU 또는 Bus Master가 해당 Memory Transaction의 완료를 기다린다.

```text
CPU Store 요청
    ↓
Bus 처리 중
    ↓
완료 응답 전
    ↓
CPU Wait/Stall
    ↓
Bus 완료
    ↓
CPU 다음 명령
```

C 코드에서 `nop()`를 수동으로 두 번 넣는 것이 아니다. Bus Protocol과 Hardware Handshake가 자동으로 처리한다.

Bus를 80 MHz로 두고 2 Cycle을 사용해도 25 ns가 될 수 있다. 그러나:

- Clock Tree 자체는 80 MHz로 계속 Toggle되어 전력 증가
- 20 ns 조합 경로를 12.5 ns Cycle에서 처리하려면 Multi-cycle Constraint 또는 Pipeline 필요
- 중간 Register와 제어 Logic 증가
- 검증 복잡도 증가

따라서 40 MHz Bus는 성능, 전력, Timing, 설계 복잡도의 Trade-off다.

### Peripheral Register는 초기화 때만 접근하는가

아니다. 기존의 “초기화할 때만 접근한다”는 설명은 지나친 단순화다.

Polling에서는 다음 Register를 반복해서 읽는다.

```text
LPIT MSR
GPIO PDIR
UART Status
SPI FIFO Flag
CAN IFLAG
ADC COCO
```

정확한 설명:

> Bus가 CPU보다 느려도 Wait State와 Handshake를 통해 정상 동작한다. 다만 Bus Clock은 Register 접근 Bandwidth와 Latency에 영향을 준다.

---

## SCG, PCC, Selector, Divider, Gate

### SCG

SCG는 System Clock Generator다.

역할:

- FIRC/SIRC/SOSC 상태 제어
- SPLL 설정
- System Clock Source 선택
- CORE/BUS/SLOW Divider
- Peripheral용 DIV1/DIV2 Clock 생성

관련 Register:

```text
SOSCCSR, SOSCCFG, SOSCDIV
FIRCCSR, FIRCDIV, FIRCCFG, FIRC Trim
SIRCCSR, SIRCDIV, SIRCCFG
SPLLCSR, SPLLCFG, SPLLDIV
RCCR, CSR
```

### PCC

PCC는 Peripheral Clock Controller다.

역할:

- 특정 Peripheral의 Clock Gate
- 지원되는 Peripheral의 Functional Clock Source 선택
- 일부 Peripheral의 추가 Divider

LPIT 예:

```c
IP_PCC->PCCn[LPIT_PCC_INDEX] =
    PCC_PCCn_PCS(6u) |
    PCC_PCCn_CGC_MASK;
```

- `PCS=6`: SPLLDIV2 Clock 선택
- `CGC=1`: Clock Enable

### PCS를 바꿀 때 CGC를 먼저 끄는 이유

Reference Manual은 LPIT PCC의 `PCS`는 `CGC=0`일 때만 변경할 수 있다고 설명한다.

```text
CGC=0
    ↓
PCS 변경
    ↓
CGC=1
```

동작 중 Source를 즉시 바꾸면 짧거나 긴 Pulse, 불연속 Edge가 생길 수 있다. 또한 Hardware가 설정을 Lock하여 Write를 막는다.

### Clock Gating

PCC의 `CGC`:

- 0: Peripheral Clock Disabled
- 1: Peripheral Clock Enabled

Clock을 끄는 이유:

- 사용하지 않는 회로의 동적 소비전력 감소
- 불필요한 내부 Toggle 방지

CMOS 동적 전력의 일반적 관계:

\[
P_{dynamic}\propto C V^2 f
\]

주파수가 높고 많은 회로가 Toggle될수록 전력이 증가한다.

### Gate와 Reset과 Enable은 다르다

| 단계 | 의미 |
|---|---|
| PCC CGC | 모듈까지 Clock 경로 허용 |
| LPIT M_CEN | LPIT 내부 Timer Clock 활성화 |
| LPIT T_EN | 특정 Channel 실제 시작 |
| SW_RST | Register/Channel 상태 Reset |

```text
CGC=1, M_CEN=0, T_EN=0
→ 외부 Clock 경로는 열렸지만 Timer Engine 비활성

CGC=1, M_CEN=1, T_EN=0
→ LPIT Module 활성, Channel 정지

CGC=1, M_CEN=1, T_EN=1
→ 해당 Channel Count 시작
```

---

## Interface Clock과 Functional Clock

### Peripheral을 두 부분으로 나누기

```text
Peripheral
 ├─ Bus/Register Interface
 └─ Functional Engine
```

LPIT:

```text
Bus/Register Interface:
MCR, MSR, TVAL, TCTRL Read/Write 처리

Functional Engine:
CVAL 감소, Timeout 검출, Trigger 생성
```

### Interface Clock

CPU의 Register Transaction을 받아들이는 회로를 움직이는 Clock 역할이다.

```c
IP_LPIT0->TMR[0].TVAL = 40000000u;
```

Hardware 흐름:

```text
CPU Address/Data 출력
    ↓
Peripheral Bus
    ↓
LPIT Register Interface가 주소 Decode
    ↓
TVAL Write 수용
    ↓
완료 응답
```

S32K144에서 LPIT의 Interface Clock은 BUS_CLK다.

### Functional Clock

Peripheral의 본래 기능을 움직인다.

LPIT:

```text
CVAL 40,000,000
 → 39,999,999
 → 39,999,998
```

현재 Functional Clock은 SPLLDIV2 40 MHz다.

### Interface Clock이 항상 BUS_CLK인가

아니다. “Interface Clock”은 역할 이름이다.

| Module | Interface Clock 예 |
|---|---|
| LPIT | BUS_CLK |
| PORT | BUS_CLK |
| LPUART | BUS_CLK |
| ADC | BUS_CLK |
| GPIO | SYS_CLK |
| DMA | SYS_CLK |

따라서:

```text
Interface Clock = 무조건 BUS_CLK
```

는 틀리다.

정확한 표현:

```text
LPIT의 Interface Clock은 BUS_CLK
GPIO의 Interface Clock은 SYS_CLK
```

### Functional Clock 예

#### LPUART

```text
Functional Clock
 → Oversampling
 → SBR Divider
 → Bit Timing/Baud Rate
```

#### LPSPI

```text
Functional Clock
 → PRESCALE
 → SCKDIV
 → SPI SCK
```

또한 PCS-to-SCK, SCK-to-PCS, Frame 간 Delay를 만든다.

#### ADC

```text
Functional Clock
 → ADIV
 → ADC Clock
 → Sample-and-Hold
 → Successive Approximation 변환
```

ADC Clock이 너무 빠르면 Sampling Capacitor가 충분히 충전되지 않거나 변환 Timing을 위반할 수 있다.

---

## Clock Domain 사이 데이터 전달

### CPU와 Bus 주파수가 달라도 되는 이유

CPU가 80 MHz, Bus가 40 MHz여도 Bus Protocol이 완료 응답을 제공한다.

```text
CPU Request
    ↓
Bus Capture 및 Target 전달
    ↓
Peripheral 처리
    ↓
Bus Completion
    ↓
CPU 다음 진행
```

CPU는 필요하면 Wait State를 가진다.

### 서로 다른 Source를 쓰는 Domain

예:

```text
CPU/System: SPLL 기반
LPUART Functional Clock: SOSC 기반
```

두 Clock의 Edge는 항상 일치하지 않을 수 있다. Hardware 내부에 Clock Domain Crossing 회로가 필요하다.

대표 방식:

- Synchronizer Flip-Flop
- Request/Acknowledge Handshake
- Shadow Register
- Write Buffer
- FIFO

Software는 내부 회로를 직접 만들지 않지만 Manual의 순서를 따라야 한다.

- 양쪽 Clock Enable
- Module Disable 상태에서 설정
- Status Flag 대기
- 몇 Clock Cycle 대기

### 위상차

같은 Source를 Divider한 CORE/SYS/BUS Clock은 설계된 관계를 갖는다. 완전히 무관한 Random Clock이 아니다. 그래도 Bridge와 Timing Logic이 Transaction을 관리한다.

다른 Source를 선택한 Functional Clock은 비동기 관계일 수 있으므로 Synchronization이 더 중요하다.

### System Bus Master와 Slave

Master와 Slave는 Clock 이름이 아니라 Bus 역할이다.

Master:

- CPU
- DMA
- Debug Master

Slave:

- Flash
- SRAM
- Peripheral Bridge
- Peripheral Register Block

각 Master/Slave마다 완전히 독립된 Clock Source 하나를 주는 것이 아니다. 몇 개의 Clock Domain에 Hardware Block을 배치한다.

```text
CPU Core          → CORE_CLK
Crossbar/DMA/SRAM → SYS_CLK
Peripheral Bridge → BUS_CLK
Flash             → FLASH_CLK
LPIT Counter      → 선택한 Functional Clock
```

모든 Source가 모든 Module에 연결되는 것도 아니다. Silicon 설계에서 허용된 Clock MUX 입력만 선택할 수 있다.

---

## 계산 요약

```text
Y3 / SOSC        8 MHz
    ↓ PREDIV /1
PLL reference    8 MHz
    ↓ MULT ×40
VCO            320 MHz
    ↓ fixed /2
SPLL_CLK        160 MHz
    ├─ DIVCORE /2 → CORE/SYS 80 MHz
    ├─ DIVBUS  /2 → BUS      40 MHz
    ├─ DIVSLOW /3 → FLASH    약 26.67 MHz
    └─ SPLLDIV2 /4 → LPIT용  40 MHz
```

버튼으로 점멸 속도를 바꿀 때는 이 Clock Tree를 변경하지 않고 LPIT Channel의
`TVAL`만 변경한다.
