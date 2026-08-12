---
title: S32K144 UART Command Layer and Fixed-Buffer Line Parser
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

# S32K144 UART Command Layer and Fixed-Buffer Line Parser

> [!NOTE]
> **Verification boundary**
>
> 이 문서는 Day 7 Stage 10A/10B/10C의 Application command 구조와
> Stage 13 Line Command Parser를 GitHub Concept 형태로 재구성한 문서다.
>
> 검증 상태는 세 층으로 분리한다.
>
> ```text
> S32K144 one-character command baseline
> → Build / Board functional PASS
>
> Hardware-independent Stage 13 parser core
> → Host GCC C11 / -Wall -Wextra -Werror PASS
>
> Stage 13 parser ↔ S32K144 UART/LED integration
> → Target Build / Board verification 없음
> ```
>
> 따라서 `led on`, `led off`, `led toggle`, `status`, `help` line-command
> integration을 실제 S32K144 동작 완료 상태로 표현하지 않는다.
>
> 현재 2~3시간 추가 과제 범위에서는 **고정 길이 buffer + CR/LF 종료 +
> 간단한 문자열 비교**까지만 필수 범위로 본다. Stage 13의 overflow recovery,
> timeout, legacy compatibility 등은 심화 설계로 분리한다.
>
> Oscilloscope, Logic Analyzer, Hardware Debugging, Debugger Watch,
> Fault Injection 및 Stage 14 내용은 제외한다.

## 1. 문서 목적

UART Hardware는 `led on`이라는 문자열 명령을 알지 못한다.

Hardware가 전달하는 것은 byte stream이다.

```text
'l'
'e'
'd'
' '
'o'
'n'
'\r'
```

Application software가 이 byte들을 모아:

```text
"led on"
```

이라는 command로 해석한다.

따라서 전체 계층은 다음과 같다.

```text
PC Terminal
    ↓
UART Byte Stream
    ↓
Transport Layer
    ↓
Line Buffer / Parser
    ↓
Command Decoder
    ↓
Application Action
    ↓
GPIO / Blue LED
```

이 문서의 핵심은 **UART Transport와 Application Protocol을 분리**하는 것이다.

---

# Part I. One-Character Command Layer

## 2. 현재 검증된 Command

현재 실제 Board에서 동작 확인된 command:

```text
1 : Blue LED ON
0 : Blue LED OFF
t : Blue LED Toggle
s : LED logical state 출력
h : Help
```

현재 코드는 `t/T`, `s/S`, `h/H`를 함께 허용한다.

## 3. Raw Byte에서 Application Command로

예:

```text
PC가 '1' 입력
        ↓
ASCII 0x31
        ↓
UART 8-N-1 Frame
        ↓
LPUART DATA Read
        ↓
char command = '1'
        ↓
ProcessCommand('1')
        ↓
BlueLED_On()
```

LPUART는 `0x31`이 LED ON이라는 사실을 모른다.

그 의미는 `ProcessCommand()`가 결정한다.

## 4. Command `'1'`과 GPIO Logic `1`은 다르다

다음 둘을 혼동하면 안 된다.

```text
Command character '1'
= ASCII 0x31
= Application meaning: LED ON
```

```text
GPIO PTD0 logic 1
= HIGH
= Active-Low Blue LED에서는 OFF
```

즉:

```text
'1' command
→ GPIO LOW
→ LED ON
```

이다.

## 5. Blue LED와 Active-Low

현재 대상:

```text
Blue LED
→ PTD0
→ Active-Low
```

이다.

```text
PTD0 LOW
→ LED ON

PTD0 HIGH
→ LED OFF
```

Application command 의미와 electrical polarity를 분리한다.

## 6. `BlueLED_On()`

현재 코드:

```text
PCOR write
→ PDOR bit clear
→ PTD0 LOW
→ Blue LED ON
```

이다.

`PCOR`는 command register이므로
현재 코드는 대상 mask를 직접 write한다.

## 7. `BlueLED_Off()`

```text
PSOR write
→ PDOR bit set
→ PTD0 HIGH
→ Blue LED OFF
```

이다.

## 8. `BlueLED_Toggle()`

```text
PTOR write
→ output latch toggle
```

한다.

Application layer는 Active-Low 세부 연산을 직접 하지 않고
helper function을 사용한다.

## 9. `BlueLED_IsOn()`

현재 코드의 state 확인:

```text
PDOR[0] = 0
→ LED logical ON

PDOR[0] = 1
→ LED logical OFF
```

이다.

## 10. `status`가 의미하는 것

현재 `s` command는:

```text
MCU output latch가 어떤 상태를 command하고 있는가
```

를 보고한다.

즉:

```text
PDOR logical state
```

를 기반으로 한다.

이는 실제 LED 광량을 sensor로 측정한 optical feedback이 아니다.

## 11. PDOR는 Optical Feedback이 아니다

가능한 Hardware failure:

```text
LED open
Solder issue
Board fault
```

가 있어도 PDOR는 단지 MCU output latch state를 보여줄 수 있다.

따라서:

```text
LED STATE: ON
```

은:

```text
Firmware logical output command = ON
```

의 의미다.

## 12. PDIR도 LED 광학 상태를 직접 보장하지 않는다

Pin input level을 읽을 수 있더라도
실제 LED가 발광했는지 확인하는 optical sensor와는 다르다.

실제 광학 closed-loop feedback이 필요하면
Photodiode/Phototransistor 등 별도 sensing path가 필요하다.

현재 Day 7 과제에는 포함하지 않는다.

## 13. OFF Preload

현재 코드는 PTD0를 output으로 바꾸기 전에:

```text
PSOR → HIGH preload
```

를 수행한다.

Active-Low LED에서는:

```text
HIGH = OFF
```

이므로 output enable 순간의 불필요한 점등 가능성을 줄이는 의도다.

## 14. GPIO Output Enable

```text
PSOR preload
    ↓
PDDR output
    ↓
PORTD PCR MUX=GPIO
```

구조를 사용한다.

정확한 ordering은 현재 verified source의 구현을 그대로 보존한다.

## 15. Command `'1'`

```text
'1'
→ BlueLED_On()
→ "LED ON\r\n"
```

이다.

## 16. Command `'0'`

```text
'0'
→ BlueLED_Off()
→ "LED OFF\r\n"
```

이다.

## 17. Command `t/T`

```text
t/T
→ BlueLED_Toggle()
→ PDOR logical state 확인
→ "LED ON" 또는 "LED OFF"
```

이다.

## 18. Command `s/S`

```text
s/S
→ BlueLED_IsOn()
→ "LED STATE: ON/OFF"
```

이다.

## 19. Command `h/H`

```text
h/H
→ PrintHelp()
```

이다.

## 20. Unknown Command

위 command에 해당하지 않는 byte는:

```text
UNKNOWN COMMAND
Press 'h' for help.
```

응답으로 처리한다.

## 21. CR / LF Ignore

Terminal에서 Enter를 누르면:

```text
CR
LF
CRLF
```

중 하나가 들어올 수 있다.

현재 one-character baseline에서는:

```c
if ((command == '\r') ||
    (command == '\n'))
{
    continue;
}
```

로 line ending byte 자체를 command로 처리하지 않는다.

## 22. Firmware Echo

현재 baseline:

```text
받은 command byte
→ UART_SendChar(command)
→ CRLF
→ command response
```

구조다.

Terminal의 Local Echo는 별도의 PC-side 기능이다.

## 23. Local Echo와 Firmware Echo

두 기능을 동시에 켜면
입력 문자가 두 번 보일 수 있다.

```text
Terminal Local Echo
+
MCU Firmware Echo
```

이기 때문이다.

현재 코드 주석은 Local Echo OFF를 권장한다.

---

# Part II. Current Header / RTD Compatibility

## 24. Cookbook과 현재 Project Symbol은 다를 수 있다

Cookbook 예제에서:

```text
PCC
PORTC
LPUART1
```

등의 symbol을 사용해도 현재 RTD Header에서는:

```text
IP_PCC
IP_PORTC
IP_LPUART1
```

형태가 존재할 수 있다.

Hardware 의미와 C symbol naming을 분리한다.

## 25. Current Header가 C Interface의 기준이다

실제 Build를 위해 확인할 항목:

```text
S32K144_LPUART.h
IP_LPUART1
PCC_LPUART1_INDEX
BAUD member
CTRL member
STAT member
DATA member
field macro
```

이다.

Cookbook의 C symbol을 그대로 복사하는 것보다
현재 설치 Header를 기준으로 한다.

## 26. Raw Hex 최소화

Cookbook 스타일:

```text
BAUD = 0x0F000034
CTRL = 0x000C0000
```

를 그대로 외우는 대신 현재 verified source는:

```text
OSR
SBR
TE
RE
TDRE
RDRF
OR
```

등 의미 있는 macro로 표현한다.

## 27. Header Field Macro 우선

현재 source의 compatibility 원칙:

```text
Header에 공식 field macro가 있으면 사용
```

한다.

예:

```c
#if defined(LPUART_BAUD_OSR)
#define UART_BAUD_OSR(value) LPUART_BAUD_OSR(value)
...
#endif
```

## 28. Local Fallback

Header naming이 다를 가능성을 위해
현재 source는 제한적인 local fallback을 둔다.

직접 source에 보존된 fallback:

```text
BAUD.OSR [28:24]
BAUD.SBR [12:0]
CTRL.TE bit 19
CTRL.RE bit 18
STAT.TDRE bit 23
STAT.RDRF bit 21
STAT.OR bit 19
```

이다.

이 fallback이 현재 LPUART Header 전체를 검증했다는 뜻은 아니다.

## 29. Direct SCG Init과 Generated RTD Clock Ownership

현재 verified source는 직접:

```text
SOSC
SOSCDIV2
PCC LPUART1
```

을 설정한다.

다른 프로젝트에서 RTD Clock Configurator가 같은 Clock block을 관리한다면:

```text
Generated clock init
+
Direct register init
```

을 무계획하게 섞지 않는다.

Clock ownership을 한 방식으로 명확히 정한다.

## 30. UART에 SPLL/Core 80 MHz가 반드시 필요한 것은 아니다

현재 code의 LPUART path:

```text
SOSC 8 MHz
→ SOSCDIV2 /1
→ LPUART1 8 MHz
```

이다.

따라서 현재 9600-baud UART 기능에
SPLL 160 MHz / Core 80 MHz path가 필수 전제는 아니다.

## 31. Current Build/Board Evidence와 Candidate를 분리한다

현재 verified:

```text
One-character command source
Build PASS
Flash/Run PASS
Board functional PASS
```

현재 candidate/reference-only:

```text
Non-blocking Polling
IRQ/Ring
DMA
Line-parser target integration
```

이다.

---

# Part III. UART Hardware는 문자열을 받지 않는다

## 32. Byte Stream

Terminal에서:

```text
led on
```

을 입력해도 UART Hardware가 한 번에 문자열 객체를 전달하는 것이 아니다.

실제 receive sequence:

```text
0x6C 'l'
0x65 'e'
0x64 'd'
0x20 ' '
0x6F 'o'
0x6E 'n'
0x0D '\r'
```

같은 byte stream이다.

## 33. Line은 Software 개념이다

```text
"여기까지가 한 줄"
```

이라는 판단은 LPUART Hardware가 아니라
Application parser가 한다.

## 34. Line Parser를 추가해도 UART Waveform은 바뀌지 않는다

Line Parser는:

```text
Byte stream을 Software에서 조립
```

하는 기능이다.

UART physical frame은 여전히:

```text
Start + Data + Stop
```

이다.

## 35. Enter Key도 UART Hardware 개념이 아니다

PC Terminal이 Enter를:

```text
CR
LF
CRLF
```

로 전송하면 LPUART 입장에서는
그저 `0x0D`, `0x0A` byte다.

---

# Part IV. 2~3시간 추가 과제의 최소 Parser

## 36. 최소 요구사항

사용자 과제에서 요구한 범위:

```text
led on
led off
led toggle
status
```

그리고 2~3시간 범위에서는:

```text
고정 길이 buffer
간단한 문자열 비교
```

까지만 구현한다.

## 37. 최소 구조

```text
RX byte
 ↓
Fixed Buffer
 ↓
CR 또는 LF?
 ├─ No  → buffer에 저장
 └─ Yes → NUL terminate
          ↓
        strcmp/simple compare
          ↓
        command execute
          ↓
        length reset
```

이 정도면 추가 도전 과제의 핵심을 만족한다.

## 38. `help` 추가

Stage 13 source package는 line command에도:

```text
help
```

를 포함한다.

따라서 GitHub Concept에서는 다음 command set을 사용한다.

```text
led on
led off
led toggle
status
help
```

과제 원문 네 명령을 유지하면서
기존 `h` command와 연결되는 `help`를 확장 command로 설명한다.

## 39. Fixed-size Buffer

Stage 13 candidate:

```c
#define LINE_PARSER_BUFFER_SIZE (32u)
```

이다.

## 40. 실제 저장 가능한 Command 문자 수

C string terminator가 필요하므로:

```text
Buffer 32 bytes
→ 최대 payload character 31
→ 마지막 1 byte는 '\0'
```

이다.

## 41. Length / Index

`length`는:

```text
현재까지 buffer에 저장한 문자 수
```

이면서 다음 write index로 사용할 수 있다.

예:

```text
length = 0
buffer[0]에 첫 문자 저장
length = 1
```

이다.

## 42. 일반 Byte 저장

EOL이 아닌 일반 byte:

```text
space 있음
→ buffer[length] = byte
→ length++
```

한다.

## 43. NUL Termination

Line complete:

```text
buffer[length] = '\0'
```

을 넣어 C string으로 만든다.

그 뒤 문자열 비교를 수행한다.

## 44. Command 비교

개념:

```text
"led on"
→ LED_ON

"led off"
→ LED_OFF

"led toggle"
→ LED_TOGGLE

"status"
→ STATUS

"help"
→ HELP
```

이다.

## 45. Strict Grammar

Stage 13 parser baseline은:

```text
case-sensitive
exact whitespace
exact token
```

을 사용한다.

예:

```text
led on
→ valid

LED ON
→ unknown

led  on
→ unknown
```

이다.

2~3시간 추가 과제에서는 이런 strict 비교가 가장 단순하다.

## 46. Space도 실제 Byte다

```text
' ' = 0x20
```

이므로:

```text
led on
```

의 space 역시 buffer에 저장되어야 한다.

## 47. Parse 후 Reset

정상/Unknown command를 처리한 뒤:

```text
length = 0
```

으로 다음 line을 받을 준비를 한다.

복잡한 구현에서는 buffer를 clear할 수 있지만,
논리적으로 length reset만으로 다음 write 범위가 결정될 수 있다.

---

# Part V. CR / LF / CRLF

## 48. CR

```text
'\r' = 0x0D
```

를 line delimiter로 사용할 수 있다.

## 49. LF

```text
'\n' = 0x0A
```

도 line delimiter로 사용할 수 있다.

## 50. CRLF 문제

Terminal이:

```text
\r\n
```

을 보내는데 parser가 둘을 독립적인 EOL로 처리하면:

```text
첫 CR → command finalize
다음 LF → empty line finalize
```

가 될 수 있다.

## 51. Stage 13 CRLF Suppression

Stage 13 pure parser candidate는:

```text
CR을 처리한 직후
ignoreLfAfterCr = 1
```

로 두고,
바로 다음 LF 하나를 무시한다.

## 52. CRLF 뒤 일반 Byte

CR 뒤 LF가 아닌 다른 byte가 오면:

```text
ignoreLfAfterCr = 0
```

으로 돌아가고 정상 command 수집을 계속한다.

## 53. Empty Line

Stage 13 candidate는 빈 line을:

```text
LINE_RESULT_EMPTY_LINE
```

으로 분리한다.

Application에서는 no-op으로 처리할 수 있다.

2~3시간 최소 과제에서는 빈 line을 단순 ignore해도 충분하다.

---

# Part VI. One-Character Legacy Command와 Line Command

## 54. 즉시 실행 방식의 충돌

기존 mode에서는:

```text
's'를 받는 즉시 STATUS 실행
```

한다.

Line mode에서 `"status"`를 받으려면 첫 byte가 역시:

```text
's'
```

다.

따라서 line mode에서 `'s'`를 즉시 실행하면
`status` 문자열을 완성할 수 없다.

## 55. Line Token으로 Legacy를 유지

Stage 13 candidate는 legacy command를:

```text
"1\r"
"0\r"
"t\r"
"s\r"
"h\r"
```

같은 **완성된 line token**으로만 허용한다.

즉 `'s'`를 받자마자 실행하지 않는다.

## 56. Transport Mode를 혼합하지 않는다

실제 Lab baseline은:

```text
one-character immediate command
```

이고,
line-parser extension은:

```text
EOL까지 수집 후 execute
```

이다.

한 firmware에서 둘을 동시에 지원한다면
충돌 규칙을 명시해야 한다.

---

# Part VII. Transport와 Parser 분리

## 57. Transport 역할

Transport layer:

```text
한 byte를 어떻게 얻는가?
```

를 담당한다.

가능한 implementation:

```text
Blocking Polling
Non-blocking Polling
RX Interrupt Ring
DMA completed block
```

이다.

## 58. Parser 역할

Parser:

```text
받은 byte stream을 어떻게 line/command로 해석하는가?
```

를 담당한다.

LPUART Register를 직접 읽지 않는 구조가 재사용성이 높다.

## 59. Stage 13 Pure Parser Candidate

원본 package:

```text
line_command_parser_stage13.h
line_command_parser_stage13.c
```

는 Hardware-independent pure C parser다.

LPUART `DATA`를 직접 읽지 않는다.

## 60. Host Test

원본 package 기록:

```text
Compiler : gcc
Mode     : C11
Warnings : -Wall -Wextra -Werror
Result   : PASS
```

검증 대상:

```text
CR
LF
CRLF one finalize
partial command
strict grammar
overflow
5000 ms timeout
back-to-back
legacy token
empty line
```

이다.

이 결과는 **parser core의 Host test**이며
S32K144 target integration PASS를 뜻하지 않는다.

## 61. Hardware Integration Candidate

원본:

```text
uart_line_command_integration_stage13.c
```

는 다음 abstract hook을 사용한다.

```text
UART_RxByteTryPop()
UART_TxString()
BlueLED_On()
BlueLED_Off()
BlueLED_Toggle()
BlueLED_IsOn()
```

즉 parser와 UART transport/application adapter를 분리한다.

이 integration source는 Target 미검증 candidate다.

---

# Part VIII. Partial Command

## 62. Partial은 Error가 아니다

예:

```text
'l'
'e'
'd'
' '
't'
'o'
'g'
```

까지만 들어온 상태는:

```text
아직 line이 끝나지 않은 정상 상태
```

다.

## 63. Non-blocking Feed

`FeedByte()`는 한 byte를 처리하고 즉시 return한다.

따라서:

```text
partial command 수집 중에도
main loop가 다른 작업 수행 가능
```

한 구조를 만들 수 있다.

## 64. Back-to-back Command

예:

```text
led on\rstatus\r
```

가 연속으로 들어와도
각 delimiter에서 command를 finalize하여 순서대로 처리할 수 있다.

---

# Part IX. Overflow

## 65. 단순 Truncation이 위험한 이유

32-byte buffer가 가득 찼는데 계속 incoming byte가 온다고
앞 31자만 잘라 command로 실행하면:

```text
원래 입력과 다른 truncated command
```

가 실행될 위험이 있다.

## 66. Stage 13 Overflow Policy

candidate state:

```text
LINE_PARSER_DROP_UNTIL_EOL
```

을 사용한다.

Buffer가 넘치면:

```text
더 이상 byte 저장 안 함
→ 다음 CR/LF까지 모두 discard
→ LINE_TOO_LONG
→ parser reset
```

한다.

## 67. 왜 다음 EOL까지 버리는가

Overflow가 발생한 line의 나머지 byte가
다음 command의 시작으로 잘못 해석되는 것을 막기 위해서다.

## 68. 최소 추가 과제와의 경계

2~3시간 최소 과제에서는:

```text
buffer full
→ current line reset 또는 EOL까지 discard
```

정도의 단순 policy만 있어도 충분하다.

Stage 13의 명시적 DROP state는 심화 구현이다.

---

# Part X. Timeout

## 69. Partial Line Timeout

사용자가:

```text
"led"
```

까지만 보내고 더 이상 입력하지 않으면
partial line이 buffer에 계속 남을 수 있다.

## 70. Stage 13 Timeout

candidate:

```c
#define LINE_PARSER_TIMEOUT_MS (5000u)
```

즉:

```text
5 s
```

다.

## 71. Timeout의 의미

```text
마지막 receive byte 이후
partial parser state가 얼마나 오래 idle이었는가
```

를 관리한다.

## 72. Timeout 발생

```text
timeoutCount++
parser reset
LINE_RESULT_TIMEOUT
```

으로 복구한다.

## 73. Tick Source

`LineParser_Tick(parser, elapsedMs)`는
시간의 출처를 직접 만들지 않는다.

실제 integration에서는:

```text
LPIT
SysTick
RTOS Tick
Main loop elapsed time
```

등으로 `elapsedMs`를 공급할 수 있다.

정확한 timer implementation은 현재 Stage 13 Target candidate에 포함되지 않는다.

## 74. 최소 추가 과제에는 Timeout이 필수가 아니다

사용자 과제의 2~3시간 범위는:

```text
fixed buffer
simple string compare
```

까지다.

따라서 Timeout은 **심화 안정성 기능**으로 분리한다.

---

# Part XI. Backspace

## 75. Baseline 제외

Stage 13 baseline은:

```text
Backspace editing
```

을 구현하지 않는다.

따라서 Terminal에서 backspace byte가 들어오면
일반 input byte 또는 unknown command의 일부가 될 수 있다.

Line editor 수준의 기능은 이번 학습 범위를 벗어난다.

---

# Part XII. Response Protocol

## 76. Command뿐 아니라 Response도 Protocol이다

예:

```text
led on
→ LED ON

status
→ LED STATE: ON
```

이다.

Response 문자열도 Host/Application 사이 계약의 일부다.

## 77. Line Command Help

확장 help 예:

```text
COMMANDS
  led on
  led off
  led toggle
  status
  help
```

이다.

현재 verified one-character example의 Help 출력과는 별도다.

---

# Part XIII. Parser Buffer와 RX Buffer는 다르다

## 78. Hardware RX Buffer/FIFO

```text
LPUART Hardware storage
```

이다.

## 79. RX Software Ring

Interrupt architecture에서:

```text
ISR ↔ Main decoupling queue
```

이다.

## 80. DMA Buffer

DMA architecture에서:

```text
eDMA destination storage
```

이다.

## 81. Line Parser Buffer

```text
현재 한 command line을 조립하는 Application buffer
```

다.

## 82. 한 Buffer를 모두 같은 것으로 쓰지 않는다

예:

```text
RX Ring
→ transport queue

Line Buffer
→ protocol parsing state
```

이다.

둘은 lifetime과 ownership이 다르다.

---

# Part XIV. Polling / IRQ / DMA와 Parser

## 83. Non-blocking Polling

```text
uart_try_receive(&byte)
 ↓ has byte
LineParser_FeedByte(byte)
```

로 연결할 수 있다.

## 84. RX Interrupt Ring

```text
ISR
→ HW DATA
→ RX Ring

Main
→ RX Ring pop
→ LineParser_FeedByte()
```

가 된다.

## 85. DMA

```text
DMA completed block
→ Main/Task가 block 순회
→ 각 byte를 LineParser_FeedByte()
```

할 수 있다.

## 86. DMA Block Boundary와 Line Boundary

다음은 같지 않다.

```text
DMA Half complete
≠
CR/LF line complete
```

Line이 DMA block을 넘어갈 수 있으므로 parser state는 block 사이에서 유지되어야 한다.

---

# Part XV. UART Hardware Error와 Parser Error

## 87. Hardware Error

```text
OR
NF
FE
PF
```

등이다.

## 88. Parser Error

```text
Unknown command
Line too long
Timeout
```

등이다.

같은 error counter로 합치지 않는다.

## 89. OR와 Line Continuity

UART Overrun이 발생하면
receive stream에서 byte가 유실되었을 가능성이 있다.

따라서 현재 수집 중이던 line은:

```text
연속성을 신뢰하기 어려움
```

으로 판단할 수 있다.

보수적인 policy:

```text
current line invalidate
→ 다음 delimiter까지 recover
```

를 고려할 수 있다.

## 90. FE / PF

Framing/Parity error가 연결된 byte는
현재 line에서 discard하고 line 자체를 invalidate하는 policy를 고려할 수 있다.

이는 Application policy이며 Hardware가 자동으로 line parser를 reset하는 것은 아니다.

## 91. NF

Noise indication은 decoded payload가 반드시 틀렸다는 뜻은 아닐 수 있다.

따라서:

```text
NF count + byte 사용
```

또는:

```text
current line reject
```

중 system policy를 선택할 수 있다.

현재 Stage 13 baseline source는 Hardware error integration을 완성하지 않았다.

---

# Part XVI. Stage 13 Host Test Matrix

## 92. Source package에서 PASS로 기록된 Test

```text
CR
LF
CRLF 1회 finalize
Partial command
Strict case-sensitive grammar
Buffer overflow / DROP_UNTIL_EOL
5000 ms timeout
Back-to-back commands
Legacy 1/s/h line tokens
Empty line
```

이다.

## 93. 구체 Test 예

```text
led on\r
→ COMMAND / LED_ON

led off\n
→ COMMAND / LED_OFF

led toggle\r\n
→ command 1회

status\r
→ COMMAND / STATUS

help\r
→ COMMAND / HELP

LED ON\r
→ UNKNOWN

led  on\r
→ UNKNOWN
```

## 94. Boundary Test

Source matrix:

```text
31 chars + CR
→ Buffer에는 저장 가능
→ command grammar에 따라 UNKNOWN 가능

32 chars + CR
→ LINE_TOO_LONG
```

이다.

32-byte buffer에서 NUL 공간을 남겨야 하기 때문이다.

## 95. Host PASS의 한계

Host test는:

```text
Parser algorithm
```

을 검증한 것이다.

다음을 검증하지 않는다.

```text
S32K144 LPUART transport
Board terminal settings
Blue LED integration
RTD Header build
Target timing
```

---

# Part XVII. 실제 Lab 적용 범위

## 96. 필수 변형 과제

실제 verified baseline:

```text
1 / 0 / t / s / h
```

이다.

## 97. 추가 도전 과제

최소 target:

```text
led on
led off
led toggle
status
```

이다.

권장 optional:

```text
help
```

## 98. 2~3시간 제한에서 유지할 것

```text
char line[32]
uint8_t length
CR/LF
NUL terminate
simple string compare
overflow guard
```

정도다.

## 99. 2~3시간 제한에서 굳이 넣지 않아도 되는 것

```text
Timeout
Backspace
Command history
Case-insensitive parser
Tokenizer
Dynamic allocation
DMA-specific parser
Complex error recovery
```

이다.

## 100. 단계별 구현 권장

```text
Step 1
기존 one-character command를 그대로 보존

Step 2
Fixed buffer에 byte 수집

Step 3
CR 또는 LF에서 finalize

Step 4
strcmp/simple compare

Step 5
line command 실행

Step 6
CRLF 중복 처리

Step 7
buffer overflow guard
```

여기까지가 추가 과제의 핵심이다.

이후 필요하면:

```text
DROP_UNTIL_EOL
Timeout
Legacy line token
Error-aware parser
```

를 추가한다.

---

# Part XVIII. 관련 문서

## 101. UART Concept

- [UART Frame, Signal and Timing Fundamentals](uart-frame-signal-and-timing.md)
- [LPUART TX/RX Data Path and Status Semantics](lpuart-tx-rx-data-path-and-status.md)
- [LPUART Polling, Super-Loop Limits and Error-Aware Receive](lpuart-polling-and-error-handling.md)
- [LPUART FIFO, Interrupt Service and Software Ring Buffers](lpuart-fifo-interrupt-and-ring-buffer.md)
- [LPUART DMA Integration and Buffering](lpuart-dma-integration-and-buffering.md)

## 102. Lab / Example

- [UART Command Board Control Lab](../../../labs/s32k144/uart-command-board-control.md)
- [UART Command Board Control Example](../../../examples/s32k144/uart-command-board-control/)

---

# Part XIX. 정리

## 103. 핵심 규칙

1. UART Hardware는 문자열이나 command를 알지 못하고 byte를 전달한다.
2. `1` command와 GPIO logic 1은 다른 계층이다.
3. Active-Low polarity는 LED helper 내부에 숨긴다.
4. `status`는 현재 verified code에서는 PDOR logical state를 보고하며 광학 feedback이 아니다.
5. current RTD Header가 실제 C symbol의 기준이다.
6. Cookbook symbol mismatch를 Hardware concept error와 구분한다.
7. raw hex보다 의미 있는 field macro를 우선한다.
8. line command는 Transport 위의 Application Protocol이다.
9. Enter는 UART 개념이 아니라 CR/LF byte다.
10. 32-byte fixed buffer는 NUL을 위해 최대 31 command character를 저장한다.
11. 최소 추가 과제에서는 fixed buffer + simple compare면 충분하다.
12. CRLF를 두 command terminator로 중복 처리하지 않도록 policy가 필요하다.
13. line mode에서 legacy `'s'`를 즉시 실행하면 `"status"`와 충돌한다.
14. Transport와 Parser를 분리하면 Polling/IRQ/DMA와 같은 Parser를 재사용할 수 있다.
15. Partial command는 정상 parser state다.
16. Overflow line을 truncated valid command처럼 실행하지 않는다.
17. Timeout은 추가 안정성 기능이며 2~3시간 최소 과제의 필수 조건은 아니다.
18. Hardware RX Buffer, SW Ring, DMA Buffer, Parser Buffer는 서로 다른 storage다.
19. DMA block boundary와 line boundary는 같은 것이 아니다.
20. UART error와 parser error를 분리한다.
21. Stage 13 pure parser core의 Host test는 PASS지만 Target integration은 미검증이다.
22. 현재 GitHub verified example은 one-character command baseline만 사용한다.

## 104. 참고 자료

입력 학습 패키지:

- Stage 10A — LED Command Design
- Stage 10B — Full Command Code
- Stage 10C — Current RTD Build Compatibility
- Stage 13 — Line Command Parser
- `line_command_parser_stage13.h/.c`
- `line_command_parser_stage13_host_test.c`
- `uart_line_command_integration_stage13.c`
- Stage 13 Host Test Result
- Stage 13 Test Matrix
- 사용자 제공 실제 Build/Board 확인 `Pasted text.txt`

현재 개발 기준:

- S32 Design Studio 3.6.6
- S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
- S32K144EVB-Q100
