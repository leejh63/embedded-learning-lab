---
title: S32K144 Clock and LPIT Polling RGB Mode Lab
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
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-06
---
# S32K144 Clock and LPIT Polling RGB Mode Lab

Cookbook의 Hello World + Clocks 흐름을 기반으로 S32K144 Clock Tree와 LPIT
Polling을 구성하고, SW2로 RGB LED의 점멸 주기와 색상을 변경한다.

> **현재 검증 상태**
>
> - 원문에는 구현 코드와 예상 결과가 있으나 Build Log, Register View 캡처,
>   보드 실행 증거와 Stopwatch 측정값은 포함되어 있지 않다.
> - 따라서 코드·레지스터·하드웨어·측정 상태를 모두 미검증으로 유지한다.

## 관련 문서

- [Clock Source와 Oscillator](../../curriculum/s32k144/clock/clock-sources-and-oscillators.md)
- [SPLL, Clock Tree와 Clock Domain](../../curriculum/s32k144/clock/spll-clock-tree-and-clock-domains.md)
- [LPIT Architecture와 Register](../../curriculum/s32k144/lpit/lpit-architecture-registers-and-modes.md)
- [Polling Super Loop와 Debounce](../../curriculum/s32k144/lpit/polling-super-loop-and-debounce.md)
- [GPIO Pin Control과 Register 구조](../../curriculum/s32k144/gpio/gpio-registers-and-pin-control.md)
- [실행 코드](../../examples/s32k144/clock-lpit-polling-rgb-mode/main.c)
- [예제 적용 방법](../../examples/s32k144/clock-lpit-polling-rgb-mode/README.md)
- [측정 결과 기록](../../results/s32k144/clock-lpit-polling-result.md)
- [Troubleshooting](../../debugging/s32k144/clock-lpit-polling-troubleshooting.md)
- [기준 자료](../../references/s32k144-clock-lpit-document-index.md)

## 대상 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| 구현 방식 | RTD Register Definition Header를 이용한 직접 Register 접근 |
| 측정 장비 | 없음 |
| 시간 검증 | Debugger와 휴대전화 Stopwatch 계획 |
| Compiler | 추가 확인 필요 |
| Debug Probe | 추가 확인 필요 |
| Board Revision 실물 확인 | 추가 확인 필요 |

## 회로와 Pin

Day 1 GPIO 문서의 회로 분석을 재사용하고, 이 실습에서는 필요한 Mapping만
기록한다.

| 기능 | Pin | 동작 |
|---|---|---|
| Y3 8 MHz Crystal | PTB6/XTAL, PTB7/EXTAL | SOSC 기준 Clock |
| SW2 | PTC12 | 해제 0, 누름 1 |
| Blue LED | PTD0 | Active-Low |
| Red LED | PTD15 | Active-Low |
| Green LED | PTD16 | Active-Low |

## 실습 목표와 최종 동작

### 기본 실습

Cookbook의 `Hello World + Clocks` 예제를 기반으로 다음 Clock을 구성한다.

| 항목 | 목표값 |
|---|---:|
| 보드 외부 Crystal | 8 MHz |
| SOSC | 8 MHz |
| SPLL VCO | 320 MHz |
| SPLL_CLK | 160 MHz |
| CORE_CLK | 80 MHz |
| SYS_CLK | 80 MHz |
| BUS_CLK | 40 MHz |
| FLASH_CLK | 약 26.67 MHz |
| SPLLDIV2_CLK | 40 MHz |
| LPIT Functional Clock | 40 MHz |

LPIT Channel 0은 `40,000,000` Count를 사용하여 약 1초마다 Timeout Flag를 발생시킨다. CPU가 해당 Flag를 Polling하고 Blue LED를 Toggle한다.

### 변형 과제

SW2 버튼을 누를 때마다 다음 모드로 순환한다.

| 모드 | LED | LPIT CH0 TVAL | Toggle 간격 |
|---:|---|---:|---:|
| 0 | Blue | 40,000,000 | 1000 ms |
| 1 | Green | 20,000,000 | 500 ms |
| 2 | Red | 4,000,000 | 100 ms |
| 다시 0 | Blue | 40,000,000 | 1000 ms |

중요:

- 버튼을 누를 때 **System Clock 자체를 변경하지 않는다.**
- `CORE_CLK`, `BUS_CLK`, `LPIT Functional Clock`은 계속 같은 값이다.
- 변경하는 것은 LPIT Channel 0의 `TVAL`, 즉 Timeout까지 셀 Clock 개수다.

이 방식이 적절한 이유:

- System Clock을 바꾸면 CPU 실행시간, UART Baud Rate, SPI SCK, CAN Bit Timing, Flash Timing 등 전체 시스템에 영향을 준다.
- 특정 Timer 주기만 바꾸려면 해당 Timer의 Count 또는 Prescaler를 바꾸는 것이 구조적으로 안전하다.

### 추가 구성

- LPIT Channel 1을 1 ms Periodic Counter로 사용한다.
- SW2 입력을 1 ms마다 읽는다.
- 같은 상태가 20 ms 동안 유지될 때만 실제 버튼 상태 변화로 인정한다.
- 이를 통해 기계식 버튼의 바운싱을 Software로 제거한다.

---

## 전체 동작 흐름

### 전원 인가부터 System Clock 전환까지

```text
보드 전원 인가
    ↓
MCU 내부 전원·Reset 회로 안정화
    ↓
내부 FIRC가 약 48 MHz Clock 생성
    ↓
CPU가 기본 FIRC 기반 Clock으로 Reset Handler 실행
    ↓
Startup Code 실행
    ↓
main() 진입
    ↓
SOSC 설정
    ↓
보드 위 Y3 8 MHz Crystal 발진 시작
    ↓
SOSCVLD=1 확인
    ↓
SPLL 설정
    ↓
VCO 320 MHz, SPLL_CLK 160 MHz 생성
    ↓
SPLLVLD=1 확인
    ↓
RCCR[SCS]=6으로 System Clock Source를 SPLL로 전환
    ↓
CSR[SCS]=6 확인
```

### Clock 분배

```text
SPLL_CLK 160 MHz
    ├─ DIVCORE /2 → CORE_CLK 80 MHz → CPU
    ├─ DIVCORE /2 → SYS_CLK  80 MHz → Crossbar, GPIO, DMA 등
    ├─ DIVBUS  /2 → BUS_CLK  40 MHz → PORT, LPIT Register Interface 등
    ├─ DIVSLOW /3 → FLASH_CLK 약 26.67 MHz → Flash
    └─ SPLLDIV2 /4 → 40 MHz → PCC → LPIT Functional Clock
```

### LPIT Timeout에서 LED까지

```text
LPIT CH0 TVAL = 40,000,000
    ↓
LPIT Functional Clock 40 MHz마다 CVAL 감소
    ↓
약 1초 후 Timeout
    ↓
MSR[TIF0] = 1
    ↓
CPU가 Main Loop에서 TIF0 Polling
    ↓
MSR에 TIF0=1을 써서 Flag Clear
    ↓
PTD->PTOR에 LED Mask Write
    ↓
GPIO 출력값 반전
    ↓
Active-Low LED ON/OFF
```

### 버튼 입력에서 모드 변경까지

```text
SW2 누름
    ↓
PTC12 전압 High
    ↓
PDIR[12]=1
    ↓
LPIT CH1의 1 ms Timeout마다 입력 Sampling
    ↓
20 ms 동안 같은 상태인지 확인
    ↓
안정적인 Released→Pressed 전환으로 확정
    ↓
g_blinkMode 변경
    ↓
모든 LED OFF 후 새 색상 ON
    ↓
LPIT CH0 정지
    ↓
TIF0 Clear
    ↓
새 TVAL 기록
    ↓
LPIT CH0 재시작
```

---

## 점멸 시간 계산과 실제 보이는 주기

### 기본식

\[
T=\frac{N}{f}
\]

- T: Timeout 시간
- N: Count
- f: LPIT Functional Clock

역산:

\[
N=fT
\]

### LPIT 40 MHz

\[
1Tick=1/40,000,000=25ns
\]

#### 1000 ms

\[
40,000,000\times1=40,000,000
\]

#### 500 ms

\[
40,000,000\times0.5=20,000,000
\]

#### 100 ms

\[
40,000,000\times0.1=4,000,000
\]

#### 1 ms

\[
40,000,000\times0.001=40,000
\]

### Toggle 간격과 전체 LED 주기

LPIT Timeout마다 LED를 Toggle한다.

```text
ON
1초 후 OFF
1초 후 ON
```

따라서:

| Mode | Toggle 간격 | ON→다시 ON 전체 주기 |
|---:|---:|---:|
| 0 | 1000 ms | 2000 ms |
| 1 | 500 ms | 1000 ms |
| 2 | 100 ms | 200 ms |

휴대전화 Stopwatch로 ON→ON을 측정하면 TVAL 계산값의 2배가 나오는 것이 정상이다.

### 실제 오차 원인

- Crystal 주파수 허용오차
- 온도 변화
- PLL이 기준 Clock 오차를 따라감
- Polling 처리 지연
- GPIO Write 지연
- 사람 반응시간
- Debugger Halt

현재 Count는 모두 정수로 정확히 표현되므로 Count 양자화 오차는 없다.

---

## 전원 인가부터 LED Toggle까지 전체 실행 순서

### 전원·부팅

```text
전원 인가
    ↓
Power-On Reset
    ↓
내부 FIRC 기동
    ↓
CPU Reset Handler
    ↓
Stack/데이터/BSS/Vector 초기화
    ↓
main()
```

### Watchdog

학습 예제는 Watchdog Refresh 구조를 구현하지 않기 때문에 비활성화한다.

```c
IP_WDOG->CNT = unlock key;
IP_WDOG->TOVAL = timeout;
IP_WDOG->CS = disable configuration;
```

실제품에서는 Watchdog을 단순 Disable하지 않고 Task Alive와 시스템 상태를 검증한 뒤 제한된 위치에서 Refresh해야 한다.

### SOSC

```text
SOSCDIV 설정
SOSCCFG 설정
SOSCEN=1
SOSCVLD 대기
```

Y3 기반 8 MHz Clock이 유효해진다.

### SPLL

```text
SPLL Disable
SPLLDIV 설정
SPLLCFG 설정
SPLLEN=1
SPLLVLD 대기
```

160 MHz SPLL Clock이 준비된다.

### RUN Clock 전환

```text
RCCR:
SCS=6
DIVCORE=1
DIVBUS=1
DIVSLOW=2
```

CSR에서 SCS=6을 확인한다.

### PORT/GPIO

- PORTC/D Clock Gate Enable
- PTC12 Input + GPIO MUX + PFE
- LED Output Latch High Preload
- PTD0/15/16 Output
- GPIO MUX

### LPIT

- PCC CGC=0
- PCS=6
- CGC=1
- M_CEN=1
- 4 Peripheral Clock 대기
- Flag Clear
- CH0 TVAL=40M
- CH1 TVAL=40k
- T_EN=1

### Main Loop

```text
CH1 TIF?
  Yes → Clear → 1 ms Service → Debounce → Mode 변경 가능

CH0 TIF?
  Yes → Clear → LED Toggle

반복
```

---

## 디버거 관찰 방법

### Watch 변수

```text
g_blinkMode
g_currentBlinkTicks
g_lpitCh0TimeoutCount
g_lpitCh1TimeoutCount
g_buttonPressCount
g_millisecondTick
g_activeLedMask
```

### SCG

확인:

```text
IP_SCG->SOSCCSR
IP_SCG->SOSCCFG
IP_SCG->SOSCDIV
IP_SCG->SPLLCSR
IP_SCG->SPLLCFG
IP_SCG->SPLLDIV
IP_SCG->RCCR
IP_SCG->CSR
```

예상 핵심:

```text
SOSCEN=1
SOSCVLD=1
SPLLEN=1
SPLLVLD=1
CSR[SCS]=6
```

버튼을 눌러도 CSR Clock 설정은 바뀌지 않는 것이 정상이다.

### PCC

```text
IP_PCC->PCCn[LPIT_PCC_INDEX]
```

예상:

```text
PCS=6
CGC=1
```

### LPIT

```text
IP_LPIT0->MCR
IP_LPIT0->MSR
IP_LPIT0->TMR[0].TVAL
IP_LPIT0->TMR[0].CVAL
IP_LPIT0->TMR[0].TCTRL
IP_LPIT0->TMR[1].TVAL
IP_LPIT0->TMR[1].CVAL
```

Mode별 CH0 TVAL:

```text
0: 40,000,000
1: 20,000,000
2: 4,000,000
```

CH1 TVAL:

```text
40,000
```

### GPIO

```text
IP_PTC->PDIR
IP_PTD->PDOR
IP_PTD->PDDR
IP_PORTC->PCR[12]
IP_PORTD->PCR[0]
IP_PORTD->PCR[15]
IP_PORTD->PCR[16]
```

예상:

| 상태 | 값 |
|---|---|
| SW2 Released | PDIR[12]=0 |
| SW2 Pressed | PDIR[12]=1 |
| Blue ON | PDOR[0]=0 |
| Blue OFF | PDOR[0]=1 |
| Red ON | PDOR[15]=0 |
| Green ON | PDOR[16]=0 |

### Breakpoint 주의

`DBG_EN=0`이므로 Breakpoint에서 CPU가 Halt되면 LPIT도 정지한다. CVAL이 멈춘 것은 오류가 아니다.

---

## 필수 변형 실습과 확장 실습

### 필수 변형

1. Mode 순서를 `1000→100→500 ms`로 변경
2. RGB 색상 순서를 변경
3. Debounce를 10/20/50 ms로 바꿔 체감 비교
4. 버튼 Release Event에서도 별도 동작 추가
5. CH0 TVAL을 디버거에서 직접 변경하고 적용 시점 확인
6. Channel Disable 없이 TVAL만 바꿨을 때와 Disable/Enable 방식 비교
7. `DBG_EN=0/1`에서 Breakpoint 중 CVAL 비교

### 확장 실습

1. LPIT Polling을 Interrupt 방식으로 전환
2. CH0 Interrupt에서 LED Toggle
3. Main Loop Idle Count로 CPU 여유 관찰
4. FIRC 기반 LPIT와 SOSC/SPLL 기반 LPIT의 시간 오차 비교
5. Clock Source 전환 실패 Timeout 추가
6. SOSCVLD/SPLLVLD가 일정 시간 안에 Set되지 않으면 FIRC로 Fallback
7. LPIT Trigger로 ADC Hardware Conversion 시작
8. Mode 10 Trigger Accumulator 실습
9. Input Capture로 외부 Event 시간 측정
10. Low-power Mode와 DOZE_EN 동작 확인

---

## 학습 확인 문제

1. FIRC와 SOSC의 가장 큰 Hardware 차이는 무엇인가?
2. 외부 Crystal인데 사용자가 별도 연결하지 않은 이유는 무엇인가?
3. PTB7이 EXTAL과 LPI2C를 모두 지원하지만 현재 EVB에서 LPI2C로 쓰기 어려운 이유는 무엇인가?
4. `EREFS=0`과 `EREFS=1`의 차이는 무엇인가?
5. RANGE가 최종 Clock 주파수를 설정하는 값이 아닌 이유는 무엇인가?
6. HGO=1의 장점과 Trade-off는 무엇인가?
7. PLL의 VCO는 무엇이며 8 MHz와 어떤 관계를 갖는가?
8. `MULT=24`가 ×40인 이유는 무엇인가?
9. VCO 320 MHz가 SPLL 160 MHz가 되는 이유는 무엇인가?
10. CORE/SYS/BUS/FLASH Clock을 분리하는 이유는 무엇인가?
11. CPU 80 MHz와 Bus 40 MHz가 어떻게 Register Transaction을 처리하는가?
12. Interface Clock과 Functional Clock을 LPIT 예로 설명하라.
13. PCC CGC, MCR M_CEN, TCTRL T_EN의 차이를 설명하라.
14. `M_CEN=1` 후 왜 4 Peripheral Clock을 기다리는가?
15. `TVAL`, `CVAL`, `TCTRL`, `MSR`의 역할을 설명하라.
16. W1C Register에 `|=`를 사용하면 왜 다른 Flag가 지워질 수 있는가?
17. CHAIN=1이면 Counter는 무엇을 기준으로 감소하는가?
18. Mode 00과 Mode 10의 차이는 무엇인가?
19. Dual 16-bit Mode가 독립 Timer 두 개가 아닌 이유는 무엇인가?
20. Toggle 1초인데 ON→ON이 2초인 이유는 무엇인가?
21. Hardware RC/PFE와 Software Debounce의 차이는 무엇인가?
22. Cooperative Super Loop에서 Blocking Delay가 왜 문제인가?

---

## 부록 A. 과제 코드 한 줄과 학습 개념의 대응표

| 코드 또는 설정 | 직접 결과 | 반드시 연결해서 이해할 개념 |
|---|---|---|
| `SOSCCFG = 0x24` | 외부 Crystal Mode 설정 | EREFS, RANGE, HGO, Analog Oscillator Loop |
| `SOSCCSR[SOSCEN]=1` | SOSC 발진 요청 | 발진 시작시간, SOSCVLD, 무한 대기 위험 |
| `SPLLCFG = 0x00180000` | PREDIV ÷1, MULT ×40 | Encoding, VCO, PLL Feedback |
| `SPLLCSR[SPLLEN]=1` | SPLL Enable | 설정 중 Disable 필요, Lock/Valid 대기 |
| `RCCR[SCS]=6` | System Clock을 SPLL로 전환 | Control vs Status, Safe Clock Switch |
| `DIVCORE=1` | Core/System 80 MHz | Field+1 Encoding, CPU Clock |
| `DIVBUS=1` | Bus 40 MHz | Bus Handshake, Wait State, Peripheral Interface |
| `DIVSLOW=2` | Flash 약 26.67 MHz | Flash Timing 한계, Wait State |
| `SPLLDIV2=/4` | Peripheral용 40 MHz 생성 | System Clock과 Functional Clock 분리 |
| `PCC[PCS]=6` | LPIT Source 선택 | Clock MUX, 허용된 Clock Source |
| `PCC[CGC]=1` | LPIT Clock Gate Enable | Dynamic Power, Gate와 Reset 차이 |
| `MCR[M_CEN]=1` | LPIT 내부 Clock 활성 | Module-level Enable, 4 Clock Synchronization |
| `TVAL=40,000,000` | 약 1초 기준값 | `N=fT`, Timer Resolution |
| `TCTRL=1` | 32-bit Periodic Channel 시작 | T_EN, MODE, Trigger Control Default |
| `CVAL` Read | 현재 남은 Count 확인 | Read-only Status, Debug Halt 영향 |
| `MSR[TIF0]` Poll | Timeout Event 확인 | Polling, Hardware Flag |
| `MSR=TIF0_MASK` | Flag Clear | W1C, 직접 Write, RMW 위험 |
| `PTOR=LED_MASK` | LED 출력 반전 | Active-Low, Atomic Set/Clear/Toggle Register |
| LPIT CH1 1 ms | Button Sampling 기준 생성 | Non-blocking Debounce, Tick 손실 가능성 |
| `g_blinkMode` | 색상·주기 상태 관리 | Application State Machine |

---

## 부록 B. 이 과제를 완료했다고 판단하는 기준

### 기능 기준

- Reset 후 Blue LED가 1000 ms 간격으로 Toggle된다.
- SW2 1회 Press마다 Mode가 정확히 한 단계만 이동한다.
- Mode 0→1→2→0 순환이 반복된다.
- 색상과 TVAL이 같은 Mode Table을 따라 변경된다.
- Button을 길게 누르고 있어도 Mode가 반복 증가하지 않는다.

### Register 기준

- `SCG_CSR[SCS] = 6`
- `SCG_CSR[DIVCORE]`, `DIVBUS`, `DIVSLOW`가 요청값과 일치
- `PCC_LPIT[PCS] = 6`, `CGC = 1`
- `LPIT_MCR[M_CEN] = 1`
- `TCTRL0[T_EN] = 1`, `MODE = 0`
- Mode별 `TVAL = 40,000,000 / 20,000,000 / 4,000,000`
- `CVAL`이 감소하고 Timeout 후 Reload됨
- `TIF0`가 Timeout에서 Set되고 Software Write 후 Clear됨

### 설명 기준

다음 질문에 자신의 말로 답할 수 있어야 한다.

1. Reset 직후 CPU가 Y3가 아닌 FIRC로 시작하는 이유
2. 외부 Crystal과 MCU 내부 Oscillator Driver가 합쳐져 SOSC를 만드는 과정
3. 8 MHz가 PLL 내부 VCO 320 MHz의 기준이 되는 과정
4. CPU 80 MHz, Bus 40 MHz, Flash 26.67 MHz를 나누는 이유
5. Interface Clock과 Functional Clock의 차이
6. PCC CGC, LPIT M_CEN, Channel T_EN의 차이
7. TVAL과 CVAL의 차이
8. Timeout Flag를 W1C로 Clear하는 이유
9. `|=`가 W1C에서 다른 Flag를 지울 수 있는 이유
10. Toggle 간격이 1초일 때 ON→ON 전체 주기가 2초인 이유

### 검증 기준

- Debugger Watch에서 Control Register와 Status Register를 구분해 기록한다.
- Stopwatch 측정에서 Toggle 간격인지 전체 LED Period인지 명시한다.
- 측정값과 계산값의 오차율을 기록한다.
- 예상과 다를 때 Clock Source→Divider→PCC→LPIT→GPIO 순서로 추적한다.

---

## 부록 C. 추가 학습으로 확장할 수 있는 주제

이 항목들은 현재 Polling 과제에서 직접 구현하지 않지만, 현재 코드와 직접 연결된다.

### LPIT Interrupt

```text
Polling:
CPU가 계속 TIF를 확인

Interrupt:
TIF 발생 → NVIC → ISR 자동 진입
```

확장 시 `MIER`, NVIC Enable/Priority, Vector Table, ISR Flag Clear를 학습한다.

### DMA와 Hardware Trigger

LPIT Timeout을 TRGMUX/DMAMUX를 통해 ADC 또는 DMA Request로 연결하면 CPU가 매 주기 Register를 쓰지 않아도 Hardware Pipeline을 만들 수 있다.

```text
LPIT → ADC Trigger → Conversion Complete → DMA → SRAM
```

### Low-power와 Doze

현재 코드는 RUN Mode만 사용한다. `DOZE_EN`, Stop/VLPR/VLPS에서 어떤 Clock Source와 Peripheral이 계속 동작하는지 비교하면 저전력 설계로 확장된다.

### Clock Monitor와 Fail-safe

SOSC 발진 실패, SPLL Lock 상실, Clock Monitor Event 발생 시 다음을 설계할 수 있다.

```text
Timeout 없는 무한 대기 제거
대체 FIRC 유지
오류 상태 기록
안전 상태 또는 Reset
```

### Clock Output 측정

SCG CLKOUT 또는 Pin MUX로 허용되는 Clock을 외부 Pin에 출력하고 Oscilloscope/Frequency Counter로 측정하면 계산한 Clock Tree를 물리적으로 검증할 수 있다. Pin, Divider, 최대 출력 주파수, Signal Integrity를 함께 검토해야 한다.

### Jitter, Drift, Accuracy

- Jitter: 짧은 시간 범위에서 Edge 위치가 흔들리는 현상
- Drift: 온도·시간에 따라 평균 주파수가 서서히 변하는 현상
- Accuracy: 목표 주파수와 실제 평균 주파수의 차이

FIRC와 Crystal의 차이를 실제 Timer 오차와 연결해 분석할 수 있다.

---

## 미검증 항목

- 현재 코드의 Build 성공 여부
- 실제 S32K144EVB-Q100에서의 실행 여부
- `SCG->CSR`, `PCCn[LPIT]`, LPIT `TVAL/CVAL/MSR/TCTRL`의 실제 Register 값
- 휴대전화 Stopwatch 측정값과 오차율
- Board 실물 Revision, MCU 전체 Part Number와 Mask Set
- 최신 Reference Manual과 현재 RTD Header의 Field별 대조

## 실습 요약

버튼으로 변경되는 것은 System Clock이 아니라 LPIT Channel 0의 Load 값이다.
따라서 CORE·BUS·FLASH와 다른 Peripheral Timing은 유지하면서 LED 점멸 주기만
변경한다.
