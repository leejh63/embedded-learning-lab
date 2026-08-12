---
title: S32K144 LPUART FIFO, Interrupt Service and Software Ring Buffers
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

# S32K144 LPUART FIFO, Interrupt Service and Software Ring Buffers

> [!NOTE]
> **Source / verification boundary**
>
> 이 문서는 Day 7 UART 학습 패키지의 Stage 11A, 11B, 11C를
> GitHub Concept 문서 구조로 재배치한 후보본이다.
>
> 현재 실제 Day 7 기준 코드는 **9600 baud / 8-N-1 / FIFO 미사용 /
> Interrupt 미사용 / DMA 미사용 / Blocking Polling**으로 Build 및 Board 동작이 확인되었다.
>
> 반면 이 문서의 FIFO Enable, RX/TX Interrupt, NVIC 연결,
> Software Ring Buffer, `TIE/TCIE` 기반 송신 구조는 학습 설계 단계이며
> 현재 실제 코드에서 구현·검증된 것으로 표현하지 않는다.
>
> 입력 패키지는 AN5413 Cookbook, S32K144 Reference Manual Rev.1 Draft H 등의
> 이전 자료를 포함한다. 현재 프로젝트 기준은 S32 Design Studio 3.6.6 /
> `S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06`이다.
>
> 정확한 LPUART1 IRQ 번호, Handler symbol, FIFO/Watermark 최신 field semantic,
> 현재 Vector 등록 방식은 **추가 확인 필요**로 유지한다.
>
> Oscilloscope, Logic Analyzer, Debug GPIO, Debugger Watch,
> IRQ latency 실측, Fault Injection 및 Stage 14 디버깅/측정 내용은 제외한다.

## 1. 문서 목적

Polling 단계에서는 CPU가 직접 다음 상태를 확인했다.

```text
RX:
RDRF?
 ↓
DATA Read

TX:
TDRE?
 ↓
DATA Write
```

Interrupt 구조에서는 Hardware data path 자체가 완전히 다른 것으로 바뀌는 것이 아니다.

달라지는 핵심은:

```text
언제 CPU를 호출하는가?
누가 DATA를 직접 읽고 쓰는가?
Hardware FIFO와 Software Queue 사이의 ownership을 어떻게 나누는가?
```

이다.

이 문서는 다음 흐름을 연결한다.

```text
Hardware FIFO
    ↓
Watermark
    ↓
Peripheral condition
    ↓
Local Interrupt Enable
    ↓
LPUART IRQ
    ↓
NVIC / Vector
    ↓
ISR
    ↓
Software RX/TX Ring
    ↓
Main / Application
```

그리고 RX와 TX에서 producer/consumer 방향이 어떻게 반대가 되는지 설명한다.

---

# Part I. FIFO를 Service Architecture 관점에서 다시 본다

## 2. FIFO Register 자체는 별도 Reference가 정본이다

FIFO/WATER의 offset, reset, field lookup은 다음 문서에서 관리한다.

- [LPUART STAT, DATA, FIFO and WATER Registers](../register-reference/lpuart-status-data-fifo-registers.md)

이 Concept 문서에서는 중복해서 field 표를 재작성하지 않고 다음에 집중한다.

```text
FIFO depth
→ service latency headroom

Watermark
→ IRQ service 빈도와 latency

COUNT
→ ISR이 실제로 drain/fill해야 할 양

Shift Register
→ FIFO count와 별도인 physical transmission stage
```

## 3. 입력 패키지의 FIFO Capability

입력 Stage 11A는 S32K144 LPUART에 대해:

```text
TX FIFO capability = 4 words
RX FIFO capability = 4 words
```

로 설명한다.

그러나:

```text
Capability
≠
Enable
```

이다.

입력 자료의 reset 해석에서는 `TXFE/RXFE=0`인 경우
실제 operation을 depth-1 legacy buffer 관점으로 본다.

이 4-word capability와 exact encoding은
현재 최신 RM/Header 직접 대조 전까지 검증 완료 상태로 올리지 않는다.

## 4. FIFO OFF와 FIFO ON

개념적으로:

```text
FIFO OFF
TX/RX receive/transmit staging
→ depth-1 legacy behavior

FIFO ON
TX/RX queue
→ multiple completed/queued words
```

이다.

External UART Frame은 그대로다.

```text
Start
Data
Stop
```

이 바뀌는 것이 아니라
LPUART 내부에서 Software가 service할 수 있는 buffering 깊이가 달라진다.

## 5. Hardware FIFO와 Shift Register는 분리한다

TX:

```text
SW / ISR
   ↓
TX FIFO
   ↓
TX Shift Register
   ↓
TXD
```

RX:

```text
RXD
 ↓
RX Shift Register
 ↓
RX FIFO
 ↓
ISR / SW
```

`TXCOUNT/RXCOUNT`는 FIFO/Buffer 쪽 상태를 나타내며
현재 Shift Register에서 진행 중인 word와 같은 상태로 보면 안 된다.

## 6. `TXCOUNT=0`은 Physical TX Complete가 아니다

가능한 상태:

```text
TXCOUNT = 0
TX FIFO = empty

하지만

TX Shift Register
= 마지막 byte 전송 중
```

이다.

따라서:

```text
TXCOUNT = 0
```

과:

```text
TC = 1
```

을 같은 완료 조건으로 쓰지 않는다.

## 7. `RXCOUNT=0`은 Receiver가 아무 것도 하고 있지 않다는 뜻이 아니다

가능한 상태:

```text
RXCOUNT = 0

하지만

RX Shift Register
= 현재 Frame 수신 중
```

이다.

COUNT는 completed/queued word 관점이고,
현재 진행 중인 Serial Frame은 별도 Hardware stage다.

## 8. Hardware FIFO는 Latency Headroom이다

RX FIFO가 여러 word를 저장할 수 있으면
CPU/ISR이 약간 늦어도 즉시 Overrun이 발생하지 않을 수 있다.

```text
Wire Producer
   ↓
RX FIFO
   ↓
ISR Consumer
```

에서 FIFO는 Producer와 Consumer의 짧은 timing 차이를 흡수한다.

## 9. Software Ring은 더 긴 Application Latency를 흡수한다

RX path:

```text
Wire
 ↓
Hardware RX FIFO
 ↓
ISR
 ↓
Software RX Ring in SRAM
 ↓
Main
```

Hardware FIFO는 Peripheral 내부의 짧은 buffer이고,
Software Ring은 Main/Application이 늦는 시간을 더 크게 흡수하기 위한 별도 queue다.

## 10. 어느 Buffer도 처리율 부족을 영구 해결하지 않는다

다음 상태가 장기간 유지되면:

```text
Average Producer Rate
>
Average Consumer Rate
```

유한 FIFO와 Ring은 결국 가득 찬다.

따라서:

```text
FIFO / Ring
= burst와 latency 흡수

FIFO / Ring
≠ steady-state throughput 부족 해결
```

이다.

---

# Part II. RX Watermark와 Interrupt

## 11. FIFO OFF의 RDRF

FIFO OFF에서는 입력 자료가 다음과 같이 설명한다.

```text
한 Character 완료
 ↓
RX Buffer에 completed word
 ↓
RDRF = 1
```

`RIE`는 이 RDRF를 만드는 기능이 아니다.

## 12. FIFO ON의 RDRF

입력 Stage 11A/11B의 학습식:

```text
RDRF = (RXCOUNT > RXWATER)
```

이다.

즉 FIFO ON에서는 RDRF를 단순히:

```text
RX data가 하나라도 존재함
```

으로만 보면 안 된다.

## 13. `RXWATER=1` 예

입력 자료의 예:

```text
RXWATER = 1

A 도착
RXCOUNT = 1
→ RXCOUNT > RXWATER 아님
→ RDRF가 아직 0일 수 있음

B 도착
RXCOUNT = 2
→ 2 > 1
→ RDRF service condition
```

이다.

이 exact threshold rule은 입력 패키지의 Draft RM 계보를 가지므로
최신 RM/Header 직접 검증 전까지 device-verified로 올리지 않는다.

## 14. Watermark를 높이는 이유

RX Watermark를 높이면 한 번의 service에서
여러 word를 batch 처리하기 쉬워진다.

```text
낮은 Watermark
→ 빠른 service
→ IRQ 빈도 증가 가능

높은 Watermark
→ batch 처리
→ IRQ 빈도 감소 가능
```

이다.

## 15. Watermark Trade-off

Watermark를 높이면 장점만 있는 것이 아니다.

```text
Watermark ↑
→ IRQ/DMA request 늦어짐
→ Receive latency 증가
→ FIFO full까지 남은 공간 감소
```

할 수 있다.

따라서:

```text
IRQ rate
Latency
Overflow headroom
Traffic pattern
```

을 함께 본다.

## 16. Interactive 한 글자 Command와 높은 Watermark

현재 Day 7 application은:

```text
1
0
t
s
h
```

같은 한 글자 command를 받는다.

만약 RX Watermark가 여러 byte를 요구한다면
한 글자만 입력하고 더 이상 byte가 오지 않을 때:

```text
FIFO에는 data 존재
하지만 watermark condition 미충족
```

상태가 생길 수 있다.

## 17. Partial FIFO 문제

예:

```text
RXWATER = 1
'A' 하나만 도착
RXCOUNT = 1
RDRF threshold 미충족
```

이면 interactive traffic이
추가 byte를 기다리는 것처럼 보일 수 있다.

이 때문에 Stream형 Traffic과 Interactive Traffic은
같은 Watermark policy가 최적이라고 가정하지 않는다.

## 18. RXIDEN의 역할 경계

입력 Stage 11A/11B는 `RXIDEN`을
partial RX FIFO가 남아 있고 line idle이 지속될 때
service request 기회를 만드는 기능과 연결한다.

즉:

```text
Watermark에 못 미친 partial data
+
Idle
→ service opportunity
```

관점이다.

정확한 encoding과 request condition은 최신 RM/Header 확인 대상이다.

---

# Part III. RX Interrupt 전체 경로

## 19. 전체 RX Interrupt Path

입력 Stage 11B의 핵심 경로:

```text
RX Frame / FIFO
      ↓
RDRF
      ↓
RIE
      ↓
LPUART IRQ Request
      ↓
NVIC
      ↓
Current VTOR / Vector Slot
      ↓
CPU Exception Entry
      ↓
LPUART ISR
      ↓
HW RX FIFO Drain
      ↓
Software RX Ring
      ↓
Main / Application
```

한 단계라도 끊기면
Application까지 byte가 전달되지 않는다.

## 20. Peripheral Event가 먼저다

순서:

```text
Receive Hardware/FIFO Condition
        ↓
RDRF
```

가 먼저다.

그 뒤:

```text
RIE = 1
```

이면 해당 condition을 CPU Interrupt Request path와 연결한다.

따라서:

```text
RIE가 RDRF를 만든다
```

고 설명하지 않는다.

## 21. `RIE`

역할:

```text
RDRF 계열 receive-data-ready condition
→ CPU IRQ Request에 연결
```

이다.

현재 verified baseline에서는:

```text
RIE = 0
```

이고 Polling으로 RDRF를 읽는다.

Interrupt 확장안에서만 RIE를 사용한다.

## 22. Error Interrupt Enable은 별도다

입력 Stage 11B는 다음을 분리한다.

```text
RIE
→ Receive Data Ready source

ORIE
→ Overrun error source

NEIE
→ Noise error source

FEIE
→ Framing error source

PEIE
→ Parity error source
```

즉:

```text
RIE=1
```

이라고 모든 Error Interrupt까지 자동으로 활성화되는 것은 아니다.

## 23. Peripheral Source와 NVIC Pending은 다른 State다

다음을 같은 bit처럼 생각하면 안 된다.

```text
LPUART Peripheral Source
RDRF / OR / ...
```

와:

```text
NVIC Pending
```

은 서로 다른 Hardware state다.

## 24. NVIC Pending만 Clear해도 Source가 남아 있으면 다시 요청될 수 있다

예:

```text
RDRF condition active
RIE = 1
NVIC pending 발생
```

여기서 NVIC pending만 지우고
RDRF source를 service하지 않으면:

```text
Peripheral condition 여전히 active
→ IRQ request 재발 가능
```

하다.

따라서 ISR에서는 **Peripheral source condition을 먼저 이해하고 service**해야 한다.

## 25. FIFO OFF에서는 DATA Read가 RX Source Service와 연결된다

FIFO OFF:

```text
RDRF = 1
 ↓
ISR
 ↓
DATA Read
 ↓
Receive Buffer consume
 ↓
RDRF source condition 내려감
```

관점으로 이해한다.

## 26. FIFO ON에서는 DATA Read 뒤 Count와 Watermark를 다시 본다

FIFO ON:

```text
DATA Read
→ RXCOUNT 감소
→ Watermark condition 재평가
```

된다.

따라서 FIFO ON ISR에서는 단순히:

```text
RDRF를 한 번 봄
→ DATA 한 번 Read
→ ISR 종료
```

로 충분한지 Traffic/Watermark 정책을 봐야 한다.

---

# Part IV. NVIC와 Vector Table 연결

## 27. LPUART IRQ는 Peripheral 안에서 끝나지 않는다

Interrupt가 실제 ISR까지 가려면:

```text
Peripheral local enable
+
NVIC enable
+
CPU interrupt mask 허용
+
올바른 priority
+
올바른 Vector Table
+
올바른 handler
```

가 필요하다.

## 28. External IRQ 번호 N의 NVIC Register Index

입력 Stage 11B의 일반 계산:

```text
NVIC register index = N / 32
NVIC bit position   = N % 32
```

이다.

정확한 **LPUART1 IRQ 번호 N 자체는 현재 device header/startup에서 확인해야 하며,
이 문서에서 추측하지 않는다.**

## 29. Vector Index

Cortex-M Vector Table에서
External IRQ 앞에 Core Exception slot이 존재하므로
입력 Stage 11B는:

```text
Vector Index = 16 + IRQ
```

로 정리한다.

## 30. Vector Byte Offset

32-bit Vector Entry를 기준으로:

```text
Byte Offset = 4 × (16 + IRQ)
```

이다.

정확한 IRQ 번호가 결정되어야 실제 slot을 계산할 수 있다.

## 31. VTOR

현재 project가 어느 Vector Table을 사용하고 있는지는
`SCB->VTOR`와 Startup/RTD 설정에 따라 달라질 수 있다.

입력 Stage 11B는 이전 LPIT 학습에서의 경험 때문에
RAM Vector Table / Runtime registration 가능성을 주의사항으로 둔다.

따라서 LPUART Interrupt를 구현할 때:

```text
Static Vector라고 자동 가정
```

하지 않고 현재 프로젝트의 실제 Vector management를 확인해야 한다.

## 32. 현재 LPUART1 IRQ / Handler Symbol은 미확정

현재 Source package는 정확한 LPUART1 IRQ number와
현재 RTD Project의 handler registration 방식을 확정하지 않는다.

따라서:

```text
LPUART1 IRQ Number = 추가 확인 필요
LPUART1 Handler Symbol = 추가 확인 필요
Vector registration method = 추가 확인 필요
```

로 유지한다.

## 33. Priority

Input Stage 11B는 S32K144 interrupt priority를 다루지만
현재 문서에서는 정확한 priority level 수를
현재 CMSIS/device header 검증 없이 강제하지 않는다.

핵심은:

```text
Priority는 IRQ가 발생했는지 여부와 별개
```

이고,
다른 higher-priority interrupt와의 관계가
service latency에 영향을 줄 수 있다는 것이다.

## 34. CPU Interrupt Mask

`PRIMASK`, `BASEPRI` 같은 CPU-side masking도
IRQ service latency에 영향을 줄 수 있다.

즉:

```text
Peripheral condition 발생
```

과:

```text
CPU가 즉시 ISR 진입
```

은 항상 같은 시점이라고 할 수 없다.

## 35. Interrupt Latency의 구성 요소

입력 Stage 11B가 나열한 요소:

```text
현재 실행 중인 instruction
CPU interrupt mask
Higher-priority ISR
NVIC priority
Exception entry
```

이다.

이번 문서에서는 이 latency를 실측하지 않고
FIFO headroom 설계에서 고려해야 하는 개념으로만 유지한다.

---

# Part V. FIFO ON RX ISR에서 `while(RDRF)`만 쓰면 생길 수 있는 문제

## 36. Watermark Flag와 FIFO Empty는 같은 조건이 아니다

입력 Stage 11B의 핵심 함정:

```text
RDRF
= Watermark service condition

RX FIFO Empty
= 실제 queued word가 하나도 없는 상태
```

는 같지 않을 수 있다.

## 37. `RXWATER=1`, A/B 예

초기:

```text
RXCOUNT = 2
RXWATER = 1
RDRF = 1
FIFO = [A][B]
```

ISR이 A를 읽으면:

```text
RXCOUNT = 1
```

이 된다.

입력 학습식:

```text
RDRF = (RXCOUNT > RXWATER)
```

이므로:

```text
1 > 1 = false
RDRF = 0
```

가 될 수 있다.

하지만:

```text
B는 아직 FIFO에 남아 있음
```

이다.

## 38. 따라서 `while(RDRF)`는 FIFO 전체 Drain과 같지 않을 수 있다

잘못된 단순화:

```text
while (RDRF)
{
    DATA Read
}
```

는 watermark 아래에 남은 partial word를
그대로 둘 수 있다.

## 39. 전체 Drain 조건

입력 Stage 11B는 전체 RX FIFO drain을 위해:

```text
RXCOUNT != 0
```

또는:

```text
RXEMPT == 0
```

같은 실제 FIFO non-empty 기준을 고려하도록 한다.

정확히 어떤 방법을 실제 코드에 사용할지는
최신 Header/field semantic 확인 후 정한다.

## 40. IRQ Trigger 조건과 ISR Drain 조건은 다를 수 있다

중요한 설계 패턴:

```text
IRQ를 발생시키는 조건
= Watermark

ISR 안에서 drain을 멈추는 조건
= FIFO Empty
```

가 될 수 있다.

즉 **IRQ Entry Condition**과 **Service Completion Condition**을
같은 Flag 하나로 고정하지 않는다.

---

# Part VI. DATA는 Word당 한 번 읽는다

## 41. DATA Read는 FIFO Pop이다

RX FIFO에서:

```text
DATA Read
→ current receive word consume
```

한다.

따라서 ISR에서 같은 word를
payload와 metadata 때문에 여러 번 읽으면 안 된다.

## 42. 잘못된 패턴

```c
payload = DATA;
metadata = DATA;
```

는 FIFO가 있다면:

```text
첫 Read → A
둘째 Read → B
```

가 될 수 있다.

## 43. Raw Snapshot

입력 Stage 11B가 권장하는 구조:

```c
raw = DATA;
```

를 word당 정확히 한 번 수행한다.

그 뒤:

```text
payload
NOISY
PARITYE
FRETSC
기타 per-word metadata
```

를 같은 raw snapshot에서 decode한다.

정확한 DATA field layout은 Register Reference의 검증 범위다.

## 44. RX ISR의 Hardware DATA Ownership

Interrupt RX에서는:

```text
ISR
= LPUART DATA direct-read owner
```

로 고정한다.

Main/Application은:

```text
Software RX Ring
```

만 읽는다.

## 45. Main과 ISR이 동시에 DATA를 Read하면 안 되는 이유

DATA Read는 receive element를 소비한다.

따라서:

```text
ISR도 DATA Read
Main도 DATA Read
```

하면 누가 어느 byte를 가져갔는지가 timing-dependent가 된다.

```text
Byte ownership
Ordering
Error metadata association
```

이 깨질 수 있다.

---

# Part VII. RX ISR의 최소 역할

## 46. ISR은 Application이 아니다

RX ISR의 역할은:

```text
Hardware Event를 빠르게 service
→ Data를 안전한 Software Queue로 이동
```

하는 것이다.

Command 의미를 해석하는 Application logic과 분리한다.

## 47. RX ISR에서 하지 않는 것

입력 Stage 11B는 다음을 ISR에서 피하도록 한다.

```text
Command parsing
긴 문자열 처리
Blocking TX
긴 printf
복잡한 Application policy
```

이유:

```text
ISR execution time 증가
→ 다른 interrupt latency 증가
→ RX hardware service headroom 감소
```

가능성이 있기 때문이다.

## 48. RX ISR의 최소 작업

입력 Stage 11B의 최소 역할:

```text
1. Interrupt source / receive state 확인
2. HW RX FIFO drain
3. DATA raw snapshot
4. Payload / error fact 추출
5. SW RX Ring push
6. Error / overflow counter update
7. 필요한 W1C 처리
8. Return
```

이다.

Application command parsing은 Main으로 넘긴다.

## 49. Error Fact와 Application Policy

ISR은:

```text
OR / NF / FE / PF가 있었다
```

는 Hardware fact를 기록할 수 있다.

하지만:

```text
이 byte를 버릴 것인가?
Parser를 reset할 것인가?
```

같은 Application policy는 가능하면 Main/Application layer에서 결정한다.

---

# Part VIII. Software RX Ring Buffer

## 50. RX Ring의 역할

RX path:

```text
Wire
 ↓
HW RX FIFO
 ↓
ISR
 ↓
SW RX Ring
 ↓
Main
```

에서 Software Ring은 ISR과 Main의 실행 시간을 분리한다.

## 51. Producer와 Consumer

RX Ring:

```text
Producer = ISR
Consumer = Main
```

이다.

ISR이 새 byte를 push하고
Main이 필요할 때 pop한다.

## 52. `head`와 `tail`

일반적인 one-slot-empty ring:

```text
head
→ Producer가 다음에 쓸 위치

tail
→ Consumer가 다음에 읽을 위치
```

로 사용한다.

## 53. Empty

```text
head == tail
→ Empty
```

로 정의한다.

## 54. Full

다음 head 위치를:

```text
nextHead
```

라고 하면:

```text
nextHead == tail
→ Full
```

로 정의한다.

## 55. One-slot-empty Policy

이 정책은:

```text
Empty
= head == tail
```

과:

```text
Full
= nextHead == tail
```

을 별도 count 없이 구분하기 위해
array slot 하나를 비워 둔다.

## 56. 64-byte Array의 Usable Capacity

입력 Stage 11B의 예:

```text
Physical array size = 64
One-slot-empty policy
→ Usable bytes = 63
```

이다.

이 값은 학습 예이며
최종 implementation의 ring 크기가 64로 확정되었다는 뜻은 아니다.

## 57. RX Ring Push

개념:

```text
ISR:
nextHead 계산
    ↓
Full?
 ┌──┴──┐
Yes   No
│      │
Overflow  buffer[head] = data
count     head = nextHead
```

이다.

## 58. RX Ring Pop

개념:

```text
Main:
head == tail?
 ┌────┴────┐
Yes       No
│          │
No Data    data = buffer[tail]
           tail = nextTail
```

이다.

## 59. Main은 Hardware DATA를 직접 읽지 않는다

RX Interrupt mode에서 Main의 input source:

```text
SW RX Ring
```

이다.

이 ownership rule을 고정하면
Hardware receive path와 Application processing path가 분리된다.

---

# Part IX. Hardware OR와 Software RX Ring Overflow는 다른 문제다

## 60. Hardware OR

Hardware Overrun은:

```text
Wire에서 새 data 도착
+
LPUART receive storage를 ISR/CPU가 제때 비우지 못함
```

과 연결된다.

원인 관점:

```text
IRQ/service latency가 너무 김
```

이다.

## 61. Software RX Ring Overflow

Software RX Ring Overflow는:

```text
ISR은 Hardware data를 성공적으로 읽음
+
Main이 SW Ring을 충분히 빨리 비우지 못함
```

과 연결된다.

원인 관점:

```text
Application consumer가 느림
```

이다.

## 62. 둘을 같은 Counter로 합치지 않는다

최소한:

```text
uartRxHardwareOverrunCount
uartRxSoftwareRingOverflowCount
```

처럼 계층을 분리해서 기록하는 설계가 유리하다.

두 실패는 해결 방법이 다르다.

## 63. Hardware OR를 줄이기 위한 방향

개념적으로:

```text
ISR latency 감소
Hardware FIFO 활용
Watermark 조정
Interrupt priority / masking 검토
DMA 등 service 방식 변경
```

을 고려할 수 있다.

실제 fault test는 이번 범위에서 제외한다.

## 64. Software Ring Overflow를 줄이기 위한 방향

개념적으로:

```text
Main consumer를 더 자주 실행
Ring capacity 조정
Application 처리량 개선
Drop / backpressure policy 설계
```

를 고려한다.

---

# Part X. RX Watermark + IRQ Batching

## 65. 한 Byte마다 IRQ를 받을 필요는 없다

FIFO와 Watermark를 사용하면:

```text
여러 RX word 누적
→ Watermark 도달
→ IRQ 한 번
→ ISR에서 여러 word drain
```

구조를 만들 수 있다.

## 66. `RXWATER=1`의 A/B Batching

입력 Stage 11B 예:

```text
A 도착
RXCOUNT=1
IRQ 없음 가능

B 도착
RXCOUNT=2
RDRF/IRQ condition

ISR
→ A Read
→ B Read
→ FIFO Empty
```

이다.

IRQ 한 번에 처리하는 byte 수가 늘어날 수 있다.

## 67. Batching의 Trade-off

장점:

```text
IRQ 횟수 감소
ISR entry overhead amortization
```

단점:

```text
첫 byte latency 증가
Overflow까지 남은 FIFO space 감소
Interactive one-byte command 지연 가능
```

이다.

## 68. Traffic Pattern에 따라 Watermark Policy가 달라진다

### Interactive

```text
1
0
t
s
h
```

처럼 짧고 드문 입력.

### Stream

지속적으로 여러 byte가 들어오는 데이터.

두 Traffic은:

```text
최적 Watermark
Idle handling
Latency 목표
```

가 다를 수 있다.

---

# Part XI. Interrupt Latency와 FIFO Time Headroom

## 69. FIFO Depth는 Byte 개수이지 시간 그 자체가 아니다

같은 4-word FIFO라도
Baud가 높아지면 같은 byte 수가 훨씬 짧은 시간 안에 채워진다.

## 70. 9600 baud 8-N-1

한 Character:

```text
10 line bits
```

목표 9600 baud:

```text
10 / 9600
≈ 1.0417 ms / byte
```

4 byte line-time 규모:

```text
약 4.17 ms
```

이다.

이는 protocol 계산값이며 실제 ISR latency 실측값이 아니다.

## 71. 115200 baud 8-N-1

한 Character:

```text
10 / 115200
≈ 86.8 us / byte
```

4 byte line-time 규모:

```text
약 347 us
```

이다.

같은 depth라도 9600보다 시간 headroom이 훨씬 짧다.

## 72. Baud를 높일수록 Service Deadline이 짧아진다

따라서:

```text
FIFO depth = 같음
```

이어도:

```text
Baud ↑
→ byte arrival interval ↓
→ IRQ/ISR service에 허용되는 시간 ↓
```

이다.

이 관점은 FIFO depth만 보고 system safety margin을 판단하지 않게 해 준다.

---

# Part XII. TX Interrupt의 전체 구조

## 73. Blocking TX에서 Interrupt TX로

Blocking TX:

```text
Main
 ↓
TDRE 기다림
 ↓
DATA Write
 ↓
다음 byte에서도 반복
```

Interrupt TX:

```text
Application
 ↓
SW TX Ring
 ↓
TIE/TDRE
 ↓
ISR
 ↓
DATA / HW TX FIFO
 ↓
TX Shift Register
 ↓
TXD
```

이다.

## 74. TX Ring은 Ownership Boundary다

Application은 Hardware DATA를 직접 계속 쓰지 않고:

```text
SW TX Ring에 publish
```

한다.

ISR이:

```text
SW TX Ring에서 pop
→ Hardware DATA/FIFO에 공급
```

한다.

## 75. TX Ring Producer / Consumer

TX Ring은 RX와 방향이 반대다.

```text
TX:
Producer = Main / Application
Consumer = ISR

RX:
Producer = ISR
Consumer = Main
```

이 대칭을 기억하면 ownership이 명확해진다.

---

# Part XIII. `TDRE ↔ TIE`

## 76. `TDRE`

FIFO OFF:

```text
TX Data Buffer가 다음 word를 받을 수 있음
```

FIFO ON:

```text
TXCOUNT <= TXWATER
```

에 따른 refill service condition으로 확장될 수 있다.

## 77. `TIE`

`TIE`는:

```text
TDRE service condition
→ CPU Interrupt Request path
```

에 연결한다.

즉:

```text
더 data를 공급할 수 있으니 ISR이 refill하라
```

는 성격의 Interrupt다.

## 78. `TIE`는 Physical Complete Interrupt가 아니다

`TIE`와:

```text
TCIE
```

를 구분한다.

```text
TIE  ↔ TDRE
TCIE ↔ TC
```

이다.

## 79. FIFO OFF TX IRQ Cycle

개념:

```text
TX Buffer Empty
 ↓
TDRE = 1
 ↓
TIE = 1
 ↓
IRQ
 ↓
ISR
 ↓
DATA Write
 ↓
TDRE deassert 가능
 ↓
Hardware가 word를 Shift stage로 이동
 ↓
Buffer가 다시 비면 TDRE reassert
```

이 반복으로 byte를 공급한다.

---

# Part XIV. Empty Interrupt Storm과 TIE Disable

## 80. TX Ring이 Empty인데 TIE를 켜 둔 경우

가능한 상태:

```text
SW TX Ring = empty
TDRE = 1
TIE = 1
```

이다.

Hardware는:

```text
"더 data를 받을 수 있음"
```

condition을 계속 만족한다.

하지만 ISR은 공급할 Software data가 없다.

## 81. Empty Interrupt Storm

이 상태에서 `TIE`를 계속 켜 두면:

```text
ISR 진입
→ Ring Empty
→ 넣을 Data 없음
→ Return
→ TDRE는 여전히 1
→ 다시 IRQ
```

같은 반복이 가능하다.

따라서 핵심 규칙:

```text
SW TX Ring Empty
→ TIE OFF
```

이다.

## 82. `TIE=0`이어도 Transmitter는 꺼지는 것이 아니다

다음을 구분한다.

```text
TE
= Transmitter Hardware Enable

TIE
= TDRE Interrupt Enable
```

따라서:

```text
TIE = 0
```

으로 해도 이미 Hardware FIFO/Shift Register에 들어간 data는
`TE=1`인 한 계속 전송될 수 있다.

## 83. 정상 Idle의 한 예

입력 Stage 11C:

```text
TDRE = 1
TC   = 1
TIE  = 0
```

은 자연스러운 idle 상태가 될 수 있다고 설명한다.

```text
Hardware는 비어 있음
Physical TX 완료
추가 refill IRQ는 꺼져 있음
```

이다.

---

# Part XV. Queue + Kick

## 84. TIE가 OFF인 Idle 상태에서 새 Data가 생기는 경우

Application:

```text
SW TX Ring에 새 byte push
```

했지만 `TIE=0`이면
ISR이 자동으로 refill을 시작할 trigger가 필요하다.

## 85. Kick

입력 Stage 11C의 기본 구조:

```text
1. Application이 data를 Ring에 publish
2. TIE enable
3. 이미 TDRE=1이면 IRQ가 발생할 수 있음
4. ISR이 Ring에서 pop해 DATA/FIFO에 공급
```

이를 `Queue + Kick`으로 정리한다.

## 86. 첫 Byte를 Main이 직접 DATA에 넣는 방식과의 경계

구현에 따라:

```text
Main이 첫 byte를 직접 Hardware에 넣고
나머지만 Interrupt로 처리
```

같은 설계도 생각할 수 있지만,
ownership을 단순하게 유지하려면:

```text
Application → Ring
ISR → Hardware DATA
```

로 일관되게 두는 편이 이해하기 쉽다.

현재 문서는 실제 구현을 확정하지 않고
source package의 Queue+Kick 구조를 기준으로 설명한다.

---

# Part XVI. Software TX Ring Buffer

## 87. TX Ring의 기본 구조

One-slot-empty 예:

```text
txBuffer[N]
txHead
txTail
```

이다.

## 88. TX Ring Empty

```text
txHead == txTail
```

이다.

## 89. TX Ring Full

```text
nextHead == txTail
```

이다.

## 90. Producer / Consumer

```text
Main
→ txHead 쪽에 Push

ISR
→ txTail 쪽에서 Pop
```

한다.

## 91. Main의 Push

개념:

```text
nextHead 계산
 ↓
Full?
 ┌──┴──┐
Yes   No
│      │
accept 실패  buffer[head] = byte
           head = nextHead
```

이다.

## 92. ISR의 Pop

개념:

```text
head == tail?
 ┌────┴────┐
Yes       No
│          │
TIE off    byte = buffer[tail]
           tail = nextTail
           DATA/FIFO write
```

이다.

---

# Part XVII. TX 완료 상태는 최소 네 단계로 나눈다

## 93. 완료라는 단어 하나를 쓰지 않는다

TX에서는 다음이 서로 다른 시점이다.

```text
1. Application Queue 완료
2. SW TX Ring Empty
3. HW FIFO/Buffer Empty
4. Physical Transmission Complete / TC
```

앞 단계가 끝났다고 뒤 단계까지 끝난 것은 아니다.

## 94. Application Queue 완료

예:

```text
"HELLO"를 모두 SW Ring에 복사 완료
```

했다는 뜻이다.

이 순간:

```text
Wire 전송이 시작되지 않았을 수도 있음
```

이다.

## 95. SW TX Ring Empty

ISR이:

```text
H
E
L
L
O
```

를 모두 Software Ring에서 꺼내 Hardware로 넘겼다는 뜻이다.

하지만 Hardware 내부:

```text
TX FIFO
TX Shift Register
```

에는 아직 data가 남아 있을 수 있다.

## 96. HW FIFO / Buffer Empty

Hardware queue가 비었다는 뜻이다.

그러나 마지막 word가:

```text
TX Shift Register에서 전송 중
```

일 수 있다.

따라서 HW FIFO Empty도 TC와 같지 않다.

## 97. Physical `TC`

`TC=1`은 입력 Stage 11C에서:

```text
Queued transmit data 없음
+
Shift Register activity 완료
+
TXD physical frame 완료
```

관점으로 사용한다.

즉 네 단계 중 가장 뒤의 완료 조건이다.

## 98. 관계

개념적인 시간 순서:

```text
Application Queue Done
        ≤
SW Ring Empty
        ≤
HW FIFO/Buffer Empty
        ≤
TC
```

각 구간이 0이 될 수도 있지만
개념상 동일한 event로 합치지 않는다.

---

# Part XVIII. `TC ↔ TCIE`

## 99. `TCIE`

`TCIE`는:

```text
TC physical completion condition
→ CPU Interrupt Request
```

에 연결하는 enable이다.

## 100. TCIE를 항상 켜둘 필요는 없다

Idle 상태에서도 TC가 1일 수 있으므로
physical completion event가 필요할 때만 TCIE를 사용한다.

입력 Stage 11C의 기본 policy:

```text
마지막 Software data를 Hardware에 공급
 ↓
TIE off
 ↓
필요하면 TCIE on
 ↓
TC 발생
 ↓
Physical completion 후처리
 ↓
TCIE off
```

이다.

정확한 source clear/IRQ semantic은 최신 RM 확인 대상이다.

## 101. TC가 필요한 Use Case

입력 Stage 11C가 든 예:

```text
RS-485 Driver Enable 해제
Half-duplex direction 변경
TX Pin reconfiguration
Peripheral Clock disable
Power-down
```

이다.

공통점:

```text
마지막 Stop bit가 실제로 끝나기 전에 TX path를 끊으면 안 됨
```

이다.

현재 Day 7 VCOM LED command baseline에는
이 후처리가 필요하지 않다.

---

# Part XIX. FIFO ON TX Refill

## 102. FIFO ON에서 TDRE는 Empty Flag가 아니다

입력 Stage 11A/11C의 학습식:

```text
TDRE = (TXCOUNT <= TXWATER)
```

이다.

따라서:

```text
TDRE = 1
```

이어도 TX FIFO에 일부 word가 남아 있을 수 있다.

## 103. `TXWATER=0` 예

입력 Stage 11C는 다음 함정을 설명한다.

```text
TXWATER = 0
TDRE = 1
 ↓
DATA 한 byte Write
 ↓
TXCOUNT = 1
 ↓
1 <= 0 false
 ↓
TDRE = 0
```

이때 FIFO depth가 4라면
free slot이 더 남아 있을 수 있다.

## 104. `while(TDRE)`만으로 FIFO를 최대 채우지 못할 수 있다

따라서 FIFO를 적극적으로 batch fill하려면:

```text
TXCOUNT < FIFO depth
+
SW TX Ring not empty
```

같은 실제 free-space 기준을 고려할 수 있다.

정확한 FIFO depth/COUNT field 사용은 최신 RM/Header 검증 후 구현한다.

## 105. IRQ Trigger 조건과 ISR Fill 조건을 분리한다

RX와 동일한 패턴:

```text
IRQ Entry
→ TDRE Watermark condition

ISR Refill
→ 실제 FIFO free space가 있는 동안
```

처럼 Trigger와 Service loop condition이 다를 수 있다.

---

# Part XX. TX Hardware Overflow와 Software Ring Full

## 106. `TXOF`

입력 Stage 11A/11C:

```text
TXOF
= Hardware TX FIFO가 수용 가능한 것보다 더 write한 driver/service 문제
```

와 연결한다.

## 107. SW TX Ring Full

```text
Application producer
>
UART/ISR consumer
```

상황에서 Software queue가 가득 찬 것이다.

## 108. 둘을 분리한다

```text
TXOF
= Hardware FIFO service 계층

SW TX Ring Full
= Application / Software queue 계층
```

이다.

원인과 해결 방향이 다르다.

---

# Part XXI. Interrupt를 써도 API가 Blocking일 수 있다

## 109. Interrupt 사용 여부와 Caller Blocking 여부는 별개다

예:

```c
while (tx_ring_full())
{
}
```

로 free space를 기다리는 Queue API라면
Hardware 송신은 Interrupt로 진행해도
Application caller는 Blocking된다.

## 110. Non-blocking Queue API

완전 Non-blocking 방향:

```text
현재 available space 확인
→ 가능한 byte만 enqueue
→ accepted byte count/status Return
```

이다.

## 111. Partial Accept

예:

```text
Message length = 20
현재 Ring free space = 8
```

이면 정책에 따라:

```text
8 byte만 accept
accepted = 8
```

를 return할 수 있다.

나머지 12 byte를 어떻게 할지는 상위 layer가 결정한다.

## 112. Retry Policy

상위 layer가:

```text
남은 byte를 다음 loop에서 재시도
```

할 수 있다.

## 113. Drop Policy

일부 logging처럼
재시도가 중요하지 않은 데이터라면:

```text
일부/전체 drop
+
drop counter
```

policy를 선택할 수도 있다.

이것은 UART Hardware가 정하는 것이 아니라 Application policy다.

## 114. Ring을 크게 만드는 것의 Trade-off

Ring을 키우면 burst 흡수 능력은 늘지만:

```text
SRAM 사용량 증가
queue latency 증가 가능
근본적인 sustained throughput 부족은 그대로
```

이다.

---

# Part XXII. Queue + Kick Race

## 115. TX에는 Main과 ISR이 같은 State Transition에 참여한다

중요한 순간:

```text
Main
→ 새 byte publish
→ TIE enable

ISR
→ Ring empty 판단
→ TIE disable
```

이 서로 겹칠 수 있다.

## 116. Lost-kick Race

가능한 개념 race:

```text
ISR이 Ring empty라고 봄
        ↓
Main이 새 byte publish
        ↓
Main/ISR interleaving
        ↓
최종 TIE가 OFF로 남음
        ↓
Ring에는 data가 있는데 TX service가 시작되지 않음
```

같은 상태를 고려해야 한다.

정확한 race sequence는 구현에 따라 달라질 수 있지만
source package의 핵심은 **publish와 kick/disable transition이 synchronization 대상**이라는 점이다.

## 117. `volatile`은 Mutex가 아니다

입력 Stage 11C:

```text
volatile
→ compiler access/observation 의미
```

이지:

```text
atomic multi-step synchronization
mutex
critical section
```

을 제공하지 않는다고 구분한다.

## 118. 짧은 Critical Section

Queue publish와 TIE kick처럼
Main/ISR이 공유하는 짧은 transition은
필요한 경우 Critical Section으로 보호한다.

입력 package는:

```text
PRIMASK
CMSIS
RTD protection
```

같은 방법을 후보로 언급한다.

현재 프로젝트에 실제로 어떤 API를 사용할지는
현재 CMSIS/RTD 구성을 확인한 뒤 결정한다.

## 119. Critical Section은 짧게 유지한다

Interrupt를 오래 막으면:

```text
RX IRQ latency 증가
Hardware FIFO headroom 감소
다른 interrupt latency 증가
```

할 수 있다.

따라서 보호 범위는:

```text
shared state publish/update에 필요한 최소 구간
```

으로 제한하는 설계가 중요하다.

---

# Part XXIII. RX/TX Ring 전체 Application Path

## 120. RX에서 TX까지

Interrupt 기반 Echo/Command system을 확장하면:

```text
PC
 ↓
RX Wire
 ↓
LPUART RX Shift/FIFO
 ↓
RX IRQ
 ↓
RX ISR
 ↓
SW RX Ring
 ↓
Main / Command Parser
 ↓
SW TX Ring
 ↓
TX IRQ
 ↓
TX ISR
 ↓
LPUART TX FIFO/Shift
 ↓
TX Wire
 ↓
PC
```

가 된다.

## 121. Main의 역할

Main/Application:

```text
RX Ring pop
Command parse
LED state 변경
Response 생성
TX Ring enqueue
```

를 담당한다.

## 122. RX ISR의 역할

```text
Hardware RX service
RX FIFO drain
SW RX Ring push
```

에 집중한다.

## 123. TX ISR의 역할

```text
SW TX Ring pop
HW TX FIFO refill
Ring empty면 TIE off
필요 시 completion stage로 전환
```

에 집중한다.

## 124. Hardware DATA Ownership

Interrupt mode:

```text
RX DATA Read owner = RX ISR
TX DATA Write owner = TX ISR
```

로 정하면
Main과 Hardware Register access 책임이 분리된다.

---

# Part XXIV. 긴 Help String

## 125. Blocking Baseline의 Help

현재 `h` command는 긴 Help String을
Blocking `UART_SendString()`으로 출력한다.

9600 baud에서는 wire rate 자체가 낮기 때문에
긴 문자열은 main loop latency를 크게 만들 수 있다.

## 126. Interrupt TX의 Help

Interrupt TX에서는:

```text
Main
→ Help text를 SW TX Ring에 enqueue
→ Return

ISR
→ UART Hardware가 받을 수 있을 때 refill
```

구조를 만들 수 있다.

## 127. Help가 Ring Free Space보다 큰 경우

명시적 policy가 필요하다.

예:

```text
Partial enqueue
Retry
Larger ring
Drop/error return
```

이다.

Interrupt를 쓴다고 메시지 크기 제한이 자동으로 사라지는 것은 아니다.

---

# Part XXV. `HELLO` 시간축

## 128. Queue 직후

Application:

```text
H E L L O
```

를 SW TX Ring에 넣고 return할 수 있다.

그 순간 아직:

```text
Wire = idle
```

일 수도 있다.

## 129. 첫 TX IRQ

`TIE`가 enable되고 `TDRE` condition이 active면
ISR이 service를 시작한다.

```text
SW Ring:
H E L L O
 ↓
ISR pop H
 ↓
DATA / FIFO write
```

이다.

## 130. H가 Hardware로 이동한 뒤

가능한 상태:

```text
SW Ring = E L L O
HW FIFO/Buffer = H 또는 다음 stage
TX Shift = H serialization 시작 가능
```

이다.

## 131. E/L/L/O 진행

각 service에서:

```text
SW Ring pop
→ Hardware queue에 공급
```

가 반복된다.

LPUART는 이전 word를 wire로 보내는 동안
Software/ISR이 다음 word를 공급할 수 있다.

## 132. SW Ring Empty

ISR이 마지막 `O`를 Software Ring에서 꺼낸 순간:

```text
SW Ring = empty
```

가 된다.

그러나:

```text
HW FIFO
Shift Register
```

에는 아직 `O` 또는 앞선 byte가 남아 있을 수 있다.

## 133. 마지막 Shift

마지막 byte가 TX Shift Register에서:

```text
Start
Data
Stop
```

으로 실제 전송된다.

## 134. TC

마지막 Stop까지 완료된 뒤에야
physical completion 관점의 `TC`를 사용한다.

따라서:

```text
Queue complete
< SW Ring empty
< physical TC
```

관계를 개념적으로 구분한다.

---

# Part XXVI. RX와 TX의 대칭 / 비대칭

## 135. RX

```text
Wire Producer
→ HW FIFO
→ ISR Producer
→ SW RX Ring
→ Main Consumer
```

이다.

## 136. TX

```text
Main Producer
→ SW TX Ring
→ ISR Consumer
→ HW FIFO
→ Wire Consumer
```

이다.

## 137. 같은 Ring 자료구조라도 Ownership 방향이 반대다

RX:

```text
ISR writes head
Main advances tail
```

TX:

```text
Main writes head
ISR advances tail
```

라는 식으로 책임이 뒤집힌다.

실제 variable naming/implementation은 최종 코드 설계에서 결정한다.

---

# Part XXVII. Source Condition과 Service Condition을 구분한다

## 138. RX

```text
RDRF / Watermark
→ IRQ Entry Condition

RXCOUNT / RXEMPT
→ FIFO Drain Completion Condition 후보
```

이다.

## 139. TX

```text
TDRE / Watermark
→ IRQ Entry Condition

TXCOUNT < depth
→ FIFO Fill 가능 조건 후보

SW Ring Empty
→ TIE disable condition
```

이다.

## 140. Physical Completion

TX에서는 추가로:

```text
TC
```

가 실제 wire completion condition으로 따로 존재한다.

즉 한 flag로 모든 service state를 설명하지 않는다.

---

# Part XXVIII. Error와 Overflow 계층

## 141. RX Hardware Overrun

```text
Hardware FIFO/Buffer service failure
```

이다.

## 142. RX Software Ring Overflow

```text
Main/Application consumer failure
```

이다.

## 143. TX Hardware FIFO Overflow

```text
Driver/ISR이 HW FIFO capacity를 넘겨 write
```

한 문제다.

## 144. TX Software Ring Full

```text
Application producer가 UART consumer보다 빠름
```

과 연결된다.

## 145. 각각 Counter를 분리할 이유

각 실패는 다른 병목을 뜻한다.

```text
RX OR
→ Hardware service latency

RX SW overflow
→ Main consumer latency

TXOF
→ Hardware refill logic

TX SW full
→ Application producer/backpressure
```

이다.

하나의 `uart_error`로 합치면 병목 위치를 잃는다.

---

# Part XXIX. Polling → Interrupt에서 변하지 않는 것

## 146. UART Wire Protocol

Interrupt를 사용해도:

```text
9600
8-N-1
Start/Data/Stop
```

은 그대로다.

## 147. TX/RX Hardware Pipeline

```text
DATA
Buffer/FIFO
Shift Register
TXD/RXD
```

구조도 그대로다.

## 148. 바뀌는 것은 Service Ownership

Polling:

```text
Main
→ DATA 직접 service
```

Interrupt:

```text
ISR
→ DATA 직접 service

Main
→ Software Queue service
```

로 바뀐다.

이 경계를 명확히 하는 것이 Interrupt 설계의 핵심이다.

---

# Part XXX. 현재 Day 7 실습과의 경계

## 149. 현재 Verified Baseline

실제 Build/Board 동작 확인된 범위:

```text
LPUART1
PTC6 RX
PTC7 TX
9600 8-N-1
Polling
FIFO 미사용
Interrupt 미사용
DMA 미사용

1 : Blue LED ON
0 : Blue LED OFF
t : Toggle
s : Status
h : Help
```

이다.

## 150. 이번 문서의 설계 확장

아직 verified implementation이 아닌 범위:

```text
FIFO Enable
RXWATER / TXWATER policy
RXIDEN
RIE / TIE / TCIE
ORIE / NEIE / FEIE / PEIE
LPUART1 exact IRQ
NVIC configuration
Vector registration
RX ISR
TX ISR
RX Software Ring
TX Software Ring
Queue + Kick
Critical Section
Non-blocking TX Queue
TC completion callback/state
```

이다.

## 151. 현재 구현 코드로 바로 합치지 않는 이유

정확한:

```text
LPUART1 IRQ Number
IRQ Handler Symbol
Current Vector Table management
Current RTD Header field macro
FIFO/Watermark current-Revision semantic
```

이 아직 직접 확인되지 않았다.

따라서 Concept를 먼저 구조화하고
실제 code candidate는 검증 가능한 별도 후속 실습으로 둔다.

---

# Part XXXI. 현재 단계에서 의도적으로 제외한 내용

## 152. Hardware Debugging 제외

제외:

```text
ISR 미진입 Debug checklist
무한 재진입 Debug checklist
Register Watch
Debug GPIO pulse
ISR execution time 측정
IRQ latency 측정
PTC6/PTC7 waveform 측정
```

## 153. Fault Test 제외

제외:

```text
Overrun 강제 재현
Software Ring overflow 강제 재현
Noise / FE / PF fault injection
```

## 154. Measurement 제외

제외:

```text
9600/115200 실제 IRQ latency 측정
FIFO headroom 실제 측정
Queue-done / TC 실제 timing 측정
Oscilloscope
Logic Analyzer
```

단, 이러한 실험이 확인하려던 **architecture 관계와 계산상 시간 척도**는 유지했다.

---

# Part XXXII. 관련 문서

## 155. Concept

- [UART Frame, Signal and Timing Fundamentals](uart-frame-signal-and-timing.md)
- [S32K144 EVB LPUART Routing and OpenSDA](s32k144-evb-lpuart-routing-and-opensda.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](lpuart-clock-baud-oversampling-and-resynchronization.md)
- [LPUART TX/RX Data Path and Status Semantics](lpuart-tx-rx-data-path-and-status.md)
- [LPUART Polling, Super-Loop Limits and Error-Aware Receive](lpuart-polling-and-error-handling.md)

## 156. Register Reference

- [LPUART BAUD and CTRL Registers](../register-reference/lpuart-baud-control-registers.md)
- [LPUART STAT, DATA, FIFO and WATER Registers](../register-reference/lpuart-status-data-fifo-registers.md)
- [NVIC / SCB / Vector Table](../register-reference/nvic-scb-vector-table.md)

`nvic-scb-vector-table.md`는 실제 저장소의 기존 Reference이며
이번 UART 후보 패키지에는 복사하지 않았다.

---

# Part XXXIII. 핵심 구조

## 157. RX

```text
PTC6
 ↓
RX Shift Register
 ↓
RX FIFO
 ↓
RDRF / Watermark
 ↓
RIE
 ↓
LPUART IRQ
 ↓
NVIC / Vector
 ↓
RX ISR
 ↓ DATA read owner
SW RX Ring
 ↓
Main
 ↓
Command Parser
```

## 158. TX

```text
Main / Application
 ↓
SW TX Ring
 ↓
Queue + Kick
 ↓
TIE
 ↓
TDRE / Watermark
 ↓
LPUART IRQ
 ↓
TX ISR
 ↓ DATA write owner
TX FIFO
 ↓
TX Shift Register
 ↓
PTC7
```

Physical completion이 필요하면:

```text
last SW data supplied
 ↓
TIE off
 ↓
TCIE on
 ↓
TC
 ↓
completion action
 ↓
TCIE off
```

를 별도 상태로 본다.

## 159. Ring Ownership

```text
RX Ring
ISR  → producer
Main → consumer

TX Ring
Main → producer
ISR  → consumer
```

## 160. 완료 상태

```text
Queue accepted
≠
SW Ring empty
≠
HW FIFO empty
≠
TC
```

## 161. Overflow 상태

```text
RX OR
≠
RX SW Ring overflow

TXOF
≠
TX SW Ring full
```

---

# Part XXXIV. 정리

## 162. 핵심 규칙

1. FIFO capability와 FIFO enable은 다르다.
2. FIFO count와 Shift Register activity를 같은 상태로 보지 않는다.
3. Watermark는 Service Request timing을 바꾸며 external UART Frame은 바꾸지 않는다.
4. RX Watermark를 높이면 IRQ 수를 줄일 수 있지만 latency와 overflow headroom trade-off가 생긴다.
5. Interactive one-byte input은 partial FIFO 문제를 별도로 고려해야 한다.
6. RIE는 RDRF를 생성하지 않고 RDRF source를 IRQ path에 연결한다.
7. Peripheral source와 NVIC pending은 서로 다른 state다.
8. 정확한 LPUART1 IRQ number와 current Vector registration은 아직 확인하지 않았다.
9. FIFO ON에서 `while(RDRF)`만으로 전체 FIFO drain이 보장되지 않을 수 있다.
10. RX DATA는 word당 한 번 읽고 payload/metadata를 같은 raw snapshot에서 decode한다.
11. RX Interrupt에서는 ISR만 Hardware DATA를 읽고 Main은 SW RX Ring만 소비한다.
12. RX Ring은 `ISR producer / Main consumer`다.
13. TX Ring은 `Main producer / ISR consumer`다.
14. TX `TIE`는 `TDRE` refill interrupt이며 physical completion interrupt가 아니다.
15. SW TX Ring이 empty면 TIE를 끄는 것이 Interrupt storm 방지의 핵심이다.
16. Idle에서 새 TX data를 publish하면 Queue + Kick으로 service를 다시 시작한다.
17. TX completion은 Queue, SW Ring, HW FIFO, TC의 여러 단계로 분리한다.
18. Physical completion이 필요할 때 `TC/TCIE`를 별도 사용한다.
19. Interrupt를 사용해도 Ring-full에서 기다리면 API는 Blocking일 수 있다.
20. `volatile`은 Main/ISR multi-step synchronization을 대신하지 않는다.
21. Queue + Kick 공유 transition에는 짧은 Critical Section이 필요할 수 있다.
22. Hardware overflow와 Software queue overflow를 별도 counter/원인으로 관리한다.
23. FIFO와 Ring은 latency를 흡수하지만 sustained throughput 부족을 영구 해결하지 않는다.
24. 현재 실제 Day 7 verified baseline은 여전히 Polling이며 IRQ/Ring은 후속 구현 대상이다.

## 163. 참고 자료

입력 학습 패키지:

- Stage 11A — FIFO / WATER / COUNT / Watermark
- Stage 11B — RX Interrupt / NVIC / ISR / RX Ring
- Stage 11C — TX Interrupt / TX Ring / TIE / TCIE / TC
- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- S32K144EVB-Q100 Schematic Rev.C1
- 입력 패키지가 사용한 S32K144 Reference Manual Rev.1 Draft H
- S32K1xx Data Sheet Rev.15 식별정보

현재 개발 기준:

- S32 Design Studio 3.6.6
- S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
- S32K144EVB-Q100
