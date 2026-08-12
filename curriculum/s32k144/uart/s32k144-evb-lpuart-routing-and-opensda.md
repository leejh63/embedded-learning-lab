---
title: S32K144 EVB LPUART Routing and OpenSDA
document_type: concept
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
scope: board
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-12
---

# S32K144 EVB LPUART Routing and OpenSDA

> [!NOTE]
> **Board / schematic verification boundary**
>
> 이 문서는 Day 7 UART 학습 패키지의 Stage 2를 GitHub용 Concept 문서로 재구성한 후보본이다.
> 입력 자료는 S32K144EVB-Q100 Schematic Rev.C1을 근거로
> OpenSDA, PTC6/PTC7, UART net, 0 Ω link, level-shift/isolation 경로를 설명한다.
>
> 현재 단계에서는 해당 회로도를 최신 Board Revision과 다시 대조하거나
> 실제 계측을 수행하지 않았다. 따라서 회로 경로 설명은 입력 자료 기반이며
> 최종 schematic verification은 후속 검증 대상으로 유지한다.

## 1. 문서 목적

PC Terminal에서 입력한 한 문자가 S32K144의 `LPUART1_RX`까지 들어오는 경로와,
S32K144가 보낸 문자가 PC의 Virtual COM Port로 돌아가는 경로를 추적한다.

핵심은 다음 두 계층을 혼동하지 않는 것이다.

```text
PC ↔ OpenSDA
= USB

OpenSDA ↔ S32K144
= Logic-level UART
```

현재 실습의 target pin은 다음과 같다.

```text
PTC6 / ALT2 → LPUART1_RX
PTC7 / ALT2 → LPUART1_TX
```

현재 실제 코드도 PORTC Clock을 enable한 뒤 PTC6/PTC7의 `PCR[MUX]`를 ALT2로 설정한다.

## 2. EVB에는 Target MCU와 OpenSDA MCU가 별도로 존재한다

S32K144EVB-Q100에서 PC USB interface를 직접 처리하는 MCU와
학습 대상 S32K144는 같은 MCU가 아니다.

입력 학습 자료의 회로도 추적 기준:

```text
PC
 │ USB
 ▼
OpenSDA MCU
MK20DX128VFM5
 │
 ├─ Debug / SWD 경로
 │
 └─ UART Bridge 경로
        │
        ▼
    S32K144 Target
```

따라서 PC에 보이는 USB Debug / Virtual COM 기능과
S32K144 내부 LPUART Peripheral을 같은 하드웨어로 생각하면 안 된다.

## 3. 전체 통신 경로

PC Terminal에서 S32K144로 문자를 보내는 전체 계층은:

```text
PC Terminal
    ↓
OS Virtual COM Port
    ↓
USB Protocol
    ↓
OpenSDA MCU
    ↓
Logic-level UART TX
    ↓
Board routing
    ↓
PTC6 / LPUART1_RX
    ↓
S32K144 LPUART1
```

반대 방향:

```text
S32K144 LPUART1
    ↓
PTC7 / LPUART1_TX
    ↓
Board routing
    ↓
OpenSDA UART RX
    ↓
OpenSDA MCU
    ↓
USB
    ↓
OS Virtual COM Port
    ↓
PC Terminal
```

즉 사용자는 터미널에서 COM Port를 열지만
S32K144 Pin에서 실제로 흐르는 것은 USB packet이 아니라 UART line signal이다.

## 4. USB 구간과 UART 구간을 분리한다

다음 두 구간은 Protocol이 완전히 다르다.

```text
[PC ↔ OpenSDA]
USB D+ / D-
USB signaling / packet

[OpenSDA ↔ S32K144]
UART TX / RX
Idle / Start / Data / Stop
```

따라서 UART Frame을 확인하는 사고 과정에서
USB D+/D- waveform과 PTC6/PTC7 waveform을 같은 것으로 해석하면 안 된다.

OpenSDA가 두 Protocol 사이의 Bridge 역할을 한다.

## 5. Virtual COM Port의 의미

PC 운영체제에서는 OpenSDA USB interface가 Serial Port처럼 노출될 수 있다.

Application 관점:

```text
Terminal
→ COM Port에 byte write
```

하지만 Board 내부에서는:

```text
USB transfer
→ OpenSDA firmware / bridge
→ UART signal
→ Target LPUART
```

로 변환된다.

따라서 `COM Port로 보낸다`와 `S32K144가 USB Peripheral로 직접 받는다`는 같은 의미가 아니다.

## 6. S32K144 Target Pin

현재 실습에서 사용하는 UART pin은:

| 역할 | MCU Pin | MUX |
|---|---|---|
| LPUART1 RX | PTC6 | ALT2 |
| LPUART1 TX | PTC7 | ALT2 |

실제 코드의 의미는:

```text
PORTC Peripheral Clock enable
        ↓
PTC6 PCR[MUX] = ALT2
PTC7 PCR[MUX] = ALT2
        ↓
External Pad와 LPUART1 내부 신호 연결
```

이다.

PCB가 해당 Pin에 물리적으로 연결되어 있어도
`PCR[MUX]`가 올바르게 설정되지 않으면
Pad와 LPUART1 내부 기능이 연결되지 않는다.

## 7. Pin Capability와 Board Routing은 다른 문제다

MCU 한 Pin에는 여러 Alternate Function이 존재할 수 있다.

개념적으로:

```text
Physical Pad
    │
    ├─ GPIO
    ├─ LPUART
    ├─ Timer
    ├─ CAN
    └─ 기타 Alternate Function
          ↑
       PORT MUX
```

Reference Manual 또는 Pin Multiplexing 자료에서
특정 Pin에 LPUART 기능이 존재한다는 사실은:

```text
MCU가 그 기능을 지원한다
```

는 뜻이다.

하지만:

```text
현재 EVB의 OpenSDA UART가 그 Pin에 PCB로 연결되어 있다
```

는 뜻은 아니다.

따라서 항상 두 조건을 따로 확인한다.

```text
1. MCU Pin MUX capability
2. 실제 Board schematic / PCB routing
```

## 8. PTC6 / LPUART1_RX 경로

입력 패키지가 사용한 Schematic 추적에서는
Target RX 경로가 PTC6와 연결된다.

개념 경로:

```text
OpenSDA UART TX
      ↓
Level / isolation path
      ↓
UART_RX net
      ↓
R161 0 Ω
      ↓
PTC6
      ↓ ALT2
LPUART1_RX
```

여기서 `UART_RX`라는 net 이름은 회로도의 naming 관점과
Target의 RX 방향을 함께 확인하면서 읽어야 한다.

핵심은 실제 Target endpoint에서:

```text
PTC6 = LPUART1_RX
```

라는 것이다.

## 9. PTC7 / LPUART1_TX 경로

반대 방향의 입력 패키지 Schematic 추적:

```text
LPUART1_TX
      ↓ ALT2
PTC7
      ↓
R162 0 Ω
      ↓
UART_TX net
      ↓
Level / isolation path
      ↓
OpenSDA UART RX
```

따라서 S32K144가 `DATA`에 송신 값을 넣고
LPUART TX Hardware가 Frame 전송을 시작하면
wire 출력은 PTC7 쪽으로 나타난다.

## 10. R161 / R162 0 Ω Link

입력 자료에서는 UART 경로에 `R161`, `R162` 0 Ω series/isolation link가 포함되어 있다.

0 Ω resistor는 정상 조립에서는 거의 배선처럼 사용될 수 있지만
설계상 다음 용도가 있을 수 있다.

- 회로 path를 쉽게 분리
- Board variant 구성
- 신호 추적 지점 제공
- 외부 장치 연결 시 onboard path 분리
- 회로 수정 / rework 편의

중요한 점은 `0 Ω이므로 아무 의미가 없다`가 아니라
**정상 동작에서는 연결점이지만 필요 시 분리 가능한 설계 요소**로 보는 것이다.

## 11. TX/RX Net 이름은 기준 주체를 확인한다

회로도에서 `UART_TX`, `UART_RX`라는 이름만 보고
무조건 신호 방향을 결론내리면 안 된다.

예를 들어:

```text
Target TX
→ OpenSDA RX
```

이므로 같은 net을 어느 블록에서 바라보느냐에 따라
TX 또는 RX로 설명될 수 있다.

확인 순서는 다음이 안전하다.

```text
1. 실제 MCU Pin function 확인
2. Net label 따라가기
3. Series component 통과 확인
4. Level shifter / isolation block 확인
5. 반대 endpoint의 Pin direction 확인
```

이 순서를 사용하면 회로도 화살표나 net 이름 하나만 보고
방향을 잘못 해석할 가능성을 줄일 수 있다.

## 12. Level Shifter의 역할

입력 패키지는 OpenSDA와 Target 사이에
I/O voltage domain을 맞추기 위한 level-shift/isolation stage가 존재하는 것으로 설명한다.

Level Shifter의 역할은 전기적 logic level 호환이다.

```text
Target-side logic voltage
        ↕
Level Shifter
        ↕
OpenSDA-side logic voltage
```

Level Shifter가 바꾸지 않는 것:

- Baud Rate
- ASCII 값
- D0~D7 순서
- Start / Stop 구조
- UART Command 의미

즉:

```text
전압 호환
```

과:

```text
Protocol 변환
```

을 구분해야 한다.

입력 자료에는 target I/O voltage compatibility 범위에 대한 설명도 있으나,
정확한 지원 범위와 조건은 최신 Board schematic / component specification 대조 전까지
이 문서에서 확정하지 않는다.

## 13. PCB Routing과 Internal MUX를 함께 만족해야 한다

PC에서 UART를 사용하려면 한쪽만 맞아서는 안 된다.

### Board 측

```text
OpenSDA
→ 실제 PCB trace
→ PTC6 / PTC7
```

### MCU 내부

```text
PTC6 / PTC7 Pad
→ PORT PCR[MUX] = ALT2
→ LPUART1 RX / TX
```

전체:

```text
OpenSDA UART
   ↓
Board routing
   ↓
PTC6 / PTC7 Pad
   ↓
PORT MUX ALT2
   ↓
LPUART1
```

따라서 `Pin에 배선되어 있다`와
`Peripheral 내부까지 연결되어 있다`는 서로 다른 조건이다.

## 14. 대체 LPUART Pin이 있다고 해서 OpenSDA에 연결된 것은 아니다

입력 학습 자료에서는 PTC8/PTC9 등
다른 LPUART 기능 후보 Pin과 현재 EVB routing을 구분한다.

일반 원칙:

```text
Pin MUX Table의 Alternate Function
= MCU capability

EVB schematic의 net connection
= 실제 Board route
```

따라서 다른 Pin에서도 LPUART1 기능을 선택할 수 있다고 해서
현재 OpenSDA Virtual COM 경로가 자동으로 그 Pin으로 이동하지 않는다.

외부 UART Adapter를 별도로 연결하는 경우에는
그때 해당 Pin의 실제 배선과 MUX 설정을 새로 설계해야 한다.

## 15. 외부 USB-UART Adapter를 추가할 때의 Output Contention

외부 USB-UART Adapter의 TX와
Board의 OpenSDA TX가 같은 Target RX net을 동시에 직접 구동하면
두 Output Driver가 서로 반대 logic level을 강제할 가능성이 있다.

개념적으로:

```text
OpenSDA TX ----┐
               ├---- Target RX
External TX ---┘
```

두 TX가 동시에 push-pull output으로 구동하는 상태는 피해야 한다.

따라서 외부 Adapter를 사용할 때는:

```text
onboard path가 어떻게 연결되어 있는가?
0 Ω link를 분리해야 하는가?
OpenSDA 쪽 output이 실제로 drive 중인가?
```

를 먼저 확인해야 한다.

이 문서는 실제 Board 개조 절차까지 정의하지 않으며,
회로도와 Board Revision을 기준으로 별도 판단한다.

## 16. Target MCU가 살아 있어도 PC VCOM 경로는 별개일 수 있다

입력 패키지의 schematic note에서는
USB disconnect 시 OpenSDA Serial Interface가 reset될 수 있는 조건을 언급한다.

이 점에서 다음 두 상태를 구분한다.

```text
S32K144 Target Power / Execution
≠
OpenSDA USB / VCOM Bridge Availability
```

예를 들어 Target이 별도 전원으로 계속 실행 중이라고 해도
PC와 OpenSDA 사이 USB interface가 끊겼다면
Virtual COM 통신 경로가 그대로 유지된다고 단정할 수 없다.

즉:

```text
Firmware가 실행 중
```

과:

```text
PC Terminal ↔ Target UART Bridge가 정상
```

은 별도 조건이다.

## 17. 현재 코드의 Pin 설정과 연결

현재 Day 7 코드에서는:

```c
#define UART1_RX_PIN  (6u)
#define UART1_TX_PIN  (7u)
#define UART1_PIN_MUX (2u)
```

를 사용하고 다음 구조로 설정한다.

```text
PCC PORTC Clock Enable
        ↓
PTC6 PCR[MUX] = ALT2
        ↓
LPUART1_RX

PCC PORTC Clock Enable
        ↓
PTC7 PCR[MUX] = ALT2
        ↓
LPUART1_TX
```

즉 코드와 Board 경로는 다음 계층으로 연결된다.

```text
Firmware PORT MUX
        ↓
MCU internal pin routing
        ↓
PTC6 / PTC7 physical pads
        ↓
EVB UART nets
        ↓
OpenSDA
        ↓
USB Virtual COM
        ↓
PC Terminal
```

## 18. 이 문서에서 의도적으로 제외하는 내용

현재 요청에 따라 다음은 이번 문서 범위에서 제외한다.

- Oscilloscope 측정 절차
- Logic Analyzer 연결 / Decoder 설정
- 실제 Probe 위치 검증
- Hardware waveform capture
- Hardware Debugging 절차
- COM Port 문제 해결 절차
- OpenSDA firmware 문제 해결
- 실제 외부 USB-UART 개조 절차

다만 향후 측정 문서를 만들 때는
USB D+/D-와 Target UART Pin을 구분해야 한다는 개념적 경계는 유지한다.

## 19. 미검증 항목

현재 단계에서 최신 자료로 다시 확인해야 하는 항목:

- 실제 사용 Board의 정확한 Revision
- 입력 패키지가 참조한 Schematic Rev.C1과 현재 Board의 일치 여부
- OpenSDA MCU / firmware 세부 Revision
- Level shifter component의 정확한 동작 조건
- Target I/O voltage compatibility 범위
- R161 / R162의 현재 Board stuffing 상태
- PTC6/PTC7 routing의 최신 schematic 대조

확인되지 않은 항목을 실제 측정 완료 또는 최신 문서 확인 완료로 표현하지 않는다.

## 20. 관련 문서

- [UART Frame, Signal and Timing Fundamentals](uart-frame-signal-and-timing.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](lpuart-clock-baud-oversampling-and-resynchronization.md)
- [S32K144 Register Reference](../register-reference/README.md)

## 21. 정리

현재 EVB의 UART 경로를 이해할 때 핵심은 다음이다.

```text
PC Terminal
    ↓
Virtual COM
    ↓
USB
    ↓
OpenSDA MCU
    ↓
Logic-level UART
    ↓
Board routing / 0 Ω link / level stage
    ↓
PTC6 / PTC7
    ↓
PORT MUX ALT2
    ↓
LPUART1
```

핵심 규칙:

1. USB와 UART는 같은 신호가 아니다.
2. OpenSDA MCU와 Target S32K144는 별개의 MCU다.
3. PTC6는 현재 Target RX, PTC7은 Target TX로 사용한다.
4. Pin MUX capability와 실제 EVB routing은 별도로 확인한다.
5. PCB 연결만 맞아도 안 되고 PORT MUX만 맞아도 안 된다.
6. 0 Ω link는 연결점이면서 분리 가능한 설계 요소다.
7. Level Shifter는 전압 호환을 담당하지 UART Protocol 의미를 바꾸지 않는다.
8. 외부 TX Driver를 기존 OpenSDA TX와 무조건 병렬 연결하지 않는다.
9. Target 실행 상태와 OpenSDA VCOM 상태는 별개의 조건이다.

## 22. 참고 자료

입력 학습 패키지에서 사용한 자료:

- S32K144EVB-Q100 Schematic Rev.C1
- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- 입력 패키지가 사용한 S32K144 Reference Manual 자료

현재 저장소 후속 검증 기준:

- 실제 사용 S32K144EVB-Q100 Board Revision
- 현재 S32K144 Pin MUX / PORT 정의
- 현재 설치 RTD Header
