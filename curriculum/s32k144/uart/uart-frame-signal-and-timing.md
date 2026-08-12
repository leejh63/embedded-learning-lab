---
title: S32K144 UART Frame, Signal and Timing Fundamentals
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
last_verified: 2026-08-12
---

# S32K144 UART Frame, Signal and Timing Fundamentals

> [!NOTE]
> **Revision / verification boundary**
>
> 이 문서는 Day 7 UART 학습 패키지의 Stage 1과 관련 Q&A를 GitHub 학습 문서 구조에 맞게 재구성한 후보본이다.
> 입력 패키지는 AN5413 Cookbook, S32K144EVB-Q100 회로도, 구 S32K144 Reference Manual 자료를 함께 사용한다.
> 현재 저장소의 S32K144 기준 환경은 S32 Design Studio 3.6.6과
> `S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06`이다.
>
> 따라서 UART의 일반 원리와 현재 실습에서 직접 사용한 설정은 유지하되,
> Register의 최신 bit 정의·전기 한계·Revision별 상세 조건을 이 문서에서 검증 완료로 승격하지 않는다.
> 최신 공식 문서 및 현재 RTD Header 대조는 후속 Register Reference 단계에서 수행한다.

## 1. 문서 목적

이 문서는 `UART_SendChar()`나 `UART_ReceiveChar()` 같은 함수를 보기 전에
**UART wire에서 실제로 무엇이 일어나는지**를 이해하기 위한 문서다.

현재 Day 7 기준은 다음과 같다.

```text
MCU        : S32K144
Peripheral : LPUART1
RX         : PTC6 / ALT2
TX         : PTC7 / ALT2
Format     : 9600 baud, 8-N-1
Method     : Polling
IRQ        : 사용하지 않음
DMA        : 사용하지 않음
```

이 문서를 읽은 뒤 다음 질문에 답할 수 있어야 한다.

- UART와 S32K144의 LPUART1은 무엇이 다른가?
- 왜 TX와 RX를 교차 연결하는가?
- 비동기 통신인데 어떻게 bit 경계를 구분하는가?
- `8-N-1` 한 문자가 실제 wire에서 몇 bit-time을 차지하는가?
- `'1'`이라는 문자가 왜 wire에서는 `0x31`의 D0부터 순서대로 전송되는가?
- Idle, Stop, Data 1이 모두 HIGH일 수 있는데 Receiver는 어떻게 구분하는가?
- UART와 CAN의 bit stuffing은 무엇이 다른가?
- 9600 baud가 왜 960 byte/s 수준의 payload throughput이 되는가?

## 2. UART와 LPUART를 구분한다

`UART`는 비동기 직렬 통신 방식과 기능을 가리키는 일반적인 이름이다.

S32K144에서 실제로 이 기능을 수행하는 하드웨어 Peripheral은 `LPUART`이고,
현재 실습에서는 그 Instance 중 `LPUART1`을 사용한다.

개념적으로:

```text
UART
= 통신 방식 / framing / timing 개념

LPUART1
= S32K144 내부에서 UART 기능을 구현하는 실제 Hardware Peripheral
```

LPUART 내부에는 다음과 같은 하드웨어가 존재한다.

```text
Functional Clock
      ↓
Baud Generator
      ↓
TX / RX State Machine
      ↓
Shift / Data Path
      ↓
Status / Error Logic
      ↓
Interrupt / DMA Request Logic
```

따라서 `UART를 이해한다`는 것은 단순히 문자열 함수를 이해하는 것이 아니라
wire의 신호가 어떻게 LPUART Hardware 상태로 바뀌는지까지 연결하는 것이다.

## 3. Serial 통신의 핵심은 시간 순서다

Parallel 통신에서는 여러 신호선을 동시에 사용해 여러 bit를 표현할 수 있다.

반면 UART TX 한 선에서는 한 시점에 하나의 logic level만 표현되고,
여러 bit는 **시간 순서**로 전송된다.

```text
Parallel
D7 D6 D5 D4 D3 D2 D1 D0
│  │  │  │  │  │  │  │
└── 같은 시점에 여러 선 사용

UART Serial
TX ── Start ─ D0 ─ D1 ─ D2 ─ ... ─ D7 ─ Stop
                         time →
```

그래서 메모리에 저장된 byte 값과 wire에 나타나는 시간 순서를 구분해야 한다.

## 4. Logic 0과 1은 Protocol 기호이고 Pin에는 전압이 존재한다

Software에서는 `0`, `1`을 다루지만 실제 MCU Pin에는 GND를 기준으로 한 전압이 존재한다.

```text
Software / Protocol
0 또는 1

        ↓ GPIO / Pad electrical behavior

Physical Pin
LOW voltage 또는 HIGH voltage
```

중요한 점은 UART라는 Protocol 자체가 `3.3 V UART`라는 전기 규격을 의미하지 않는다는 것이다.

실제 허용 가능한 입력 HIGH/LOW 범위와 출력 전압은 해당 MCU,
I/O voltage domain, Data Sheet 조건으로 판단해야 한다.

따라서 다음을 분리한다.

```text
UART frame 규칙
≠
MCU I/O voltage specification
≠
RS-232 electrical interface
```

TTL/CMOS level UART Pin에 전압 규격이 다른 RS-232 interface를
변환 회로 없이 직접 연결하는 방식은 사용하지 않는다.

## 5. TX, RX, GND의 역할

두 UART endpoint를 연결할 때 기본 구조는 다음과 같다.

```text
Device A                    Device B

A_TX  --------------------> B_RX
A_RX  <-------------------- B_TX
GND   --------------------- GND
```

TX는 자신의 송신 출력이고 RX는 자신의 수신 입력이다.

따라서 일반적으로:

```text
TX ↔ TX
```

가 아니라:

```text
TX → RX
RX ← TX
```

로 교차 연결한다.

GND는 두 장치가 LOW/HIGH 전압을 같은 기준에서 해석할 수 있도록
공통 기준 전위를 제공한다.

## 6. TX/RX 이름은 어느 장치를 기준으로 했는지 확인해야 한다

`TX`와 `RX`라는 이름은 항상 **어느 endpoint의 관점인가**가 중요하다.

예를 들어 S32K144의 `LPUART1_TX`는 S32K144가 보내는 방향이고,
상대 장치에서는 그 신호가 RX 입력으로 들어간다.

```text
S32K144 LPUART1_TX
        ↓
상대 장치 RX

상대 장치 TX
        ↓
S32K144 LPUART1_RX
```

이 원칙은 이후 EVB 회로도의 `UART_TX`, `UART_RX` net label을 읽을 때도 그대로 적용된다.

## 7. UART의 Asynchronous는 Clock이 없다는 뜻이 아니다

UART를 `비동기 통신`이라고 할 때의 의미는:

```text
송신기와 수신기가 Clock을 전혀 사용하지 않는다
```

가 아니다.

정확한 개념은:

```text
TX는 자신의 내부 Clock 사용
RX는 자신의 내부 Clock 사용
별도 Clock wire를 공유하지 않음
```

이다.

SPI처럼 별도의 SCK 신호를 함께 전송하지 않기 때문에
송신기와 수신기는 미리 다음 항목을 맞춘다.

- Baud Rate
- Data Bit 수
- Parity 사용 여부
- Stop Bit 수

현재 실습에서는:

```text
9600 baud
8 data bits
No parity
1 stop bit
```

이다.

## 8. 8-N-1 Frame

`8-N-1`은 다음 의미다.

```text
8 : 8 Data Bits
N : No Parity
1 : 1 Stop Bit
```

기본적인 한 Character Frame은 다음과 같이 이해한다.

```text
Idle    Start   D0 D1 D2 D3 D4 D5 D6 D7   Stop    Idle
 HIGH     LOW                               HIGH     HIGH
───────┐       ┌───────────────────────────┐    ┌────────
       └───────┘                           └────┘
```

시간 슬롯으로 표현하면:

```text
[Start][D0][D1][D2][D3][D4][D5][D6][D7][Stop]
   1     1   1   1   1   1   1   1   1    1
 bit-time each
```

따라서 8-N-1 한 문자는 총 **10 line bit-times**를 사용한다.

## 9. Idle

송신할 문자가 없는 정상적인 UART line은 기본적으로 Idle 상태에 있다.

현재 학습 기준에서 Idle은 HIGH다.

```text
아무 것도 송신하지 않음
→ TX line HIGH
```

하지만 HIGH라고 해서 항상 Idle이라는 뜻은 아니다.

다음도 HIGH일 수 있다.

```text
Data bit = 1
Stop bit
Idle
```

Receiver는 단순히 `HIGH인가?`만 보지 않는다.

```text
현재 Receiver State
+
Frame에서의 시간 위치
+
현재 Sampling 결과
```

를 함께 사용한다.

## 10. Start Bit

Idle HIGH 상태에서 Character가 시작될 때 Start Bit은 LOW다.

```text
Idle = 1
        ↓ falling edge
Start = 0
```

즉 `1 → 0` transition은 Receiver가 새로운 Frame 시작을 찾는 중요한 기준이 된다.

다만 실제 LPUART Receiver가 Start를 검증하는 세부 sampling 과정은
[Clock, Baud, Oversampling and Resynchronization](lpuart-clock-baud-oversampling-and-resynchronization.md)에서 다룬다.

## 11. Data Bit과 LSB First

현재 8-bit UART Data는 D0부터 D7 순으로 전송된다.

예를 들어 터미널에서 문자 `'1'`을 보내면 application byte 값은:

```text
'1'
↓ ASCII
0x31
↓ binary
0011 0001
```

이다.

메모리 표기를 왼쪽에서 오른쪽으로 그대로 wire에 보내는 것이 아니라
D0부터 전송한다.

`0x31`의 bit를 번호로 보면:

```text
D7 D6 D5 D4 D3 D2 D1 D0
 0  0  1  1  0  0  0  1
```

wire의 시간 순서는:

```text
D0 D1 D2 D3 D4 D5 D6 D7
 1  0  0  0  1  1  0  0
```

따라서 전체 8-N-1 Frame은 개념적으로:

```text
Start  D0 D1 D2 D3 D4 D5 D6 D7  Stop
  0     1  0  0  0  1  1  0  0    1
```

이 된다.

## 12. ASCII와 UART는 서로 다른 계층이다

UART Hardware는 `'1'`이 LED ON 명령이라는 사실을 모른다.

계층을 나누면:

```text
사용자 입력
"1"
 ↓
Application interpretation
'1' means LED ON
 ↓
Character encoding
ASCII 0x31
 ↓
UART framing
Start + D0..D7 + Stop
 ↓
Electrical waveform
HIGH / LOW over time
```

LPUART Hardware의 역할은 `0x31`을 정해진 Frame으로 송수신하는 것이다.

`0x31 → LED ON`이라는 의미는 Firmware의 `ProcessCommand()`가 결정한다.

## 13. Stop Bit

8-N-1에서는 Data D7 뒤에 Stop Bit 1개가 존재하고 정상적으로 HIGH가 기대된다.

```text
D7
 ↓
Stop = HIGH
```

Stop slot에서 기대한 HIGH 대신 LOW가 관찰되면
Framing Error와 연결될 수 있다.

중요한 점은 Stop 뒤에 긴 Idle 구간이 반드시 필요한 것은 아니라는 것이다.

```text
Frame A Stop = 1
바로 다음
Frame B Start = 0
```

형태의 back-to-back Character도 가능하다.

## 14. Parity

Parity는 Data Bit의 1 개수에 규칙을 추가하여 단순 오류를 검출하기 위한 방법이다.

현재 Day 7 설정은:

```text
8-N-1
  ↑
No Parity
```

이므로 정상 동작에서 Parity Bit 자체가 Frame에 존재하지 않는다.

Parity를 사용하는 다른 설정에서는 송신기와 수신기의 parity 설정이 맞지 않으면
Parity Error가 의미를 가지지만, 현재 baseline의 주된 경로는 아니다.

## 15. NRZ와 연속 동일 Bit

일반 UART line은 같은 bit 값이 연속되면 level이 계속 유지될 수 있다.

즉 각 bit 경계마다 반드시 edge가 생기는 구조가 아니다.

예를 들어 `0x00`:

```text
Start = 0
D0~D7 = 모두 0

Idle ─┐
      └──────────────────────── LOW
       Start + D0..D7
```

Start 이후 Data까지 긴 LOW가 이어질 수 있다.

`0xFF`는 반대로 Start LOW 이후 Data가 모두 HIGH이므로
Data 영역에서 transition이 매우 적을 수 있다.

이 특성은 수신기의 clock mismatch와 resynchronization을 이해할 때 중요하다.

## 16. UART는 CAN처럼 Data Bit Stuffing을 하지 않는다

일반 UART에서는 Data에 같은 bit가 여러 번 연속된다는 이유로
반대 bit를 자동 삽입하지 않는다.

```text
UART
Start / Data / optional Parity / Stop
→ Data pattern 때문에 반대 bit 자동 삽입하지 않음

CAN
일부 bit 영역에서 연속 동일 bit 제한을 위해 bit stuffing 사용
```

따라서 UART의 `Oversampling`을 CAN의 `Bit Stuffing`과 같은 것으로 보면 안 된다.

```text
Bit Stuffing
= wire에 bit를 추가하는 protocol 동작

Oversampling
= Receiver 내부에서 sampling timing을 더 잘게 사용하는 동작
```

Oversampling은 wire의 Frame 길이를 늘리지 않는다.

## 17. 같은 HIGH/LOW라도 의미가 다른 이유

다음은 모두 같은 HIGH level일 수 있다.

```text
Data 1
Stop
Idle
```

다음도 같은 LOW level일 수 있다.

```text
Start
Data 0
```

그래서 Receiver는 `전압만`으로 구분하지 않는다.

개념적으로:

```text
Line level
   +
현재 Receiver state
   +
Start로부터 경과한 시간
   +
현재 bit index
   =
현재 bit의 의미
```

이다.

이 관점이 이후 Oversampling과 RX State Machine을 이해하는 핵심이다.

## 18. Full Duplex

UART는 TX와 RX가 서로 다른 신호선을 사용하므로
하드웨어적으로 송신과 수신을 동시에 진행할 수 있다.

```text
PTC7 / LPUART1_TX  → 송신
PTC6 / LPUART1_RX  ← 수신
```

예를 들어 CPU가 수신 상태를 확인하는 동안에도
이미 LPUART TX Shift 경로에 들어간 bit 송신은 Hardware가 진행할 수 있다.

단, `Full Duplex Hardware`라는 사실과
Software가 동시에 충분히 빠르게 TX/RX를 처리할 수 있다는 사실은 별개다.

## 19. Bit Time

Baud가 9600이라면 이상적인 한 line bit의 시간은:

```text
Tbit = 1 / 9600
     ≈ 104.1667 us
```

현재 실제 코드의 Baud Generator 설정으로 계산되는 값은 약 9615.38 baud이므로
그 경우의 실제 계산상 bit time은 약 104 us 규모다.

정확한 Baud 생성 계산은 후속 Clock 문서에서 다룬다.

## 20. Character Time

8-N-1 한 문자는:

```text
Start 1
Data  8
Stop  1
-------
Total 10 line bits
```

이므로 9600 baud 기준:

```text
Tchar = 10 / 9600
      ≈ 1.0417 ms
```

이다.

이 값은 단순한 통신 속도 계산뿐 아니라
후속 Polling 학습에서 `다음 Byte가 언제 들어올 수 있는가`를 생각하는 시간 척도가 된다.

## 21. Baud, Bit Rate, Payload Throughput을 구분한다

Baud는 기본적으로 symbol rate다.

현재와 같은 binary NRZ UART에서는 하나의 line symbol이 하나의 binary line bit를 표현하므로
수치상 baud와 line bit/s가 같아 보인다.

하지만 사용자 Data만 보면 Start/Stop overhead가 존재한다.

8-N-1:

```text
전체 line bit = 10
실제 payload  = 8
```

따라서 payload efficiency:

```text
8 / 10 = 0.8 = 80 %
```

9600 baud의 이론적 payload:

```text
9600 line bit/s × 8/10
= 7680 payload bit/s
= 960 payload byte/s
```

이다.

이는 Protocol overhead만 반영한 계산이며
Software 처리 시간, 추가 CR/LF, 명령 문자열 길이 등은 별도다.

## 22. 왜 Baud만 높이면 끝이 아닌가

Baud를 높이면 wire throughput은 증가하지만
bit time과 character time은 짧아진다.

예를 들어 8-N-1의 계산상 Character Time:

```text
9600 baud   → 약 1.0417 ms / char
115200 baud → 약 86.8 us / char
1 Mbaud     → 10 us / char
```

속도가 올라갈수록 다음 요소에 대한 시간 여유가 줄어든다.

- 송수신 Clock 차이
- 신호 rise/fall이 bit time에서 차지하는 비율
- Noise와 line loading
- Software가 새 RX Data를 처리해야 하는 시간
- 상대 장치와 Bridge가 지원하는 속도

따라서 실무적인 Baud 선택은 `가장 큰 숫자`가 아니라
필요한 throughput과 timing margin의 균형 문제다.

## 23. 현재 Day 7 코드와의 연결

현재 코드의 설정은 다음 구조다.

```text
LPUART1
├─ RX : PTC6 / ALT2
├─ TX : PTC7 / ALT2
├─ 9600 baud target
├─ 8 data bits
├─ No parity
├─ 1 stop bit
├─ Polling
├─ No Interrupt
└─ No DMA
```

이 문서에서 설명한 Frame 계층은 이후 다음 흐름으로 연결된다.

```text
Terminal에서 '1' 입력
        ↓
ASCII 0x31
        ↓
UART 8-N-1 Frame
        ↓
PTC6 / LPUART1_RX
        ↓
LPUART RX Hardware
        ↓
DATA Read
        ↓
ProcessCommand('1')
        ↓
Blue LED ON
```

여기서 `DATA Register`, `RDRF`, `TDRE` 등의 세부 Hardware 경로는
후속 UART Data Path / Register 문서에서 분리한다.

## 24. 이 문서에서 의도적으로 다루지 않는 내용

현재 단계에서는 다음을 분리한다.

- LPUART Register별 bit field 전체 분석
- TX Data Buffer와 TX Shift Register 세부 구조
- RX Data Buffer / FIFO 세부 구조
- Blocking / Non-blocking Polling 구현
- Interrupt
- Ring Buffer
- DMA
- Line Command Parser
- Oscilloscope 측정
- Logic Analyzer 측정
- 실제 Noise/Fault Injection
- 실제 Baud mismatch 측정

이번 문서의 역할은 **UART Frame과 wire timing의 공통 기준선**을 만드는 것이다.

## 25. 관련 문서

- [S32K144 EVB LPUART Routing and OpenSDA](s32k144-evb-lpuart-routing-and-opensda.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](lpuart-clock-baud-oversampling-and-resynchronization.md)
- [S32K144 Register Reference](../register-reference/README.md)

## 26. 정리

UART를 이해할 때 먼저 다음 계층을 분리해야 한다.

```text
Application command
        ↓
Byte / ASCII
        ↓
UART Frame
        ↓
Line level over time
        ↓
LPUART Receiver / Transmitter Hardware
        ↓
Register / Software
```

핵심은 다음과 같다.

1. UART는 별도 Clock wire가 없는 비동기 Serial 통신이다.
2. 송신기와 수신기는 각자 내부 Clock을 사용한다.
3. 8-N-1은 Start 1 + Data 8 + Stop 1로 총 10 bit-time이다.
4. Data는 D0부터 전송된다.
5. 같은 HIGH/LOW라도 Frame의 시간 위치와 Receiver State에 따라 의미가 달라진다.
6. UART는 일반적으로 CAN식 Data Bit Stuffing을 하지 않는다.
7. Oversampling은 wire에 bit를 추가하는 기능이 아니다.
8. 9600 baud 8-N-1의 이론적 payload는 약 960 byte/s다.
9. Baud를 높이면 throughput은 증가하지만 timing margin은 줄어든다.

## 27. 참고 자료

입력 학습 패키지에서 사용한 자료:

- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- S32K144EVB-Q100 Schematic Rev.C1
- 입력 패키지가 사용한 구 S32K144 Reference Manual 자료
- S32K1xx Data Sheet Rev.15 식별정보

현재 저장소 후속 검증 기준:

- S32K1xx MCU Family Reference Manual 최신 저장소 기준 Revision
- 현재 설치된 `S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06` Header
- 실제 S32K144EVB-Q100 Board Revision / 회로 구성
