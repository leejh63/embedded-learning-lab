---
title: S32K144 UART One-Character Command Board Control Example
document_type: example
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

# S32K144 UART One-Character Command Board Control Example

S32K144EVB-Q100의 `LPUART1`을 Polling 방식으로 사용해
PC Terminal의 한 글자 command로 `PTD0` Blue LED를 제어하는 예제다.

`main.c`는 사용자가 제공한 **실제 Build/Board 동작 확인 코드**를 기준으로 보존했다.
Stage 12 DMA candidate나 Stage 13 target integration candidate는 이 Example에 섞지 않는다.

## 파일

```text
README.md
main.c
```

## 기능

```text
1 : Blue LED ON
0 : Blue LED OFF
t : Blue LED Toggle
s : Print LED State
h : Help
```

`t/s/h`는 대문자 `T/S/H`도 처리한다.

CR/LF는 command로 처리하지 않는다.

## Hardware

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| UART | LPUART1 |
| RX | PTC6 / ALT2 |
| TX | PTC7 / ALT2 |
| Blue LED | PTD0 / Active-Low |

## UART Clock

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

## UART 설정

| 항목 | 값 |
|---|---|
| Target Baud | 9600 |
| Functional Clock | 8 MHz |
| OSR field | 15 |
| Actual OSR | 16x |
| SBR | 52 |
| Calculated Baud | 약 9615.38 |
| Data | 8-bit |
| Parity | None |
| Stop | 1 |
| RX service | Blocking Polling |
| TX service | Blocking Polling |
| Interrupt | 사용 안 함 |
| DMA | 사용 안 함 |

## Source 구조

```text
main
├─ WDOG_Disable
├─ SOSC_Init_8MHz
├─ PORT_Init
├─ LPUART1_Init
├─ UART_SendChar
├─ UART_SendString
├─ UART_ReceiveChar
├─ BlueLED_On
├─ BlueLED_Off
├─ BlueLED_Toggle
├─ BlueLED_IsOn
├─ PrintHelp
└─ ProcessCommand
```

## Header / Symbol 기준

현재 source:

```c
#include <S32K144_GPIO.h>
#include <S32K144_PORT.h>
#include <S32K144_PCC.h>
#include <S32K144_SCG.h>
#include <S32K144_LPUART.h>
#include <S32K144_WDOG.h>
```

그리고 현재 RTD style의:

```text
IP_PCC
IP_PORTC
IP_PORTD
IP_PTD
IP_SCG
IP_LPUART1
IP_WDOG
```

를 사용한다.

Cookbook의 구 symbol/API와 다를 수 있으므로
Cookbook 코드를 현재 source로 간주하지 않는다.

## Macro Compatibility

현재 source는 공식 Header macro가 존재하면 이를 우선하고,
필요할 때 제한적인 local fallback을 둔다.

예:

```text
OSR
SBR
TE
RE
TDRE
RDRF
OR
```

이 방식으로 `BAUD=0x0F000034`, `CTRL=0x000C0000` 같은 raw literal을
main logic에서 직접 사용하지 않는다.

## TX

```text
TDRE Poll
 ↓
DATA Write
 ↓
TX Buffer / Shift
 ↓
PTC7
```

## RX

```text
STAT Snapshot
 ↓
RDRF?
 ↓
DATA Read
 ↓
Command
```

현재 code는 OR도 확인해 제한된 baseline 조건에서 clear한다.

## Blue LED

Active-Low:

```text
PCOR
→ PTD0 LOW
→ ON

PSOR
→ PTD0 HIGH
→ OFF

PTOR
→ Toggle
```

## 상태 확인

`BlueLED_IsOn()`은:

```text
PDOR[0]
```

output latch를 확인한다.

따라서 `LED STATE`는 optical feedback이 아니라
firmware logical output state다.

## 시작 순서

```text
WDOG Disable
 ↓
SOSC 8 MHz
 ↓
PORT / Pin MUX
 ↓
LPUART1
 ↓
Blue LED OFF
 ↓
Startup Message
 ↓
Help
 ↓
Prompt
 ↓
Command Loop
```

## 검증 상태

```text
Compile / Link        = PASS
Flash / Run           = PASS
One-character UART    = PASS
Blue LED ON/OFF       = PASS
Toggle                = PASS
Status                = PASS
Help                  = PASS

FIFO                   = Not used
Interrupt              = Not implemented
DMA                    = Not implemented
Line-command target    = Not implemented
Register snapshot      = Pending
Measurement            = Not performed in this scope
Fault test             = Not performed in this scope
```

## Stage 13 Parser와의 경계

원본 학습 package에는 Hardware-independent line parser가 별도로 존재하며
Host GCC test는 PASS로 기록되어 있다.

하지만:

```text
Host parser PASS
≠
S32K144 UART integration PASS
```

이다.

따라서 이 Example의 `main.c`에는 line parser를 합치지 않았다.

## 관련 문서

- [UART Command Board Control Lab](../../../labs/s32k144/uart-command-board-control.md)
- [UART Command and Line Parser](../../../curriculum/s32k144/uart/uart-command-and-line-parser.md)
- [UART Frame, Signal and Timing](../../../curriculum/s32k144/uart/uart-frame-signal-and-timing.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](../../../curriculum/s32k144/uart/lpuart-clock-baud-oversampling-and-resynchronization.md)
- [LPUART TX/RX Data Path](../../../curriculum/s32k144/uart/lpuart-tx-rx-data-path-and-status.md)
- [LPUART Polling and Error Handling](../../../curriculum/s32k144/uart/lpuart-polling-and-error-handling.md)
- [LPUART BAUD / CTRL Registers](../../../curriculum/s32k144/register-reference/lpuart-baud-control-registers.md)
- [LPUART STAT / DATA / FIFO / WATER Registers](../../../curriculum/s32k144/register-reference/lpuart-status-data-fifo-registers.md)
