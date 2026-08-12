---
title: S32K144 UART One-Character Command Board Control Lab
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
  code_tested: true
  register_checked: false
  hardware_tested: true
  measured: false
  fault_tested: false
last_verified: 2026-08-12
---

# S32K144 UART One-Character Command Board Control Lab

S32K144EVB-Q100의 `LPUART1`과 PC Virtual COM Port를 이용해
한 글자 command를 수신하고 `PTD0` Blue LED를 제어한다.

현재 `examples/s32k144/uart-command-board-control/main.c`는
사용자가 실제 Build, Flash/Run 및 Board 기능 동작을 확인한 기준 코드다.

이번 Lab은 **실제 검증된 one-character baseline**과
**아직 Target 미검증인 line-command 추가 과제**를 명확히 분리한다.

## 관련 문서

- [UART Frame, Signal and Timing Fundamentals](../../curriculum/s32k144/uart/uart-frame-signal-and-timing.md)
- [S32K144 EVB LPUART Routing and OpenSDA](../../curriculum/s32k144/uart/s32k144-evb-lpuart-routing-and-opensda.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](../../curriculum/s32k144/uart/lpuart-clock-baud-oversampling-and-resynchronization.md)
- [LPUART TX/RX Data Path and Status Semantics](../../curriculum/s32k144/uart/lpuart-tx-rx-data-path-and-status.md)
- [LPUART Polling and Error Handling](../../curriculum/s32k144/uart/lpuart-polling-and-error-handling.md)
- [LPUART FIFO, Interrupt and Ring Buffer](../../curriculum/s32k144/uart/lpuart-fifo-interrupt-and-ring-buffer.md)
- [LPUART DMA Integration and Buffering](../../curriculum/s32k144/uart/lpuart-dma-integration-and-buffering.md)
- [UART Command and Line Parser](../../curriculum/s32k144/uart/uart-command-and-line-parser.md)
- [LPUART BAUD / CTRL Register Reference](../../curriculum/s32k144/register-reference/lpuart-baud-control-registers.md)
- [LPUART STAT / DATA / FIFO / WATER Register Reference](../../curriculum/s32k144/register-reference/lpuart-status-data-fifo-registers.md)
- [실행 코드](../../examples/s32k144/uart-command-board-control/main.c)
- [Example 설명](../../examples/s32k144/uart-command-board-control/README.md)

---

## 1. 실습 목표

실습 후 다음을 설명할 수 있어야 한다.

1. PC Terminal의 한 글자 입력이 OpenSDA를 거쳐 `LPUART1_RX`로 들어오는 경로
2. `PTC6 / ALT2`가 RX, `PTC7 / ALT2`가 TX인 이유
3. `SOSC 8 MHz → SOSCDIV2 /1 → LPUART1` Functional Clock 경로
4. `OSR field=15 → actual 16x`, `SBR=52`의 Baud 계산
5. 8-N-1에서 한 Character가 10 line bits인 이유
6. `TDRE`와 `TC`의 차이
7. `RDRF`와 `DATA Read`의 관계
8. `DATA Write`와 `DATA Read`가 같은 storage read-back이 아닌 이유
9. Blocking Polling이 CPU control flow에 미치는 영향
10. `1/0/t/s/h`를 Application command로 해석하는 구조
11. Active-Low Blue LED에서 `1 command → GPIO LOW → LED ON`이 되는 이유
12. `s` command가 optical feedback이 아니라 logical output state를 보고한다는 점
13. 현재 RTD Header와 Cookbook symbol이 다를 수 있는 이유
14. 실제 verified baseline과 IRQ/DMA/Line Parser candidate를 구분하는 방법

---

## 2. 대상 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| UART Peripheral | LPUART1 |
| RX | PTC6 / ALT2 |
| TX | PTC7 / ALT2 |
| UART Clock | SOSC 8 MHz → SOSCDIV2 /1 |
| Baud target | 9600 |
| Calculated Baud | 약 9615.38 |
| Format | 8-N-1 |
| Transfer service | Blocking Polling |
| Interrupt | 사용 안 함 |
| DMA | 사용 안 함 |
| FIFO | baseline에서 사용 안 함 |
| Blue LED | PTD0 / Active-Low |

---

## 3. PC와 Board의 통신 경로

```text
PC Terminal
    ↓
Virtual COM Port
    ↓
USB
    ↓
OpenSDA MCU
    ↓
Logic-level UART
    ↓
PTC6 / PTC7
    ↓
S32K144 LPUART1
```

PC↔OpenSDA 구간은 USB이고,
OpenSDA↔S32K144 구간은 UART다.

---

## 4. Pin

```text
PTC6 / ALT2
→ LPUART1_RX

PTC7 / ALT2
→ LPUART1_TX

PTD0 / GPIO
→ Blue LED
```

현재 source:

```c
#define UART1_RX_PIN  (6u)
#define UART1_TX_PIN  (7u)
#define UART1_PIN_MUX (2u)

#define BLUE_LED_PIN  (0u)
#define GPIO_PIN_MUX  (1u)
```

이다.

---

## 5. Clock

현재 코드:

```text
Y3 8 MHz
    ↓
SOSC
    ↓
SOSCDIV2 /1
    ↓
8 MHz
    ↓
PCC LPUART1 PCS=1
    ↓
LPUART1
```

UART Baud Generator의 기준은 CPU Core Clock이 아니라
현재 선택된 LPUART Functional Clock이다.

---

## 6. Baud 계산

```text
Functional Clock = 8,000,000 Hz
OSR field        = 15
Actual OSR       = 16
SBR              = 52
```

```text
Baud
= 8,000,000 / (16 × 52)
≈ 9615.38 baud
```

Target 9600 대비 계산 오차는 약 +0.16%다.

실제 waveform 측정값은 이번 Lab 범위에서 기록하지 않는다.

---

## 7. UART Format

```text
9600
8 Data Bits
No Parity
1 Stop Bit
```

즉 8-N-1이다.

한 Character:

```text
Start 1
Data  8
Stop  1
-------
Total 10 line bits
```

목표 9600 baud에서 약 1.0417 ms/character 규모다.

---

## 8. UART Initialization

현재 source의 핵심 순서:

```text
1. LPUART1 PCC Clock Gate Disable
2. PCS = SOSCDIV2
3. CGC Enable
4. CTRL = 0
5. BAUD.OSR / SBR 설정
6. CTRL.TE / RE Enable
```

현재 code는 raw hex 대신 macro를 사용한다.

---

## 9. Current Header Compatibility

현재 source가 사용하는 Header:

```text
S32K144_GPIO.h
S32K144_PORT.h
S32K144_PCC.h
S32K144_SCG.h
S32K144_LPUART.h
S32K144_WDOG.h
```

주요 instance:

```text
IP_WDOG
IP_SCG
IP_PCC
IP_PORTC
IP_PORTD
IP_PTD
IP_LPUART1
```

Cookbook symbol/API와 다를 수 있으므로
현재 compiler/header를 기준으로 한다.

---

## 10. Macro Fallback

현재 source는 가능하면 공식 Header macro를 사용하고
없을 경우 제한된 local fallback을 둔다.

현재 fallback으로 보존된 핵심:

```text
BAUD.OSR [28:24]
BAUD.SBR [12:0]
CTRL.TE bit19
CTRL.RE bit18
STAT.TDRE bit23
STAT.RDRF bit21
STAT.OR bit19
```

이것은 모든 LPUART field를 local macro로 재정의하라는 의미가 아니다.

---

## 11. Blocking TX

```text
UART_SendChar()
    ↓
TDRE == 1?
    ↓
DATA Write
```

이다.

`TDRE=1`은 다음 data를 공급할 수 있다는 의미이며
physical transmission complete를 뜻하지 않는다.

---

## 12. Blocking RX

```text
UART_ReceiveChar()
    ↓
STAT snapshot
    ↓
RDRF?
    ↓
DATA Read
```

입력이 없으면 CPU는 Busy Wait한다.

---

## 13. `DATA` Direction

```text
DATA Write
→ TX Data Buffer / FIFO

DATA Read
→ RX Data Buffer / FIFO
```

따라서 같은 주소라도 일반 RAM처럼
방금 write한 값을 read-back하는 저장소로 보지 않는다.

---

## 14. OR 처리

현재 source는 receive loop에서 `STAT` snapshot을 읽고:

```text
RDRF
OR
```

를 확인한다.

현재 baseline에서 OR가 보이면 W1C clear를 수행한다.

`STAT`는 mixed semantic register이므로 이 write pattern을
모든 future configuration에 그대로 일반화하지 않는다.

---

## 15. Blue LED Active-Low

```text
PTD0 LOW
→ ON

PTD0 HIGH
→ OFF
```

이다.

따라서 command:

```text
'1' → ON
```

은:

```text
GPIO logic 1
```

이라는 뜻이 아니다.

---

## 16. LED OFF Preload

Current code:

```text
PSOR write
→ PTD0 output latch HIGH
→ LED OFF 상태 preload
```

한 뒤 PDDR output을 설정한다.

부팅 순간 Active-Low LED가 불필요하게 켜지는 가능성을 줄이는 의도다.

---

## 17. Command 표

| 입력 | 동작 | 응답 |
|---|---|---|
| `1` | Blue LED ON | `LED ON` |
| `0` | Blue LED OFF | `LED OFF` |
| `t` / `T` | Toggle | 현재 상태에 따라 `LED ON/OFF` |
| `s` / `S` | Logical LED state | `LED STATE: ON/OFF` |
| `h` / `H` | Help | Command Help |
| 기타 | Unknown | `UNKNOWN COMMAND` |

CR/LF는 command로 처리하지 않는다.

---

## 18. 전체 실행 순서

```text
Reset / Startup
    ↓
WDOG_Disable()
    ↓
SOSC_Init_8MHz()
    ↓
PORT_Init()
    ↓
LPUART1_Init()
    ↓
BlueLED_Off()
    ↓
Startup Message
    ↓
PrintHelp()
    ↓
"> "
    ↓
UART_ReceiveChar()
    ↓
CR/LF?
 ┌──┴──┐
Yes   No
│      │
continue
       ↓
Firmware Echo
       ↓
ProcessCommand()
       ↓
Response
       ↓
Next Prompt
```

---

## 19. 예시 Terminal 출력

```text
> 1
LED ON

> s
LED STATE: ON

> t
LED OFF

> h
===== COMMAND HELP =====
1 : Blue LED ON
0 : Blue LED OFF
t : Blue LED Toggle
s : Show LED State
h : Help
========================
```

실제 Terminal line ending/local echo 설정에 따라 화면 모양은 달라질 수 있다.

---

## 20. Terminal 설정

권장 baseline:

| 항목 | 값 |
|---|---|
| Baud | 9600 |
| Data | 8 |
| Parity | None |
| Stop | 1 |
| Local Echo | OFF 권장 |

현재 one-character command에서는 Enter 없이 key 입력을 즉시 전송하는 Terminal 설정이면
한 글자 command 동작을 더 직접 확인할 수 있다.

Enter가 CR/LF를 추가해도 firmware가 이를 ignore한다.

---

## 21. 현재 검증 결과

| 항목 | 상태 |
|---|---|
| Compile / Link | PASS |
| Flash / Run | PASS |
| PC ↔ UART command path | PASS |
| `1` LED ON | PASS |
| `0` LED OFF | PASS |
| `t` Toggle | PASS |
| `s` Logical State | PASS |
| `h` Help | PASS |
| Blocking Polling | PASS |
| Interrupt | Not implemented |
| DMA | Not implemented |
| FIFO | Not enabled in baseline |
| Line parser target integration | Not implemented |
| Register snapshot | Pending |
| Hardware measurement | 제외 / 미실측 |
| Fault test | 제외 / 미실시 |

---

## 22. 검증 상태를 과장하지 않는다

현재 PASS가 의미하는 것:

```text
실제 code가 compile/link됨
Board에서 command 기능이 동작함
```

이다.

다음을 자동으로 의미하지 않는다.

```text
모든 LPUART field 최신 RM 검증 완료
실제 Baud waveform 측정 완료
Noise/FE/PF fault test 완료
IRQ/DMA 기능 완료
```

---

# 필수 변형 과제

## 23. 한 글자 명령 기반 Board Control

이 Lab의 실제 verified 변형 과제:

```text
1
0
t
s
h
```

이다.

실행 코드는 Example `main.c`를 사용한다.

---

# 추가 도전 과제

## 24. Line Command

목표:

```text
led on
led off
led toggle
status
```

권장 추가:

```text
help
```

## 25. 2~3시간 구현 범위

이번 추가 과제에서는 다음까지만 구현하면 충분하다.

```text
고정 길이 line buffer
현재 length/index
CR 또는 LF 종료
NUL termination
간단한 문자열 비교
command execute
buffer reset
overflow guard
```

## 26. 권장 Buffer

예:

```c
char line[32];
uint8_t length;
```

이면 최대 command character는 31자다.

## 27. 최소 Parser Flow

```text
RX byte
 ↓
CR/LF?
 ├─ No
 │   ↓
 │ buffer에 저장
 │
 └─ Yes
     ↓
   buffer[length] = '\0'
     ↓
   command compare
     ↓
   execute
     ↓
   length = 0
```

## 28. CRLF 중복 처리

Terminal이 `\r\n`을 보내면
같은 command를 두 번 finalize하지 않도록 처리한다.

최소 구현에서는:

```text
CR에서 finalize
바로 다음 LF는 ignore
```

정도의 policy를 사용할 수 있다.

## 29. Strict Grammar

2~3시간 범위에서는 exact compare가 적절하다.

```text
led on      → valid
LED ON      → unknown
led  on     → unknown
```

복잡한 tokenizer/case folding은 제외한다.

## 30. Overflow

Buffer를 넘은 line을 앞부분만 잘라 valid command로 실행하지 않는다.

간단한 policy:

```text
overflow 발생
→ 현재 line invalid
→ 다음 CR/LF까지 discard 또는 reset
```

를 사용한다.

## 31. Stage 13 심화 Parser

원본 학습 package에는 다음까지 구현한 pure parser candidate가 있다.

```text
32-byte buffer
CR/LF/CRLF
Strict grammar
DROP_UNTIL_EOL
5000 ms timeout
Back-to-back command
Legacy line tokens
Empty line result
```

Host GCC test는 PASS로 기록되어 있다.

하지만 S32K144 target integration은 아직 검증되지 않았다.

따라서 본 Lab의 완료 상태에는 포함하지 않는다.

---

## 32. 후속 확장 순서

권장:

```text
A. one-character baseline 유지
B. fixed-buffer line command
C. non-blocking polling parser
D. RX Interrupt + Software Ring
E. TX Interrupt + Software Ring
F. DMA fixed block
G. DMA ping-pong
```

각 단계는 별도 Build/Board 검증 후 상태를 올린다.

---

## 33. 이번 Lab에서 제외하는 것

사용자 요청에 따라:

```text
Oscilloscope
Logic Analyzer
Hardware Debugging
Register Watch procedure
Fault Injection
Noise/FE/PF deliberate test
Stage 14
```

는 현재 Lab에 넣지 않는다.

---

## 34. 정상 판정 기준

현재 verified baseline:

```text
1 → Blue LED ON + "LED ON"
0 → Blue LED OFF + "LED OFF"
t → LED 상태 반전 + 결과 출력
s → logical output state 출력
h → help 출력
unknown → error response
CR/LF → command로 실행하지 않음
```

이면 기능 PASS로 본다.

---

## 35. 결과 기록

현재 입력 자료에서 확보된 결과:

```text
Build / Link = PASS
Flash / Run  = PASS
Board command control = PASS
```

별도의 측정 결과 문서는 이번 작업에서 만들지 않는다.

---

## 36. 미검증 항목

- 최신 RM의 모든 LPUART field 직접 대조
- 현재 Header 전체 field macro 검증
- LPUART Register Snapshot
- 실제 Baud waveform
- Actual bit-time measurement
- Noise / Framing / Parity fault behavior
- FIFO runtime
- Interrupt runtime
- DMA runtime
- Line parser S32K144 target integration
- Stage 13 integration adapter
