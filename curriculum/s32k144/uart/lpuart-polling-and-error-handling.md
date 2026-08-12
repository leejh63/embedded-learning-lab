---
title: S32K144 LPUART Polling, Super-Loop Limits and Error-Aware Receive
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
  code_tested: true
  register_checked: false
  hardware_tested: true
  measured: false
  fault_tested: false
last_verified: 2026-08-12
---

# S32K144 LPUART Polling, Super-Loop Limits and Error-Aware Receive

> [!NOTE]
> **Source / verification boundary**
>
> 이 문서는 Day 7 UART 패키지의 Stage 8A, 8B, 8C, 9A, 9B를
> GitHub Concept 문서 구조로 재배치한 후보본이다.
>
> 실제 Day 7 한 글자 명령 코드는 Build 및 Board 동작이 확인되었다.
> 반면 이 문서의 Non-blocking / Error-aware API는 학습 설계 단계의 확장안이며
> 현재 실제 baseline 코드에 구현·검증된 것으로 표현하지 않는다.
>
> 입력 패키지에는 AN5413 Cookbook 및 구 S32K144 Reference Manual 계보가 섞여 있다.
> 현재 프로젝트 기준은 S32 Design Studio 3.6.6 /
> `S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06`이다.
>
> Oscilloscope, Logic Analyzer, Hardware Debugging, Fault Injection 및
> Stage 14 측정/디버깅 내용은 이번 문서에서 의도적으로 제외한다.

## 1. 문서 목적

현재 Day 7 baseline은 다음과 같다.

```text
Prompt 출력
    ↓
RDRF가 올라올 때까지 Blocking Polling
    ↓
DATA Read
    ↓
Command 처리
    ↓
응답 문자열 Blocking TX
    ↓
다시 Prompt
```

이 구조는 UART Hardware와 Polling을 학습하기에 좋다. 하지만 실제 bare-metal
super-loop에 LED, ADC, CAN, Button 같은 다른 작업이 추가되면 UART가 system
latency와 scheduling에 직접 영향을 줄 수 있다.

이 문서는 다음 순서로 연결한다.

```text
Cookbook-style Blocking 실행 시간축
        ↓
Blocking이 만드는 System-level 한계
        ↓
Bounded Blocking / Timeout
        ↓
Non-blocking Polling
        ↓
Explicit UI State
        ↓
Error-aware Receive Result
        ↓
Application Policy
```

## 2. 현재 Baseline

```text
Peripheral : LPUART1
RX         : PTC6 / ALT2
TX         : PTC7 / ALT2
Baud       : 9600 target
Frame      : 8-N-1
FIFO       : baseline에서 사용하지 않음
RIE/TIE    : 0
DMA        : 사용하지 않음
```

현재 verified source의 핵심 API:

```text
UART_SendChar()
→ TDRE Poll
→ DATA Write

UART_ReceiveChar()
→ RDRF Poll
→ DATA Read

ProcessCommand()
→ 1 / 0 / t / s / h
```

즉 현재 구현 기준선은 **Blocking Polling**이다.

---

# Part I. Boot에서 첫 Prompt까지

## 3. Polling 관점에서 본 초기화 순서

Stage 8A의 Reset/Startup 세부는 기존 Startup/Clock 문서 책임과 겹치므로
이 문서에서는 UART service가 시작되는 데 필요한 흐름만 유지한다.

```text
Reset / C Runtime
      ↓
main()
      ↓
WDOG Disable
      ↓
LPUART Functional Clock 준비
      ↓
PTC6 / PTC7 Pin MUX
      ↓
LPUART BAUD / CTRL
      ↓
Startup String
      ↓
Prompt
      ↓
Blocking RX
```

## 4. Cookbook Clock Helper와 현재 Project를 구분한다

Cookbook 예제는 예제를 독립 실행하기 위해 SPLL/System Clock helper까지
포함할 수 있다. 현재 Day 7 코드의 LPUART functional clock은 다음 경로를 사용한다.

```text
SOSC 8 MHz
 ↓
SOSCDIV2 /1
 ↓
PCC LPUART1
 ↓
8 MHz
```

따라서 Cookbook의 startup helper를 현재 RTD 프로젝트에 무조건 다시 호출하는
방식으로 이식하지 않는다.

## 5. PTC6 / PTC7 mapping

현재 기준:

```text
PTC6 / ALT2 = LPUART1_RX
PTC7 / ALT2 = LPUART1_TX
```

입력 Stage 8A가 지적한 Cookbook comment의 TX/RX 문구 혼동은 comment만으로
판단하지 않고 Pin MUX, EVB routing, 현재 실제 코드로 교차 판단한다.

## 6. GPIO PDDR와 UART 방향은 별개다

PTC6/PTC7이 ALT2로 LPUART 기능에 연결되면 UART RX/TX 방향은
Peripheral function이 담당한다.

```text
GPIO mode
→ PDDR가 GPIO direction 결정

ALT2 LPUART mode
→ LPUART RX/TX function이 Pad와 연결
```

따라서 `PDDR`를 설정해서 UART TX/RX 방향을 만드는 것으로 설명하지 않는다.

## 7. Startup String

일반적인 문자열 송신은:

```c
while (*string != '\0')
{
    UART_SendChar(*string);
    string++;
}
```

처럼 한 byte씩 진행한다.

```text
문자열 memory
→ byte load
→ TDRE Poll
→ DATA Write
→ pointer 증가
```

가 반복된다.

## 8. NUL Terminator

C 문자열의 `'\0'`은 종료 표식이고 일반적인 send-string 함수에서는
wire에 Character로 전송하지 않는다.

```text
"ABC\0"

전송:
A
B
C

'\0'
→ loop 종료 조건
```

## 9. CR과 LF

현재 실제 command UI는 주로:

```text
\r\n
```

을 사용한다.

```text
CR = 0x0D
LF = 0x0A
```

Cookbook의 line ending 표현과 현재 application 출력 형식은 서로 다른
software formatting 선택으로 본다.

## 10. TDRE Poll

FIFO OFF baseline에서:

```text
TDRE = 1
→ 다음 TX word를 DATA에 공급 가능
```

현재 송신 함수는 이 condition을 Busy Poll한 뒤 DATA에 write한다.

## 11. DATA Write 이후

```text
CPU
→ DATA Write
→ 함수 다음 instruction 실행 가능

LPUART
→ TX Buffer / Shift Register
→ 9600 baud timing으로 serial frame 전송
```

따라서 CPU가 모든 Start/Data/Stop bit를 직접 출력하지 않는다.

## 12. 문자열 전송 Pipeline

예를 들어 `"ABC"`:

```text
TX Shift Register = A 전송 중
TX Buffer         = B 대기
CPU               = C를 공급할 다음 TDRE 대기
```

처럼 Software와 Hardware가 pipeline될 수 있다.

## 13. Prompt 함수 Return과 Physical Completion

Prompt `'>'`를 DATA에 write한 함수가 return했더라도 PTC7에서는 아직
해당 Frame이 전송 중일 수 있다.

```text
send function return
≠
TC = 1
```

이다.

## 14. TDRE와 TC

```text
TDRE
→ 다음 data를 공급해도 되는가?

TC
→ 마지막 queued data와 Shift activity까지 끝났는가?
```

연속 문자열 공급에는 TDRE가 핵심이고, Pin 변경이나 half-duplex 방향 전환처럼
실제 wire completion이 필요한 경우 TC가 중요하다.

## 15. Prompt 송신 중 RX 진입

UART는 Full Duplex이므로:

```text
PTC7
→ Prompt 전송 중

PTC6
→ Receiver Hardware 동작
```

이 동시에 가능하다.

CPU가 receive function으로 이동해도 TX Shift Hardware는 계속 동작한다.

---

# Part II. Blocking RX와 Software Echo

## 16. Blocking Receive

현재 구조의 핵심:

```c
while ((STAT & RDRF_MASK) == 0u)
{
}

data = (uint8_t)DATA;
```

RDRF가 올라오기 전에는 Caller로 return하지 않는다.

## 17. Busy Wait

이 loop는 sleep이 아니다.

```text
STAT Read
→ Mask
→ Branch
→ STAT Read
→ Mask
→ Branch
→ ...
```

를 CPU가 계속 반복한다.

## 18. CPU Busy Wait와 RX Hardware 동작은 동시에 가능하다

```text
CPU
→ RDRF polling

LPUART RX
→ PTC6 sampling
→ Start/Data/Stop decode
```

가 동시에 진행된다.

CPU polling 자체가 bit sampling을 수행하는 것은 아니다.

## 19. PC에서 문자를 입력하는 경로

예를 들어 `'A'`:

```text
Keyboard
 ↓
Terminal
 ↓
Virtual COM
 ↓
USB
 ↓
OpenSDA
 ↓
PTC6
 ↓
LPUART1 RX
```

`'A' = 0x41`이 UART Frame으로 도착한다.

## 20. 수신 중 RDRF

Frame이 아직 RX Shift Register에서 수신 중이면 FIFO OFF baseline에서:

```text
RDRF = 0
```

일 수 있다.

즉 Start edge가 보였다는 사실과 completed receive data가 준비되었다는 사실은 다르다.

## 21. Character Complete

정상 Frame이 끝나면:

```text
RX Shift Register
      ↓
RX Data Buffer
      ↓
RDRF = 1
```

흐름으로 이해한다.

## 22. CPU가 RDRF를 발견하는 시점

Interrupt가 아니라 Polling이므로:

```text
RDRF set
   ↓
CPU가 다음 STAT poll에서 관찰
   ↓
while 탈출
```

한다.

## 23. DATA Read

```text
RDRF = 1
→ DATA Read
→ completed receive word 소비
```

현재 baseline은 low 8-bit payload를 사용한다.

## 24. `A = 0x41`

DATA low 8-bit가:

```text
0x41
```

이면 application은 이를 ASCII `'A'`로 해석할 수 있다.

LPUART Hardware는 `'A'`라는 의미가 아니라 bit pattern을 전달한다.

## 25. Software Echo

Echo는 Hardware auto-loopback이 아니다.

```text
RX DATA Read
    ↓
Software variable
    ↓
TX TDRE 확인
    ↓
TX DATA Write
    ↓
PTC7
```

이다.

## 26. Echo 뒤 추가 줄바꿈

Cookbook이나 application은 echo character 외에 LF/CR을 추가할 수 있다.
이것은 UART Hardware requirement가 아니라 terminal UI formatting이다.

## 27. 다음 Main Loop와 Prompt

Blocking UI에서는:

```text
Prompt
→ Receive에서 대기
→ Input 처리
→ Response
→ 다음 Prompt
```

라는 구조가 자연스럽게 형성된다.

이 Blocking wait가 사실상 **암묵적인 WAIT_COMMAND state** 역할도 한다.

## 28. Full Duplex의 시간축

가능한 상태:

```text
PTC7
→ 이전 Prompt의 마지막 bit 전송 중

동시에

PTC6
→ 사용자가 이미 다음 Start bit를 보냄
```

이다.

TX와 RX가 동시에 활동한다고 해서 Software가 동시에 두 function을 실행한다는 뜻은 아니다.

## 29. Interrupt가 CPU를 깨우지 않는다

현재 baseline:

```text
RIE = 0
```

이다.

따라서 RX event는:

```text
Hardware RDRF set
```

까지 수행하고, CPU는 이미 실행 중인 polling loop에서 이를 발견한다.

---

# Part III. Blocking Polling을 System에 넣었을 때

## 30. Blocking의 정의

Blocking function:

```text
필요 condition이 만족될 때까지
Caller에게 control을 반환하지 않음
```

이다.

UART RX에서는:

```text
RDRF가 1이 될 때까지 대기
```

한다.

## 31. Polling과 Blocking은 같은 말이 아니다

Polling:

```text
Software가 Hardware status를 직접 읽어서 확인
```

Blocking:

```text
condition이 만족될 때까지 control flow가 진행하지 않음
```

따라서:

```text
Blocking Polling
Non-blocking Polling
```

이 모두 가능하다.

## 32. UART-only 예제에서는 Blocking이 단순하다

프로그램이:

```text
사용자 입력이 오기 전에는 다른 일을 할 필요가 없음
```

이라는 조건이라면 Blocking receive는 매우 이해하기 쉽다.

## 33. Super-loop에서의 Starvation

예:

```c
for (;;)
{
    uart_receive_blocking();
    led_service();
    adc_service();
    can_service();
    button_service();
}
```

UART input이 없으면 첫 함수에서 loop가 멈춘다.

## 34. LED

Software blink/timing을 main에서 관리한다면 UART wait가 길어질수록
LED service도 늦어진다.

## 35. Button

Button polling/debounce도 main이 해당 code까지 도달해야 수행된다.

UART wait에 갇히면 input sampling interval이 깨질 수 있다.

## 36. ADC

ADC Hardware conversion이 이미 끝났더라도 main이 UART wait에 있으면
result read, next trigger, filtering 같은 Software service가 늦어진다.

## 37. CAN

CAN RX Hardware에 frame이 도착하고 flag가 set되어도 main에서 Polling하는
구조라면 UART wait 때문에 CAN service가 지연될 수 있다.

## 38. LPIT / Timer

Timer Hardware flag가 set되는 것과 main이 그 flag를 확인하는 것은 다른 시점이다.

```text
Hardware Event
≠
CPU Service
```

라는 원칙을 유지한다.

## 39. Data가 너무 안 올 때

Input이 없으면:

```text
Blocking RX
→ 무기한 Busy Wait 가능
→ 다른 cooperative work starvation
```

이다.

## 40. Data가 너무 빨리 올 때

반대로 Software가 DATA를 충분히 빠르게 소비하지 못하면:

```text
RX storage가 남아 있음
+
다음 receive complete
→ Overrun 가능
```

이다.

## 41. Blocking의 두 반대 실패

```text
No Data
→ 너무 오래 기다림
→ 다른 task latency 증가

Fast Data
→ service가 늦음
→ receive data loss 가능
```

이다.

## 42. Watchdog와 Blocking

Watchdog을 사용하는 system에서는:

```text
UART wait의 worst-case
```

가 system service deadline을 넘는지 판단해야 한다.

Blocking UART가 항상 금지라는 뜻이 아니라, 무한 wait가 전체 software architecture와
호환되는지 확인해야 한다는 뜻이다.

## 43. Timeout

Infinite wait 대신:

```text
RDRF 대기
+
timeout budget 초과
→ return
```

할 수 있다.

## 44. Infinite → Bounded Blocking

Timeout을 추가하면:

```text
Infinite Blocking
→ Bounded Blocking
```

이 된다.

## 45. Timeout은 Non-blocking이 아니다

예를 들어 100 ms timeout이면 Caller는 최대 100 ms 붙잡힐 수 있다.

```text
100 ms Timeout
≠
Non-blocking

=
최대 100 ms Bounded Blocking
```

이다.

## 46. Non-blocking Polling

정의:

```text
현재 status를 확인
→ 할 수 있으면 service
→ 없으면 즉시 return
```

이다.

## 47. Interrupt 없이 Non-blocking 가능

```text
RIE = 0
```

이어도:

```text
if (RDRF)
    DATA Read
else
    return
```

형태로 Non-blocking Polling을 만들 수 있다.

## 48. Worst-case Poll Interval

Non-blocking Polling에서는 `uart_try_receive()`를 얼마나 자주 호출하는지가 중요하다.

평균 loop time보다:

```text
UART service 사이의 가장 긴 간격
```

을 봐야 한다.

## 49. 9600 8-N-1 Service Scale

8-N-1은 10 line bit이므로 목표 9600 baud에서:

```text
약 1.0417 ms / character
```

이다.

연속 stream이라면 이 정도 시간 scale로 새 completed receive word가 생길 수 있다.

## 50. 5 ms 다른 작업 예

다른 code가 약 5 ms 동안 CPU를 붙잡는다고 가정하면 그동안 9600 8-N-1에서
여러 character가 도착할 수 있다.

현재 FIFO OFF depth-1 baseline에서는 service가 늦어 Overrun 위험이 커진다.

이는 계산 예이며 실측 결과가 아니다.

## 51. Hardware Buffer Headroom

Buffer/FIFO는 Producer와 Consumer의 순간 timing 차이를 흡수한다.

```text
Producer
= UART RX Hardware

Consumer
= CPU / ISR / DMA
```

FIFO depth가 늘면 짧은 service latency를 견딜 여유가 커진다.

## 52. Buffer의 한계

유한 Buffer에서:

```text
Average Producer Rate
>
Average Consumer Rate
```

가 지속되면 결국 full이 된다.

```text
Buffer
= latency / burst headroom

Buffer
≠
steady-state throughput 부족 해결
```

이다.

## 53. Burst와 Steady-state를 구분한다

Burst:

```text
짧은 순간 arrival이 많음
→ Buffer로 흡수 가능
```

Steady-state overload:

```text
장시간 producer가 consumer보다 빠름
→ finite buffer는 결국 overflow
```

이다.

## 54. Interrupt를 도입하는 이유

Interrupt는:

```text
main이 매 loop마다 계속 status를 확인
```

하는 부담을 줄이고 Hardware event가 service request를 만들도록 할 수 있다.

하지만 ISR latency와 Software queue 문제는 별도로 생긴다.

## 55. DMA를 도입하는 이유

DMA는 byte마다 CPU가 DATA register를 직접 load/store하는 비용을 줄일 수 있다.

하지만 buffer ownership, completion, lifecycle을 별도로 설계해야 한다.

## 56. 선택 기준

### Debug/간단 Command

```text
낮은 traffic
단순성 중요
→ Polling 가능
```

### 비동기 Command/Event

```text
main이 다른 일을 많이 수행
→ Interrupt 고려
```

### 지속 Stream/Bulk

```text
높은 transfer volume
→ DMA 고려
```

다만 모든 경우에 latency/throughput 계산은 필요하다.

## 57. CPU Utilization과 Latency는 다르다

```text
CPU Utilization
→ CPU 시간을 얼마나 쓰는가?

Latency
→ event 후 언제 service하는가?
```

하나가 낮다고 다른 하나도 자동으로 좋다는 뜻은 아니다.

## 58. Throughput

Throughput은 장기간 처리 가능한 data rate다.

Buffer를 크게 만들어도 average consumer rate가 부족하면 throughput 문제는 남는다.

## 59. Determinism

실시간 관점에서는 평균보다:

```text
Worst-case service time
Worst-case poll interval
Worst-case blocking duration
```

을 설명할 수 있어야 한다.

## 60. Power 관점

Busy Polling은 CPU가 계속 instruction을 실행한다.

Low-power system에서는 Sleep + Interrupt가 더 적합할 수 있지만
현재 Day 7은 Polling Hardware 학습이므로 여기서는 architecture 경계만 남긴다.

---

# Part IV. Blocking에서 Non-blocking Polling으로

## 61. Blocking 원형

개념:

```c
uint8_t uart_receive_blocking(void)
{
    while ((STAT & RDRF_MASK) == 0u)
    {
    }

    return (uint8_t)DATA;
}
```

핵심 문제는 `RDRF=0` 동안 return하지 않는 것이다.

## 62. `return 0`만으로 No Data를 표현하면 안 되는 이유

UART payload:

```text
0x00
```

도 정상 data다.

따라서:

```text
0 = No Data
```

와:

```text
0x00을 실제로 수신
```

을 같은 return value 하나로 표현하면 모호하다.

## 63. 상태와 Payload 분리

Stage 9A의 학습 API:

```c
uint8_t uart_try_receive(uint8_t *out);
```

개념:

```text
return
→ data 존재 여부

*out
→ 실제 payload
```

이다.

## 64. Return Status

```text
return 0
→ 현재 completed data 없음

return 1
→ *out에 receive byte 존재
```

로 사용할 수 있다.

## 65. `out` Pointer

Payload를 별도 output parameter로 전달하면 `0x00`도 정상적으로 보존된다.

```text
return = 1
*out   = 0x00
```

이면 실제 zero byte 수신이다.

## 66. `uint8_t`

UART raw byte는 0~255 bit pattern이므로 plain `char`보다 `uint8_t`가
raw byte interface에 명확하다.

## 67. `char` Signedness

C의 plain `char`는 toolchain에 따라 signed/unsigned가 달라질 수 있다.

따라서 raw UART byte path는 `uint8_t`, text/application layer에서는 필요에 따라
`char`로 해석하는 방식을 권장한다.

## 68. No-data Path

```text
RDRF = 0
→ DATA를 읽지 않음
→ 즉시 No Data 반환
```

이다.

DATA read로 data 존재 여부를 확인하지 않는다.

## 69. Data-present Path

```text
RDRF = 1
→ DATA Read
→ *out에 저장
→ 1 return
```

한다.

## 70. `0x00` 예

```text
RDRF = 1
DATA payload = 0x00
```

이면:

```text
has data = true
payload  = 0x00
```

가 되어 No Data와 구분된다.

## 71. Main Loop

개념:

```c
for (;;)
{
    uint8_t data;

    if (uart_try_receive(&data) != 0u)
    {
        process(data);
    }

    led_service();
    adc_service();
    can_service();
}
```

UART가 조용해도 main이 계속 돈다.

## 72. Non-blocking이어도 전체 loop가 느릴 수 있다

UART function이 즉시 return해도 다른 함수가 100 ms Blocking하면
UART poll interval은 100 ms 이상이 될 수 있다.

따라서 UART API만 보고 system을 Non-blocking이라고 평가하지 않는다.

## 73. Prompt 폭주

Blocking baseline에서는:

```text
Prompt 출력
→ receive에서 대기
```

하므로 Prompt가 한 번만 나온다.

Non-blocking 전환 후:

```c
for (;;)
{
    print_prompt();
    uart_try_receive(...);
}
```

로 두면 입력 없이도 Prompt가 계속 출력될 수 있다.

## 74. Blocking이 제공하던 암묵적 State

Blocking receive는 사실상:

```text
WAIT_COMMAND
```

state를 함수 내부 wait로 구현한 것이다.

while을 제거하면 그 state를 Software가 명시적으로 관리해야 한다.

## 75. Boolean State

한 글자 command에서는 간단히:

```text
promptPrinted
```

같은 boolean으로도 충분할 수 있다.

```text
Prompt 미출력
→ 한 번 출력
→ WAIT

Command 수신
→ 처리
→ promptPrinted reset
```

형태다.

## 76. Enum State Machine

확장 시:

```text
PRINT_PROMPT
WAIT_COMMAND
PROCESS_COMMAND
```

같은 enum state가 명확하다.

후속 line parser에서 timeout/error/recovery state를 추가하기 쉽다.

## 77. RX만 Non-blocking일 수 있다

`uart_try_receive()`가 Non-blocking이어도 현재 `UART_SendChar()`는:

```text
TDRE가 올라올 때까지 Blocking
```

한다.

즉:

```text
Non-blocking RX
+
Blocking TX
```

조합일 수 있다.

## 78. 긴 Help String

9600 8-N-1에서 100 character는 line time 계산상 약:

```text
104 ms
```

규모다.

CPU blocking time과 wire time이 정확히 같다고 단정할 수는 없지만
긴 Blocking TX가 main latency에 영향을 줄 수 있음을 보여주는 시간 척도다.

## 79. Non-blocking Polling과 Interrupt

현재 후보:

```text
RIE = 0
```

이고 main이 STAT를 직접 확인한다.

따라서:

```text
Non-blocking
≠
Interrupt-driven
```

이다.

## 80. DATA Consumer 하나

Polling mode에서는:

```text
Main / uart_try_receive()
→ DATA Read owner
```

하나로 유지한다.

후속 Interrupt mode에서는 ISR로 ownership을 이동하는 것이 자연스럽다.

## 81. Main과 ISR이 동시에 DATA를 읽으면 안 되는 이유

DATA read는 receive storage를 소비할 수 있다.

```text
Main DATA Read
+
ISR DATA Read
```

가 경쟁하면 어떤 byte를 누가 소비했는지 추적하기 어려워진다.

## 82. Non-blocking이어도 Overrun 가능

```text
함수가 기다리지 않음
```

과:

```text
Hardware receive data를 충분히 자주 service함
```

은 서로 다른 조건이다.

worst-case poll interval이 너무 길면 Non-blocking Polling도 Overrun될 수 있다.

---

# Part V. Error-aware Non-blocking Receive

## 83. Payload만 Return하면 부족한 이유

수신 event에:

```text
OR
NF
FE
PF
```

같은 Hardware fact가 있을 수 있다.

Payload만 넘기면 application이 data quality / stream continuity 정보를 잃는다.

## 84. Error Context

Stage 9B의 핵심은:

```text
Payload
+
Error Facts
```

를 같이 전달하는 것이다.

## 85. `UartRxResult`

학습용 구조 예:

```c
typedef struct
{
    uint8_t hasData;
    uint8_t data;
    uint32_t errors;
} UartRxResult;
```

현재 verified baseline에 구현된 코드가 아니라 후속 설계 후보이다.

## 86. `hasData`

```text
0
→ payload 없음

1
→ payload 존재
```

를 의미한다.

## 87. `data`

completed receive byte를 담는다.

Raw byte 표현은 `uint8_t`를 사용한다.

## 88. `errors`

해당 service 시점에 관찰한 Hardware error fact를 bit mask 형태로 전달할 수 있다.

## 89. STAT Snapshot을 먼저 잡는 이유

DATA Read는 receive storage 상태를 바꿀 수 있다.

따라서:

```text
STAT snapshot
→ Error/RDRF 해석
→ DATA Read
```

순서로 해당 receive event의 context를 보존하는 설계를 고려한다.

## 90. DATA Read 뒤 상태 변화

FIFO OFF:

```text
DATA Read
→ current receive word 소비
→ RDRF 변화 가능
```

FIFO ON:

```text
DATA Read
→ RXCOUNT 감소
→ watermark condition 재평가
```

가능성이 있다.

## 91. OR

```text
OR = Receiver Overrun
```

은 새 word가 이미 손실되었을 가능성과 연결된다.

단순히 current byte 하나의 품질 문제가 아니라 stream continuity 문제로 볼 수 있다.

## 92. NF

NF는 sampling disagreement가 있었다는 fact로 볼 수 있지만
decoded payload가 반드시 틀렸다고 단정할 수는 없다.

Application은 record + accept 또는 discard 같은 policy를 선택할 수 있다.

## 93. FE

FE는 framing validity와 직접 연결된다.

학습용 보수적 policy에서는 해당 payload discard를 고려할 수 있다.

## 94. PF

현재 8-N-1 baseline에서는 No Parity이므로 주된 정상 path가 아니다.

Parity mode에서는 received word의 parity validity와 연결된다.

## 95. Driver Fact와 Application Policy

Low-level driver:

```text
무슨 Hardware 상태가 있었는가
```

를 제공한다.

Application:

```text
그 data를 사용할 것인가
parser를 reset할 것인가
retry/ignore할 것인가
```

를 결정한다.

## 96. OR Policy

OR가 있으면:

```text
중간 byte가 사라졌을 가능성
```

때문에 line/frame parser의 현재 상태를 reset할지 검토할 수 있다.

이는 Hardware가 강제하는 하나의 parser policy가 아니라 application design 선택이다.

## 97. NF Policy

가능한 예:

```text
NF counter 증가
payload는 사용
```

또는:

```text
NF payload discard
```

이다.

## 98. FE/PF Policy

학습용 예에서는:

```text
FE 또는 PF
→ 해당 payload discard
```

를 사용할 수 있다.

하지만 모든 application에 강제되는 protocol rule로 표현하지 않는다.

## 99. Error Counter 분리

관찰용 Software state로:

```text
uartOverrunCount
uartNoiseCount
uartFrameErrorCount
uartParityErrorCount
```

처럼 분리할 수 있다.

하나의 `uartErrorCount`로 합치면 failure type을 잃는다.

## 100. W1C Clear

W1C error field는 일반 R/W clear 습관을 그대로 적용하지 않는다.

```c
STAT |= errorMask;
```

또는:

```c
STAT &= ~errorMask;
```

를 범용 clear pattern으로 가르치지 않는다.

## 101. R/W Configuration 보존

입력 자료는 STAT에:

```text
Live status
W1C event/error
R/W control
```

성격이 섞여 있음을 강조한다.

따라서 error clear write는 현재 R/W configuration 보존 요구와 함께 설계해야 한다.

## 102. Clear Mask

Software는 snapshot에서 필요한 W1C error만 모아:

```text
clearMask
```

를 만들 수 있다.

정확한 raw write expression은 최신 RM/Header의 mixed-access rule을 확인한 뒤 확정한다.

## 103. OR Recovery

OR가 sticky 상태로 남아 있으면 이후 event를 구분하기 어려울 수 있다.

Error-aware design은:

```text
Observe
→ Record
→ Clear/Recover
→ Application Policy
```

를 함께 가진다.

## 104. Count만 하고 방치하지 않는다

Error counter만 올리고 Hardware flag를 그대로 두면 새 event와 이전 event를
구분하기 어려울 수 있다.

따라서 counter와 recovery/clear는 서로 다른 책임으로 함께 설계한다.

## 105. Bare-metal Polling Race

Single-core bare-metal이어도 Hardware는 CPU와 비동기적으로 event를 만들 수 있다.

```text
CPU STAT snapshot
      ↓
새 Hardware error 발생
      ↓
CPU가 이전 snapshot 기준으로 clear
```

같은 timing 가능성을 고려해야 한다.

## 106. Error-aware Flow

```text
STAT snapshot
    ↓
error bits capture
    ↓
RDRF ?
 ┌──┴───┐
No     Yes
│        │
DATA     DATA Read
read X   │
│        │
└──┬─────┘
   ↓
clear / recovery policy
   ↓
UartRxResult
```

## 107. `hasData=0`

RDRF가 없다면 DATA를 읽지 않는다.

하지만 sticky error가 별도로 존재할 가능성까지 자동으로 `no error`라고
간주하지 않는다.

## 108. `hasData=1`, 정상

```text
RDRF = 1
errors = 0
```

이면 DATA를 읽고 normal payload로 전달한다.

## 109. `hasData=1`, NF

payload와 noise fact가 동시에 존재할 수 있다.

Driver는 둘을 함께 전달하고 Application이 policy를 선택하게 할 수 있다.

## 110. FE/PF Path

보수적 학습 policy에서는 invalid framing/parity data를 discard할 수 있다.

이것은 application example이다.

## 111. OR Path

OR는 stream continuity가 깨졌을 가능성이 있으므로 current line parser state를
reset할지 검토한다.

구체적인 parser 설계는 Stage 13 재구성에서 다룬다.

## 112. DATA Ownership 유지

Polling mode:

```text
Main / Polling layer
→ 유일한 DATA consumer
```

로 유지한다.

후속 Interrupt mode:

```text
ISR
→ Hardware DATA consumer

Main
→ Software Ring Buffer consumer
```

로 바꾼다.

---

# Part VI. 방법별 비교

## 113. Blocking Polling

장점:

- 구조가 가장 단순하다.
- UART flag/DATA path 학습에 좋다.
- 입력 대기가 application 자체의 목적일 때 자연스럽다.

단점:

- No-data에서 CPU Busy Wait.
- Super-loop starvation.
- 다른 service worst-case latency 증가.

## 114. Bounded Blocking

장점:

- Infinite wait 제거.
- 기존 Blocking API를 크게 바꾸지 않고 timeout 추가 가능.

단점:

- Timeout 기간 동안 Caller는 여전히 막힌다.
- Non-blocking은 아니다.

## 115. Non-blocking Polling

장점:

- UART가 조용해도 main이 진행한다.
- Interrupt 없이 cooperative loop를 구성할 수 있다.

단점:

- Worst-case poll interval 관리 필요.
- 다른 Blocking code가 있으면 Overrun 가능.
- UI/parser state를 명시적으로 관리해야 한다.

## 116. Error-aware Non-blocking Polling

추가 장점:

- payload와 Hardware error fact 분리.
- Application policy가 명시적.
- OR/NF/FE/PF를 서로 다른 문제로 취급 가능.

추가 복잡성:

- STAT snapshot.
- W1C clear policy.
- recovery.
- parser continuity 판단.

## 117. Interrupt 전환 경계

Interrupt는 event-driven service를 가능하게 하지만:

```text
NVIC
ISR
DATA ownership
Software queue
ISR latency
overflow
```

를 새로 관리해야 한다.

다음 Stage에서 본격적으로 다룬다.

## 118. DMA 전환 경계

DMA는 CPU byte-by-byte transfer 부담을 줄일 수 있지만:

```text
DMAMUX
TCD
buffer ownership
completion
lifecycle
```

가 필요하다.

DMA는 별도 후속 Stage로 분리한다.

## 119. 현재 과제와 확장안을 구분한다

실제 검증된 필수 과제:

```text
1 : LED ON
0 : LED OFF
t : Toggle
s : Status
h : Help
```

현재 verified 구현은 Blocking Polling이다.

이 문서의:

```text
Non-blocking
Explicit UI State
Error-aware Result
Timeout
```

은 학습 확장안이므로 Lab/Example에서 구현 완료로 과승격하지 않는다.

## 120. 현재 미검증 항목

- Non-blocking 후보 코드 Build/Board Run
- Timeout RX 구현
- Explicit prompt/UI state machine 구현
- Error-aware `UartRxResult` 구현
- Error counter runtime
- OR/NF/FE/PF actual runtime behavior
- mixed STAT safe clear implementation
- FIFO 적용 시 poll interval 변화
- Interrupt 전환 구현
- DMA 전환 구현

## 121. 이번 문서에서 제외한 항목

사용자 요청에 따라 제외:

- Oscilloscope
- Logic Analyzer latency 측정
- Hardware Debugger Register Watch 절차
- DATA Register 자동 Watch 실험
- Main-loop counter를 이용한 실측 비교
- Intentional Blocking 측정
- Overrun 유도
- Noise 유도
- Baud mismatch FE 유도
- Parity mismatch 유도
- Fault Injection
- Error recovery 실측
- Stage 14 Measurement / Debugging

위 실험들이 설명하려던 다음 개념은 유지한다.

```text
service latency
worst-case poll interval
overrun
timeout
throughput
buffer headroom
error fact / policy
```

## 122. 관련 문서

- [UART Frame, Signal and Timing Fundamentals](uart-frame-signal-and-timing.md)
- [S32K144 EVB LPUART Routing and OpenSDA](s32k144-evb-lpuart-routing-and-opensda.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](lpuart-clock-baud-oversampling-and-resynchronization.md)
- [LPUART TX/RX Data Path and Status Semantics](lpuart-tx-rx-data-path-and-status.md)
- [LPUART BAUD and CTRL Registers](../register-reference/lpuart-baud-control-registers.md)
- [LPUART STAT, DATA, FIFO and WATER Registers](../register-reference/lpuart-status-data-fifo-registers.md)

## 123. 핵심 정리

```text
Polling
≠
Blocking

Timeout
≠
Non-blocking

Non-blocking
≠
Overrun-free

Hardware Event
≠
CPU Service

FIFO
≠
Throughput 부족의 영구 해결

Error Flag
≠
Application Policy
```

현재 Blocking baseline은 학습 기준선으로 유지하고,
이후 단계에서 Polling service architecture를 Interrupt/Ring Buffer와 DMA로 확장한다.

## 124. 참고 자료

입력 학습 패키지:

- Stage 8A — Cookbook Boot / TX 실행 추적
- Stage 8B — Blocking RX / Echo 시간축
- Stage 8C — Blocking System Limits
- Stage 9A — Non-blocking Polling
- Stage 9B — Error-aware RX
- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- 입력 패키지가 사용한 구 S32K144 Reference Manual 자료
- 사용자 제공 Day 7 UART 실제 Build/Board 동작 코드

현재 환경:

- S32 Design Studio 3.6.6
- S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
