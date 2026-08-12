---
title: S32K144 LPUART TX/RX Data Path and Status Semantics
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

# S32K144 LPUART TX/RX Data Path and Status Semantics

> [!NOTE]
> **Source / verification boundary**
>
> 이 문서는 Day 7 UART 패키지의 Stage 5, Stage 6, Stage 7B 일부,
> `DATA Register Read/Write` Q&A 및 Stage 11A의 FIFO 구조 일부를
> GitHub Concept 문서로 재구성한 후보본이다.
>
> 실제 Day 7 한 글자 명령 코드는 Build와 Board 동작이 확인된 기준 코드지만,
> 입력 학습 패키지의 Register 상세 설명은 AN5413 Cookbook,
> S32K144 Reference Manual Rev.1 Draft H 등 이전 자료 계보가 섞여 있다.
> 현재 프로젝트는 S32 Design Studio 3.6.6 /
> `S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06`을 기준으로 한다.
>
> 따라서 이 문서에서는 **데이터 경로와 상태 의미를 설명**하고,
> 정확한 offset/field/access semantic은 별도 LPUART Register Reference에서 관리한다.
> 최신 RM/Header 직접 대조가 끝나지 않은 세부 조건은 검증 완료로 표현하지 않는다.

## 1. 문서 목적

UART 코드를 보면 다음 두 줄이 매우 단순해 보인다.

```c
IP_LPUART1->DATA = data;
received = (uint8_t)IP_LPUART1->DATA;
```

하지만 이 두 access는 일반 RAM의 같은 변수에 값을 쓰고 다시 읽는 동작이 아니다.

LPUART 내부에서는 송신과 수신이 서로 다른 Hardware pipeline으로 진행된다.

```text
TX:
CPU / ISR / DMA
      ↓
DATA Write
      ↓
TX Data Buffer / FIFO
      ↓
TX Shift Register
      ↓
Frame serialization
      ↓
PTC7 / TXD

RX:
PTC6 / RXD
      ↓
Start / Sampling / Decode
      ↓
RX Shift Register
      ↓
RX Data Buffer / FIFO
      ↓
DATA Read
      ↓
CPU / ISR / DMA
```

이 문서의 목적은 다음을 시간축으로 설명하는 것이다.

- `DATA Write`와 `DATA Read`가 왜 다른 내부 Hardware를 선택하는가
- TX Data Buffer와 TX Shift Register가 왜 분리되어 있는가
- `TDRE`와 `TC`가 왜 서로 다른 완료 상태인가
- RX Shift Register와 RX Data Buffer의 역할이 왜 다른가
- `RDRF`, `RAF`, `OR`, `NF`, `FE`, `PF`가 어느 시점을 표현하는가
- FIFO를 켜면 `TDRE/RDRF`의 의미가 왜 watermark 기준으로 확장되는가
- Polling / Interrupt / DMA가 결국 같은 DATA path의 **소유자** 문제로 연결되는 이유

## 2. 현재 Day 7 기준

현재 실제 코드의 UART 설정:

```text
Peripheral : LPUART1
RX         : PTC6 / ALT2
TX         : PTC7 / ALT2
Baud       : target 9600
Format     : 8-N-1
Method     : Blocking Polling
FIFO       : 사용하지 않는 baseline
Interrupt  : 사용하지 않음
DMA        : 사용하지 않음
```

현재 코드가 실제로 사용하는 LPUART 상태:

```text
TX:
STAT.TDRE 확인
→ DATA Write

RX:
STAT snapshot
→ RDRF 확인
→ DATA Read
→ 필요 시 OR clear
```

즉 현재 실습은 복잡한 IRQ/DMA 구조보다
**LPUART Hardware가 언제 다음 byte를 받을 수 있는지 직접 Polling**하는 구조다.

## 3. Memory-Mapped Peripheral은 일반 RAM과 다르다

CPU 입장에서는 LPUART Register도 주소 공간에 매핑되어 있으므로
load/store 명령으로 접근한다.

그러나 address decode 이후 동작은 RAM과 다르다.

일반 RAM:

```text
CPU Write address X
      ↓
Memory Cell X에 값 저장

CPU Read address X
      ↓
Memory Cell X의 현재 값 반환
```

Peripheral Register:

```text
CPU access address X
      ↓
Peripheral register decode
      ↓
Read인가 Write인가?
      ↓
Hardware가 정한 동작 수행
```

따라서 같은 주소라도 Read와 Write가 서로 다른 내부 회로를 구동할 수 있다.

## 4. `DATA`는 하나의 평범한 저장 Cell이 아니다

Day 7 학습에서 가장 중요한 구분:

```text
CPU Write DATA
→ Transmit Data Buffer / FIFO에 송신 word 공급

CPU Read DATA
→ Receive Data Buffer / FIFO에서 수신 word 소비
```

즉 다음 사고는 틀리다.

```c
IP_LPUART1->DATA = 'A';
x = IP_LPUART1->DATA;

/* x가 방금 쓴 'A'라고 기대 */
```

이 주소는 일반 SRAM처럼
`write한 값을 같은 storage cell에서 read back`하는 용도로 해석하지 않는다.

내부 개념:

```text
                    LPUART DATA address
                           │
                 ┌─────────┴─────────┐
                 │                   │
              CPU Write           CPU Read
                 │                   │
                 ▼                   ▼
          TX Buffer / FIFO     RX Buffer / FIFO
```

## 5. 왜 같은 주소에 Read/Write를 겹쳐 둘 수 있는가

CPU Bus transaction에는 address뿐 아니라 access direction이 존재한다.

개념적으로 Peripheral은:

```text
Address = DATA
+
Write transaction
→ TX path

Address = DATA
+
Read transaction
→ RX path
```

처럼 구분할 수 있다.

이 구조를 이해하면 `DATA`라는 이름 때문에
송수신 저장소가 하나라고 착각하지 않게 된다.

## 6. TX 전체 Pipeline

송신은 다음 단계로 나눈다.

```text
Software byte
    ↓
DATA Write
    ↓
TX Data Buffer / FIFO
    ↓
TX Shift Register
    ↓
Start / Data / Stop serialization
    ↓
PTC7 / TXD
```

CPU가 `DATA`에 `'A'`를 write했다고 해서
CPU가 Start bit, D0~D7, Stop bit를 직접 하나씩 Pin에 쓰는 것이 아니다.

CPU는 Parallel word를 공급하고
LPUART Hardware가 Baud timing에 맞춰 직렬 Frame을 만든다.

## 7. TX Data Buffer의 역할

TX Data Buffer는 **다음에 보낼 word가 대기하는 staging area**다.

FIFO를 사용하지 않는 baseline에서는
이를 depth-1 전송 대기 공간으로 이해한다.

개념:

```text
CPU
 ↓ DATA Write
[ TX Data Buffer ]
         ↓
[ TX Shift Register ]
         ↓
       TXD
```

이 대기 공간이 있기 때문에
현재 byte가 wire에서 전송되는 동안 다음 byte 준비와 일부 동작을 겹칠 수 있다.

## 8. TX Shift Register의 역할

TX Shift Register는 현재 전송 중인 word를
시간 순서의 Serial Frame으로 내보내는 실제 전송 stage다.

```text
Parallel byte
    ↓
TX Shift Register
    ↓
Start
D0
D1
...
D7
Stop
    ↓
TXD
```

따라서:

```text
TX Buffer가 비어 있음
```

과:

```text
TX Pin의 물리 전송이 끝남
```

은 같은 상태가 아니다.

## 9. Buffer와 Shift Register를 왜 분리하는가

만약 하나의 storage만 사용한다면
현재 byte의 모든 bit가 wire로 나갈 때까지
다음 byte를 준비하지 못할 수 있다.

Buffer와 Shift stage를 분리하면:

```text
TX Shift Register : A 전송 중
TX Data Buffer    : B 대기
CPU               : 다른 작업 또는 C 준비
```

같은 pipeline이 가능하다.

이 구조가 `TDRE`와 `TC`를 서로 분리해서 이해해야 하는 이유다.

## 10. A/B/C 문자열의 시간축

개념적인 `"ABC"` 전송:

```text
시간 t0
Buffer = A
Shift  = empty

시간 t1
Shift  = A
Buffer = empty
→ 다음 DATA write 가능

시간 t2
Shift  = A
Buffer = B

시간 t3
A 완료
Shift  = B
Buffer = empty
→ 다음 DATA write 가능

시간 t4
Shift  = B
Buffer = C

...

마지막 C의 Stop 완료
→ physical transmission complete
```

중요한 점:

```text
Software가 모든 byte를 DATA에 공급 완료
```

와:

```text
마지막 byte의 Stop까지 wire에 전송 완료
```

는 시간적으로 다를 수 있다.

## 11. `TDRE`의 핵심 의미

현재 FIFO OFF baseline에서 입력 자료와 실제 코드는 `TDRE`를 다음 의미로 사용한다.

```text
TDRE = 1
→ TX Data Buffer가 다음 DATA Write를 받을 수 있음

TDRE = 0
→ 다음 word를 바로 공급할 상태가 아님
```

현재 실제 송신 함수:

```c
while ((IP_LPUART1->STAT & UART_STAT_TDRE_MASK) == 0u)
{
}

IP_LPUART1->DATA = (uint32_t)(uint8_t)data;
```

즉 Software가 확인하는 것은:

```text
"이전 문자 전체가 wire에서 끝났는가?"
```

가 아니라:

```text
"다음 word를 TX data path에 공급할 수 있는가?"
```

이다.

## 12. `TDRE=1`이어도 wire는 전송 중일 수 있다

예:

```text
Shift Register = 'A' 전송 중
TX Buffer      = empty
```

이면 다음 byte를 넣을 공간이 있으므로 `TDRE=1`일 수 있다.

그러나 A의 Start/Data/Stop은 여전히 PTC7에서 진행 중일 수 있다.

따라서:

```text
TDRE = ready for more data
```

이지:

```text
TDRE = physical TX idle
```

이 아니다.

## 13. `TC`의 핵심 의미

입력 학습 패키지에서 `TC`는
전송 queue뿐 아니라 Shift Register의 실제 serial activity까지 끝난 상태와 연결한다.

개념:

```text
TC = 1
→ queued transmit data 없음
→ current shift activity 완료
→ 마지막 Stop까지 완료된 physical completion 관점
```

따라서 `TDRE`와 역할이 다르다.

| 상태 | 질문 |
|---|---|
| TDRE | 다음 데이터를 공급해도 되는가? |
| TC | 마지막 물리 전송까지 끝났는가? |

## 14. 왜 매 Byte마다 `TC`를 기다리지 않는가

연속 문자열을 보낼 때 각 byte마다 `TC`까지 기다리면
Buffer/Shift pipeline을 활용하지 못한다.

일반적인 연속 공급 개념:

```text
TDRE 기다림
→ DATA에 A
→ TDRE 기다림
→ DATA에 B
→ TDRE 기다림
→ DATA에 C
```

마지막으로 정말 physical completion이 필요한 시점에만
`TC`가 중요한 조건이 된다.

## 15. `TC`가 특히 중요한 종류의 동작

입력 자료는 다음 예를 `TC`가 필요한 상황으로 연결한다.

- 마지막 byte 이후 Pin 기능을 바꾸는 경우
- 전송 직후 Peripheral Clock/Power를 끄려는 경우
- Half-duplex 방향 전환
- RS-485와 같이 Driver Enable 해제 시점이 중요한 경우

공통점:

```text
Software queue 처리 완료
```

가 아니라:

```text
마지막 Stop bit가 실제로 나갔는가?
```

가 중요하다는 것이다.

현재 Day 7 LED 명령 baseline에서는 이러한 종료 절차를 구현하지 않는다.

## 16. TX Enable과 TX Service 방식은 다른 설정이다

다음 개념을 분리한다.

```text
TE
= Transmitter 자체를 활성화

TIE
= TX service condition을 Interrupt Request에 연결

TDMAE
= TX service condition을 DMA Request 경로에 연결
```

현재 baseline:

```text
TE    = enabled
TIE   = disabled
TDMAE = disabled
```

즉 Transmitter Hardware는 동작하지만
Software가 Polling으로 DATA를 공급한다.

## 17. CPU와 LPUART는 같은 속도로 직렬 전송을 실행하지 않는다

CPU가 `DATA`를 write한 뒤:

```text
CPU
→ 다음 C instruction 실행 가능

LPUART
→ 약 9600 baud timing으로 frame 전송
```

이 가능하다.

9600 8-N-1에서 한 Character는 약 1 ms 규모의 line time을 사용하지만
CPU가 모든 그 시간을 Pin을 직접 토글하며 소비하는 것은 아니다.

Blocking Polling에서 CPU가 낭비하는 시간은
**Hardware 전송 자체**가 아니라 특정 flag를 기다리는 Busy Wait 때문이다.

## 18. RX 전체 Pipeline

수신은 송신의 역방향처럼 보이지만
단순히 Shift Register를 반대로 사용하는 것 이상으로
Start detection과 sampling이 추가된다.

```text
PTC6 / RXD
    ↓
Start detection
    ↓
Oversampling / bit timing
    ↓
RX Shift Register
    ↓
Frame decode
    ↓
RX Data Buffer / FIFO
    ↓
RDRF / error status
    ↓
DATA Read
    ↓
Software
```

## 19. RX Shift Register

RX Shift Register는 현재 wire에서 들어오는
Start/Data/Stop을 따라가며 **현재 수신 중인 word**를 구성한다.

즉 frame이 아직 끝나지 않았다면
그 data는 completed receive word로서 Software에 전달된 것이 아니다.

이 상태를 다음과 구분한다.

```text
RX Shift Register
= 지금 수신 중

RX Data Buffer / FIFO
= 이미 frame 수신이 완료되어 Software가 가져갈 수 있는 word
```

## 20. RX Data Buffer

frame이 유효하게 완료되면 수신 word는
Software가 읽을 수 있는 receive storage로 이동한다.

FIFO OFF baseline 개념:

```text
RX Shift Register
   ↓ completed word
RX Data Buffer
   ↓
DATA Read
```

이 때문에 현재 code는 `RDRF`를 기다린 뒤 `DATA`를 읽는다.

## 21. `RDRF`는 Start 순간 Flag가 아니다

현재 code의 의미:

```text
RDRF = 1
→ Software가 읽을 completed receive data가 있음
```

Start edge가 보였다고 바로 `RDRF=1`이 되는 것으로 해석하지 않는다.

Frame이 RX Hardware에서 처리되고
receive data가 Software-readable storage에 준비되는 시점과 연결한다.

현재 코드:

```c
if ((status & UART_STAT_RDRF_MASK) != 0u)
{
    received = (char)(uint8_t)IP_LPUART1->DATA;
}
```

## 22. `DATA Read`는 수신 데이터를 소비하는 동작이다

`DATA` read는 단순 관찰이 아니다.

현재 FIFO OFF baseline에서 입력 패키지와 코드의 사용 모델은:

```text
RDRF = 1
      ↓
DATA Read
      ↓
RX Data Buffer의 현재 word 소비
      ↓
다음 receive state로 진행
```

이다.

따라서 DATA를 읽는 주체는 명확해야 한다.

## 23. RX에서도 Shift와 Buffer를 분리해야 한다

가능한 상태:

```text
RX Data Buffer = A
RX Shift       = B 수신 중
```

Software가 A를 아직 읽지 않았더라도
Hardware는 다음 B Frame을 수신하고 있을 수 있다.

이 구조가 throughput을 높여 주지만
동시에 **A를 언제까지 Software가 소비해야 하는가**라는 service deadline을 만든다.

## 24. 9600 baud에서 RX service time scale

8-N-1 목표 9600 baud:

```text
약 1.0417 ms / character
```

연속으로 byte가 들어오면
새 completed word가 약 1 ms 간격으로 만들어질 수 있다.

따라서 Polling code가 너무 오랫동안 RX Data를 소비하지 않으면
Hardware receive storage가 부족해질 수 있다.

이것이 Interrupt / DMA / FIFO를 학습하는 출발점이다.

## 25. Overrun의 구조

입력 패키지의 핵심 설명:

```text
A가 RX Data Buffer에 아직 남아 있음
        +
B의 receive가 완료됨
        +
B를 보관할 공간이 없음
        ↓
Overrun
```

핵심은:

```text
Wire에 B가 도착했다
```

와:

```text
Software가 B를 보존할 수 있었다
```

는 별개라는 것이다.

## 26. `OR` — Receiver Overrun

`OR`는 Receive storage를 제때 서비스하지 못한
Hardware-level overrun과 연결한다.

입력 자료의 학습 예:

```text
A = 이미 Buffer에 있음
B = 다음 Frame 완료
공간 없음
→ A는 기존 storage에 남음
→ B는 잃을 수 있음
→ OR set
```

정확한 device-specific flag set/clear sequence는
Register Reference에서 별도로 추적한다.

## 27. `OR`와 Software Ring Overflow는 다른 계층이다

후속 Interrupt/Ring Buffer 구조에서는 두 overflow가 따로 존재할 수 있다.

```text
LPUART Hardware OR
= Hardware receive storage를 제때 비우지 못함

Software Ring Overflow
= ISR 등이 Hardware에서는 data를 읽었지만
  SRAM software queue가 가득 참
```

따라서 둘을 같은 `UART overflow` 하나로 합치지 않는다.

현재 Stage에서는 Ring Buffer 구현 자체는 다루지 않는다.

## 28. `RAF` — Receiver Active 관점

입력 Stage 6는 `RAF`를 Receiver Active Flag로 분류한다.

이 값을 `RDRF`와 같은 것으로 해석하지 않는다.

가능한 개념 상태:

```text
RAF = 1, RDRF = 0
→ Receiver가 현재 frame을 처리 중일 수 있지만
  completed word는 아직 Software에 준비되지 않음

RAF = 0, RDRF = 1
→ 현재 line receive activity는 끝났지만
  이전 completed word가 Software에 남아 있을 수 있음
```

정확한 set/clear timing은 최신 RM 확인 대상이다.

## 29. `NF`, `FE`, `PF`

입력 패키지는 RX 오류 상태를 다음처럼 구분한다.

### NF

```text
Noise 관련 sampling disagreement 관점
```

Noise indication이 있다고 해서
decoded data가 반드시 틀렸다고 단정하지 않는다.

### FE

```text
Frame의 Stop 위치 등에서 기대한 framing condition 불일치
```

Baud mismatch, frame format mismatch, noise 등의 상황과 연결될 수 있다.

### PF

```text
Parity 설정을 사용하는 경우 parity mismatch
```

현재 Day 7은 `8-N-1`, 즉 No Parity이므로
정상 baseline에서 PF는 주된 runtime condition이 아니다.

이 문서에서는 Fault Injection이나 실제 오류 재현은 다루지 않는다.

## 30. Error 상태와 수신 Word의 관계

수신 처리에서 중요한 설계 질문:

```text
오류 flag만 볼 것인가?
payload만 볼 것인가?
둘을 같은 receive event의 metadata로 보존할 것인가?
```

입력 Stage 6/7B는 `DATA`의 상위 side-information field를 이용해
수신 word와 error/idle context가 연결될 수 있음을 설명한다.

현재 한 글자 명령 baseline에서는:

```text
(char)(uint8_t)IP_LPUART1->DATA
```

형태로 low 8-bit payload를 사용한다.

고급 오류 처리에서는 raw receive word를 한 번 snapshot한 뒤
payload와 metadata를 같은 raw value에서 해석해야 할 수 있다.

정확한 DATA field layout은 Register Reference에서 관리한다.

## 31. 같은 DATA를 여러 번 Read하면 안 되는 이유

FIFO가 활성화된 상황에서는 특히 중요하다.

```text
raw1 = DATA;  // A 소비
raw2 = DATA;  // B 소비 가능
```

일 수 있다.

따라서:

```text
payload를 얻으려고 DATA 한 번
error metadata를 얻으려고 DATA 또 한 번
```

과 같은 패턴은
같은 word의 두 속성을 읽는 동작이라고 보장할 수 없다.

기본 원칙:

```c
raw = DATA;          /* one receive access */
payload = decode(raw);
metadata = decode(raw);
```

이다.

## 32. DATA Path의 Ownership

`DATA`는 side effect가 있는 I/O endpoint이므로
누가 access하는지 명확해야 한다.

### Polling

```text
Main loop / polling function
→ DATA owner
```

### Interrupt

```text
ISR
→ Hardware receive DATA를 소비
→ Main/Application은 Software queue를 소비
```

### DMA

```text
DMA
→ DATA와 SRAM 사이 transfer owner
→ CPU는 buffer completion/ownership을 관리
```

따라서 다음 같은 혼합은 위험한 구조가 될 수 있다.

```text
Main도 DATA Read
ISR도 DATA Read
DMA도 DATA Read
```

각 access가 실제 receive element를 소비할 수 있기 때문이다.

현재 Day 7 baseline은 **Polling function 하나가 RX DATA owner**다.

## 33. TX에도 동일한 Ownership 문제가 있다

TX에서도 DATA에 값을 공급하는 주체를 하나의 policy로 정한다.

```text
Polling
→ CPU function이 DATA write

Interrupt TX
→ ISR이 DATA write

DMA TX
→ eDMA가 DATA write
```

Main/ISR/DMA가 무계획하게 동시에 DATA를 쓰면
송신 순서와 queue 상태를 추적하기 어렵다.

이 문서에서는 후속 Interrupt/DMA 구현을 하지 않고
ownership 원칙만 유지한다.

## 34. FIFO를 켜면 Buffer가 여러 Entry로 확장된다

입력 Stage 11A는 S32K144 LPUART가
TX/RX 각각 4-word FIFO capability를 갖는 것으로 설명한다.

하지만:

```text
FIFO capability가 존재
```

와:

```text
현재 FIFO 기능이 enable
```

은 다른 말이다.

현재 Day 7 baseline은 FIFO 미사용 구조다.

개념:

```text
FIFO OFF
TX/RX storage → depth-1 legacy behavior

FIFO ON
TX/RX queued storage → multiple entries
```

정확한 capability, enable field, reset 상태는
최신 RM/Header 재검증 대상으로 유지한다.

## 35. FIFO가 켜지면 `TDRE`가 Watermark 조건으로 확장된다

FIFO OFF:

```text
TDRE
≈ 다음 TX DATA를 받을 공간이 있는가?
```

입력 Stage 11A의 FIFO ON 모델:

```text
TDRE = (TXCOUNT <= TXWATER)
```

즉 `TDRE=1`이더라도:

```text
TX FIFO가 완전히 empty
```

라는 뜻이 아닐 수 있다.

오히려:

```text
queued TX word 수가 설정한 낮은 threshold 이하
→ 더 넣어 달라는 service condition
```

로 해석해야 한다.

## 36. FIFO가 켜지면 `RDRF`도 Watermark 조건으로 확장된다

입력 Stage 11A의 FIFO ON 모델:

```text
RDRF = (RXCOUNT > RXWATER)
```

예:

```text
RXWATER = 1
RXCOUNT = 1
→ threshold를 넘지 않음
→ RDRF가 아직 0일 수 있음

RXCOUNT = 2
→ threshold 초과
→ RDRF service condition
```

따라서 FIFO ON에서는:

```text
RDRF=0
```

이라고 해서:

```text
RX FIFO에 word가 하나도 없음
```

이라고 단정할 수 없다.

이 조건은 입력 패키지가 Draft RM 기반으로 학습한 내용이므로
최신 RM/Header 직접 검증 전에는 확정 device rule로 과승격하지 않는다.

## 37. `TXCOUNT/RXCOUNT`와 Shift Register

입력 Stage 11A의 핵심 개념:

```text
TXCOUNT / RXCOUNT
= FIFO/Buffer 안의 queued/completed word 수

현재 TX/RX Shift Register에서 진행 중인 word
= count와 별도
```

따라서:

```text
TXCOUNT = 0
```

이 곧:

```text
TX wire idle
```

이라는 뜻은 아니다.

마지막 word가 Shift Register에서 나가는 중일 수 있다.

## 38. FIFO Empty와 `TC`를 구분한다

입력 Stage 11A는 `TXEMPT/RXEMPT`를
FIFO/Buffer empty 상태와 연결한다.

TX의 중요한 구분:

```text
TXEMPT = 1
→ queued FIFO/Buffer가 비어 있을 수 있음

TC = 0
→ Shift Register는 아직 마지막 frame 전송 중일 수 있음
```

즉:

```text
FIFO Empty
≠
Physical Transmission Complete
```

이다.

## 39. FIFO는 Latency Headroom이지 처리율 마법이 아니다

Hardware FIFO의 장점:

```text
짧은 Software service 지연을 흡수
```

Software Ring Buffer의 장점:

```text
SRAM을 이용해 더 긴 Application latency를 흡수
```

하지만 둘 다 다음 상황을 영구 해결하지 못한다.

```text
Producer average rate
>
Consumer average rate
```

버퍼는 backlog가 차는 시간을 늦출 뿐
steady-state 처리율 부족 자체를 없애지 않는다.

## 40. Hardware FIFO와 Software Ring을 구분한다

```text
Hardware FIFO
= LPUART 내부
= DATA / COUNT / WATER / hardware flag와 직접 연결

Software Ring
= SRAM
= ISR/Main/Task 사이의 software ownership 구조
```

Stage 11B/11C의 Interrupt/Ring Buffer는
이 문서 이후 별도의 Concept 문서로 분리한다.

## 41. `RXUF`와 `OR`도 반대 방향의 문제다

입력 Stage 11A는 다음을 구분한다.

```text
OR
= Producer가 들어오는데 Hardware receive storage를 제때 비우지 못함
= overrun / overflow 방향

RXUF
= Consumer가 실제 FIFO에 있는 것보다 더 읽으려 함
= underflow 방향
```

이 둘을 같은 `RX error` 하나로 해석하지 않는다.

## 42. `TXOF`도 Software Queue Full과 다르다

입력 Stage 11A에서 `TXOF`는
Hardware TX FIFO가 수용 가능한 것보다 더 쓰려 한 상황과 연결한다.

반면 Software TX Ring이 full인 것은
SRAM software queue의 capacity 문제다.

```text
Hardware TX FIFO overflow
≠
Software TX queue full
```

이 계층 구분은 후속 Interrupt/DMA 학습에서도 유지한다.

## 43. 현재 코드의 TX/RX 흐름

### TX

```text
UART_SendChar()
    ↓
STAT.TDRE Polling
    ↓
DATA Write
    ↓
TX Buffer
    ↓
TX Shift Register
    ↓
PTC7
```

### RX

```text
UART_ReceiveChar()
    ↓
STAT snapshot
    ↓
RDRF 확인
    ↓
DATA Read
    ↓
uint8_t payload
    ↓
필요 시 OR 처리
```

현재 actual code는 FIFO/IRQ/DMA를 사용하지 않으므로
이 단순한 baseline이 이후 확장 비교의 기준이다.

## 44. 현재 `STAT` Snapshot을 먼저 읽는 이유

실제 코드:

```c
status = IP_LPUART1->STAT;
```

한 번 읽은 값을:

```text
RDRF 판단
OR 판단
Software 관찰 상태
```

에 재사용한다.

이것은 서로 다른 순간의 STAT를 여러 번 읽는 것보다
하나의 polling iteration에서 동일 snapshot을 기준으로 판단하기 쉽다.

단, `STAT` 안에는 live status, event/error, configuration 성격이 섞여 있으므로
정확한 write semantic은 Register Reference에서 따로 다룬다.

## 45. 현재 코드의 `OR` 처리 경계

현재 코드에서는 실제 사용하는 STAT의 R/W configuration field가 없다는
프로젝트 가정 아래:

```c
IP_LPUART1->STAT = UART_STAT_OR_MASK;
```

형태로 OR W1C clear를 수행한다.

하지만 입력 Stage 7B는 `STAT` 전체가 순수 status-only register가 아니므로
이 형태를 **모든 LPUART 설정에 그대로 적용할 수 있는 범용 패턴**으로 가르치지 않는다.

즉:

```text
현재 baseline 코드에서의 제한된 사용
```

과:

```text
STAT의 일반적인 안전 write policy
```

를 분리한다.

정확한 W1C + R/W field 보존 방식은 Register Reference에서 관리한다.

## 46. Polling / IRQ / DMA는 Data Path 자체를 바꾸는가

근본적인 UART wire protocol과 Shift Register 역할은 그대로다.

달라지는 것은 주로 service owner와 data movement 방식이다.

```text
Polling
CPU가 flag 확인 후 DATA access

Interrupt
Hardware condition → IRQ
ISR이 DATA access / Software queue service

DMA
Hardware request → DMA
DMA가 DATA ↔ SRAM transfer
```

따라서 학습 순서는:

```text
Data Path 이해
→ Flag 의미 이해
→ Polling
→ IRQ / FIFO
→ DMA
```

가 자연스럽다.

## 47. 이 문서에서 의도적으로 제외하는 범위

사용자 요청에 따라 다음은 이 문서에서 제외한다.

- Oscilloscope 측정
- Logic Analyzer 측정
- Pin waveform Debugging 절차
- 실제 Overrun Fault Injection
- 실제 Baud mismatch Error 실험
- Noise Injection
- COM Port troubleshooting
- Stage 14 측정/디버깅

또한 다음 구현은 후속 Stage에서 다룬다.

- Non-blocking Polling API
- RX Interrupt
- TX Interrupt
- Software Ring Buffer 구현
- FIFO Interrupt service
- DMA
- Ping-Pong Buffer
- Line Command Parser

## 48. 관련 Register Reference

이 Concept 문서는 Register의 lookup 정본이 아니다.

다음 문서로 역할을 나눈다.

- [LPUART BAUD and CTRL Registers](../register-reference/lpuart-baud-control-registers.md)
- [LPUART STAT, DATA, FIFO and WATER Registers](../register-reference/lpuart-status-data-fifo-registers.md)

Clock와 Frame 배경:

- [UART Frame, Signal and Timing Fundamentals](uart-frame-signal-and-timing.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](lpuart-clock-baud-oversampling-and-resynchronization.md)

## 49. 핵심 관계도

```text
                         TX
CPU / ISR / DMA
      │
      │ DATA Write
      ▼
TX Buffer / FIFO  ←── TDRE / TXCOUNT / TXWATER
      │
      ▼
TX Shift Register
      │
      ├──────────────→ TC
      ▼
PTC7 / TXD


                         RX
PTC6 / RXD
      │
      ▼
RX Shift Register  ←── RAF
      │
      ▼
RX Buffer / FIFO   ←── RDRF / RXCOUNT / RXWATER
      │
      │ DATA Read
      ▼
CPU / ISR / DMA

오류 상태:
OR / NF / FE / PF
```

## 50. 정리

Day 7 UART의 TX/RX 내부 구조에서 가장 중요한 것은
Register 이름을 외우는 것이 아니라 **상태가 어느 Hardware 단계의 상태인지 구분하는 것**이다.

```text
TDRE
→ 다음 TX Data 공급 가능성

TC
→ 마지막 physical transmission 완료 관점

RDRF
→ completed RX data service 가능성

RAF
→ Receiver active 관점

OR
→ receive storage service 지연에 따른 overrun

DATA Write
→ TX path

DATA Read
→ RX path
```

FIFO를 켜면:

```text
TDRE / RDRF
→ 단순 depth-1 empty/data-ready 의미에서
→ COUNT/WATER 기반 service condition으로 확장
```

되고,

```text
Polling / IRQ / DMA
→ 같은 DATA path를 어떤 주체가 service하는가
```

의 문제로 이어진다.

이 구분을 기준으로 다음 단계의
Blocking/Non-blocking Polling, Interrupt, Ring Buffer, DMA를 연결한다.

## 51. 참고 자료

입력 학습 패키지에서 사용한 자료:

- Day 7 Stage 5 — TX 내부 구조
- Day 7 Stage 6 — RX 내부 구조
- Day 7 Stage 7B — STAT / DATA
- Day 7 Stage 11A — FIFO / WATER 중 Register 관련 부분
- Q&A — `LPUART1->DATA` Read/Write가 같은 storage가 아닌 이유
- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- 입력 패키지가 사용한 S32K144 Reference Manual Rev.1 Draft H
- S32K1xx Data Sheet Rev.15 식별정보

현재 코드 기준:

- S32 Design Studio 3.6.6
- S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
- 사용자 제공 Day 7 UART 실제 Build/Board 동작 코드
