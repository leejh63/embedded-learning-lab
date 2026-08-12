---
title: S32K144 LPUART DMA Integration, Fixed-Block Transfer and Ping-Pong Buffering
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

# S32K144 LPUART DMA Integration, Fixed-Block Transfer and Ping-Pong Buffering

> [!IMPORTANT]
> **Implementation / verification boundary**
>
> 이 문서는 Day 7 UART 학습 패키지의 Stage 12A, 12B, 12C, 12D를
> GitHub Concept 문서 구조로 재배치한 후보본이다.
>
> 현재 실제 Day 7 기준 코드는 **9600 baud / 8-N-1 / Polling /
> Interrupt 미사용 / DMA 미사용** 상태로 Build 및 Board 동작이 확인되었다.
>
> 원본 패키지에는 RX DMA, TX DMA, Ping-Pong DMA의 `candidate.c`가 존재하지만,
> 이 코드는 현재 RTD 프로젝트에서 Build/Board 검증된 기준 코드가 아니다.
> 따라서 이 문서에서 설계 자료로만 사용하며 `examples/`에 verified code로 넣지 않는다.
>
> 입력 패키지는 AN5413 Cookbook과 S32K144 Reference Manual Rev.1 Draft H 등
> 이전 자료 계보를 포함한다. 현재 프로젝트 기준은
> S32 Design Studio 3.6.6 /
> `S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06`이다.
>
> 다음 항목은 **추가 확인 필요**로 유지한다.
>
> - LPUART1 RX exact DMAMUX request source
> - LPUART1 TX exact DMAMUX request source
> - current DMAMUX instance symbol / field macro
> - current eDMA instance / TCD symbol
> - exact DMA channel IRQ / vector / handler symbol
> - current LPUART DATA DMA access-width requirement
> - RIDMAE End-of-Packet가 eDMA CITER/DONE/ERQ에 미치는 정확한 동작
>
> Oscilloscope, Logic Analyzer, Debugger Watch, Fault Injection,
> DMA timing 실측, Stage 14 디버깅/측정은 의도적으로 제외한다.

## 1. 문서 목적

UART DMA를 이해할 때 가장 먼저 버려야 하는 생각은:

```text
DMA = UART의 새로운 통신 방식
```

이다.

UART wire protocol은 그대로다.

```text
Start
Data
Stop
```

도 그대로이고,
LPUART의 RX/TX Shift Register도 그대로다.

DMA에서 바뀌는 핵심은:

```text
누가 DATA Register와 SRAM 사이의 반복적인 data movement를 수행하는가?
```

이다.

Polling:

```text
CPU
→ RDRF/TDRE 확인
→ DATA access
→ SRAM/Application
```

Interrupt:

```text
LPUART condition
→ IRQ
→ CPU ISR
→ DATA access
→ Software Ring
```

DMA:

```text
LPUART condition
→ DMA Request
→ DMAMUX
→ eDMA Channel/TCD
→ DATA ↔ SRAM
```

이다.

이 문서에서는 다음을 연결한다.

```text
LPUART DMA Request
        ↓
DMAMUX
        ↓
eDMA Hardware Request
        ↓
TCD
        ↓
Fixed-block RX/TX
        ↓
Major Completion
        ↓
Ping-Pong / Ownership
        ↓
Variable-Length RX / IDLE / RIDMAE
```

---

# Part I. Polling / Interrupt / DMA의 차이

## 2. Polling RX

Polling RX:

```text
LPUART RX Hardware
 ↓
RDRF
 ↓
CPU가 Poll
 ↓
CPU가 DATA Read
 ↓
CPU가 SRAM/Application으로 저장
```

이다.

CPU가:

```text
Event 확인
+
Data copy
```

를 모두 담당한다.

## 3. Interrupt RX

Interrupt RX:

```text
LPUART RX Hardware
 ↓
RDRF
 ↓
RIE / IRQ
 ↓
CPU ISR
 ↓
CPU가 DATA Read
 ↓
CPU가 SW Ring에 저장
```

이다.

Interrupt는 Event 도착을 CPU에 알려 주지만
Data copy 자체는 여전히 CPU instruction이 수행한다.

## 4. DMA RX

DMA RX:

```text
LPUART RX Hardware
 ↓
RDRF 계열 DMA request condition
 ↓
RDMAE
 ↓
DMAMUX
 ↓
eDMA
 ↓
LPUART DATA Read
 ↓
SRAM Write
```

이다.

byte마다 CPU가 DATA를 읽고 SRAM에 쓰지 않아도 된다.

## 5. 핵심 비교

```text
Polling
Event check : CPU
Data copy   : CPU

Interrupt
Event notify: Hardware → CPU IRQ
Data copy   : CPU ISR

DMA
Event request: Peripheral Hardware
Data copy    : eDMA Hardware
```

이다.

DMA를 써도 CPU 역할이 사라지는 것은 아니다.

CPU는 여전히:

```text
TCD 설정
Buffer lifecycle
Completion 처리
Error policy
Application parsing
Ownership
```

을 관리한다.

---

# Part II. 기존 eDMA 문서와의 역할 분리

## 6. 일반 eDMA 원리는 기존 문서가 정본이다

저장소에는 이미 다음 일반 eDMA Concept가 존재한다.

- [eDMA Architecture, TCD and Transfer Flow](../edma/edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing, Modulo, Scatter-Gather and BWC](../edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- [DMAMUX and Peripheral DMA Requests](../edma/dmamux-and-peripheral-dma-requests.md)
- [eDMA / DMAMUX Register Reference](../register-reference/edma-dmamux-registers.md)

따라서 이 문서에서는 `TCD가 무엇인가`를 처음부터 다시 복제하지 않고
**UART에 연결했을 때 주소와 request 조건이 어떻게 정해지는가**에 집중한다.

## 7. eDMA는 별도 Bus Master다

기존 eDMA 학습의 핵심 원칙을 UART에 적용한다.

```text
CPU
= TCD / policy 설정

eDMA
= 실제 bus read/write 실행

DMAMUX
= Peripheral request routing

LPUART
= DMA request source + DATA endpoint
```

이다.

DMA가 동작하는 동안 CPU는 다른 instruction을 실행할 수 있지만,
CPU와 eDMA가 동일한 SRAM/Peripheral bus resource를 동시에 요구하면
arbitration 영향이 존재할 수 있다.

---

# Part III. LPUART DMA Request

## 8. `RDMAE`

입력 Stage 12A의 핵심:

```text
RDMAE = 1
```

은 Receiver sampling이나 RDRF 자체를 만드는 기능이 아니다.

개념:

```text
LPUART RX Hardware
→ Frame complete / receive service condition
→ RDRF 계열 condition
→ RDMAE가 이 condition을 DMA request path에 연결
```

이다.

## 9. `TDMAE`

동일하게:

```text
TDMAE = 1
```

은 TDRE를 생성하지 않는다.

```text
LPUART TX Hardware
→ transmit service condition
→ TDRE 계열 condition
→ TDMAE가 DMA request path에 연결
```

한다.

## 10. `RIDMAE`

입력 Stage 12A/12D는:

```text
RIDMAE
```

를 Receiver Idle event와 DMA/EOP 처리에 연결한다.

Fixed-length 16-byte baseline에서는 사용하지 않고,
Variable-Length RX 문제에서 별도 검토한다.

정확한 eDMA 종료 semantic은 후반에서 OPEN으로 유지한다.

## 11. Interrupt Enable과 DMA Enable은 서로 다른 route다

예:

```text
RDRF
├─ RIE   → CPU IRQ
└─ RDMAE → DMA Request
```

처럼 같은 Peripheral condition을
다른 service path에 연결할 수 있다.

따라서:

```text
RIE
≠
RDMAE
```

이다.

## 12. FIFO ON에서는 DMA Request도 Watermark 영향을 받을 수 있다

입력 package는 FIFO ON에서:

```text
RDRF = RXCOUNT > RXWATER
TDRE = TXCOUNT <= TXWATER
```

라는 학습식을 사용한다.

따라서 RDMAE/TDMAE가 이 service condition을 DMA path에 연결하면
Watermark가 DMA request timing에도 영향을 줄 수 있다.

이 exact rule은 Draft RM 계보이므로 최신 RM/Header 검증 전까지
device-verified로 올리지 않는다.

---

# Part IV. DMAMUX

## 13. DMAMUX의 역할

```text
Peripheral DMA Request Source
        ↓
      DMAMUX
        ↓
특정 eDMA Channel input
```

이다.

DMAMUX는:

```text
Data를 읽거나 쓰는 Hardware
```

가 아니다.

실제 data movement는 eDMA가 수행한다.

## 14. `DMAMUX SOURCE`와 `TCD SADDR`는 다른 Source다

두 `Source`를 혼동하면 안 된다.

```text
DMAMUX SOURCE
= 누가 DMA transfer를 요청하는가?

TCD SADDR
= 실제 data를 어느 bus address에서 읽는가?
```

이다.

RX DMA 예:

```text
DMAMUX SOURCE
→ LPUART1 RX request slot

TCD SADDR
→ LPUART1 DATA register address
```

이다.

## 15. TRGMUX 값과 DMAMUX SOURCE 번호를 혼동하지 않는다

입력 Stage 12A는:

```text
TRGMUX 0x34 / 0x35 / 0x36
```

같은 encoding을
LPUART DMAMUX request source number로 재사용하지 말라고 명시한다.

즉:

```text
TRGMUX source encoding
≠
DMAMUX source slot
```

이다.

## 16. Exact LPUART1 RX/TX DMAMUX Source는 OPEN

현재 package는 exact number를 확정하지 않는다.

```text
LPUART1 RX DMAMUX SOURCE = 추가 확인 필요
LPUART1 TX DMAMUX SOURCE = 추가 확인 필요
```

최종 구현 전에:

```text
현재 공식 request mapping
+
현재 RTD Header
```

를 직접 확인한다.

## 17. `CHCFG.SOURCE`

해당 DMAMUX Channel이
어느 Peripheral request source를 받을지 선택한다.

정확한 field macro / encoding은 현재 Header 확인 대상이다.

## 18. `CHCFG.ENBL`

선택한 Source route 자체를 활성화한다.

```text
SOURCE를 선택함
≠
route가 enable됨
```

이다.

## 19. `CHCFG.TRIG`

입력 eDMA 학습에서는
normal request routing과 periodic trigger 계열 기능을 구분하는 control로 다룬다.

현재 UART peripheral request baseline에서는
exact use condition을 현재 RM/Header 확인 없이 확정하지 않는다.

## 20. DMAMUX 설정 순서

일반적으로 incomplete TCD로 request가 들어가지 않도록:

```text
DMAMUX Channel Disable
→ SOURCE/TRIG 설정
→ TCD 준비
→ eDMA request path 준비
→ 마지막에 route enable
```

같이 **request path를 늦게 연결**하는 것이 중요하다.

구체적인 register sequence는 현재 Header/Reference 기준으로 최종 구현한다.

---

# Part V. Peripheral-trigger DMA의 Enable 3계층

## 21. 세 Enable

입력 Stage 12A의 핵심:

```text
1. LPUART local DMA enable
   RDMAE / TDMAE

2. DMAMUX route enable
   CHCFG.ENBL + SOURCE

3. eDMA hardware request enable
   ERQ
```

이다.

## 22. 어느 하나라도 꺼지면 Hardware Request Transfer가 진행되지 않는다

```text
LPUART condition 있음
하지만 RDMAE=0
→ DMA path로 전달 안 됨
```

```text
RDMAE=1
하지만 DMAMUX ENBL=0
→ eDMA channel로 route 안 됨
```

```text
DMAMUX route됨
하지만 ERQ=0
→ channel이 hardware request를 받지 않음
```

이다.

## 23. `TE/RE`와 DMA Enable도 별개다

RX:

```text
RE
= Receiver Hardware 자체 활성

RDMAE
= receive service condition을 DMA path에 연결
```

TX:

```text
TE
= Transmitter Hardware 자체 활성

TDMAE
= transmit service condition을 DMA path에 연결
```

이다.

## 24. Software-trigger Day 4와의 차이

기존 Day 4 eDMA에서는:

```text
CPU
→ Software Request / START
→ eDMA
```

였다.

UART DMA에서는:

```text
LPUART condition
→ DMAMUX
→ eDMA Hardware Request
```

가 된다.

CPU가 byte마다 Software Request를 발생시키지 않는다.

---

# Part VI. RX Fixed-Block DMA

## 25. 학습 Baseline

Stage 12B의 candidate 설계:

```text
RX block size = 16 bytes
FIFO = OFF baseline
Destination = uint8_t rxBuffer[16]
Minor Loop = 1 byte
Major Loop = 16 iterations
```

이다.

이것은 **설계 candidate**이며 verified implementation이 아니다.

## 26. 한 Byte의 Hardware Flow

```text
UART Character complete
 ↓
RDRF service condition
 ↓
RDMAE
 ↓
DMAMUX
 ↓
eDMA request
 ↓
TCD
 ↓
LPUART DATA Read
 ↓
SRAM buffer write
 ↓
DADDR update
 ↓
CITER decrement
```

이다.

## 27. RX `SADDR`

RX에서는 매번 같은 Peripheral DATA address를 읽는다.

```text
SADDR = &LPUART1->DATA
```

개념이다.

실제 current type/member address 표현은 현재 Header에 맞춘다.

## 28. RX `SOFF=0`

Source address가 Peripheral DATA로 고정되므로:

```text
SOFF = 0
```

candidate를 사용한다.

중요한 점:

```text
SADDR가 고정
```

이어도 매번 같은 byte를 읽는다는 뜻이 아니다.

DATA Read 자체가 receive storage를 소비하므로:

```text
첫 request → A
둘째 request → B
셋째 request → C
```

처럼 다음 receive word를 읽을 수 있다.

## 29. RX `DADDR`

Destination:

```text
&rxBuffer[0]
```

에서 시작한다.

## 30. RX `DOFF=+1`

8-bit byte buffer candidate에서는:

```text
DOFF = +1
```

로 다음 byte 위치로 이동한다.

만약:

```text
DOFF = 0
```

이면 모든 receive byte가 동일한 SRAM 위치를 반복 덮어써
마지막 값만 남는 구조가 된다.

## 31. `SSIZE`, `DSIZE`, `NBYTES`는 같은 값의 다른 이름이 아니다

입력 Stage 12B:

```text
SSIZE
= 개별 Source bus access width

DSIZE
= 개별 Destination bus access width

NBYTES
= 한 Minor Loop가 옮길 총 byte 수
```

로 분리한다.

## 32. 8-bit RX Candidate

현재 8-bit UART payload 학습 candidate:

```text
SSIZE = 8-bit candidate
DSIZE = 8-bit
NBYTES = 1
```

이다.

하지만 **LPUART DATA Register에 대한 eDMA 8-bit access가 현재 Target/RTD에서
최종적으로 적절한지 실제 DMA ES와 buffer 결과로 검증해야 한다.**

즉 verified fact로 올리지 않는다.

## 33. Minor Loop

한 receive request당:

```text
Peripheral DATA 1 byte Read
→ SRAM 1 byte Write
```

를 한 Minor Loop로 둔다.

## 34. `BITER=16`, `CITER=16`

초기:

```text
BITER = 16
CITER = 16
```

각 Minor Loop 완료마다:

```text
CITER--
```

하여 Major Loop 전체 16 byte를 추적한다.

## 35. Completion 후 CITER가 다시 초기값처럼 보일 수 있다

eDMA의 Major completion 이후
CITER reload behavior 때문에
Debugger에서 completion 후 CITER가 BITER 값으로 다시 보일 수 있다.

따라서:

```text
CITER == initial value
```

만으로:

```text
아직 transfer를 한 번도 안 했다
```

고 단정하지 않는다.

## 36. `DREQ=1` One-shot

Fixed-block 16 byte candidate:

```text
DREQ = 1
```

을 one-shot policy로 사용할 수 있다.

Major Loop 완료:

```text
eDMA hardware request enable
→ 해당 channel ERQ off
```

관점이다.

## 37. DREQ가 끄는 것과 끄지 않는 것

`DREQ=1`이 Major 완료에서 ERQ를 끈다고 해서 자동으로:

```text
RDMAE = 0
RE = 0
DMAMUX disabled
```

가 되는 것은 아니다.

즉 여러 enable layer의 lifetime은 별개다.

## 38. One-shot 완료 뒤에도 RX Hardware는 살아 있을 수 있다

16 byte DMA가 끝나고 DREQ로 ERQ가 내려간 뒤에도:

```text
RE = 1
RDMAE = 1
DMAMUX route 유지
```

상태가 남을 수 있다.

그런데 eDMA channel은 더 이상 request를 service하지 않으면
PC가 계속 보내는 data는 결국 Hardware receive storage를 채우고
Overrun으로 이어질 수 있다.

따라서 one-shot에는:

```text
Framing
Completion
Buffer consumption
Re-arm
```

policy가 필요하다.

## 39. `DLASTSGA=0` Baseline

Destination은 16 byte 이후:

```text
rxBuffer[16] 다음 주소
```

까지 진행한다.

재사용하려면 re-arm에서 DADDR를 시작점으로 다시 설정해야 한다.

## 40. `DLASTSGA=-16` Variant

`ESG=0` 상태에서 final destination adjustment로:

```text
DLASTSGA = -16
```

candidate를 사용하면 Major 완료 시 destination pointer를
buffer 처음으로 되돌리는 방식도 생각할 수 있다.

하지만:

```text
Address가 돌아옴
```

과:

```text
Buffer가 안전하게 재사용 가능
```

은 같은 조건이 아니다.

Application ownership 확인이 별도로 필요하다.

## 41. Wrap은 Buffer Protocol이 아니다

```text
DLASTSGA
Modulo
Scatter-Gather
```

같은 address mechanism은
pointer를 어디로 이동시킬지는 정할 수 있다.

하지만:

```text
누가 현재 buffer를 소유하는가?
overwrite가 허용되는가?
consumer가 끝났는가?
```

는 software protocol 문제다.

## 42. RX 초기화 순서

입력 Stage 12B의 중요한 순서:

```text
1. RX DMA request path disable
2. TCD 전체 구성
3. DMAMUX SOURCE/route 구성
4. eDMA ERQ 준비
5. 마지막에 RDMAE 연결
```

관점이다.

목적:

```text
미완성 TCD에 request가 들어오는 것을 방지
```

하는 것이다.

## 43. 이미 `RDRF=1`인 상태에서 RDMAE를 켜면

receive data가 이미 준비된 상태에서
DMA request path를 마지막에 연결하면:

```text
RDMAE enable 직후
→ 이미 존재하는 service condition 때문에
→ 첫 transfer가 바로 시작될 가능성
```

을 고려한다.

따라서 initialization/re-arm은
현재 pending receive state도 함께 고려해야 한다.

---

# Part VII. RX DMA Error Layer

## 44. UART Error와 DMA Error는 다른 계층이다

UART:

```text
OR
NF
FE
PF
```

는 receive line/frame/storage layer error다.

eDMA:

```text
SAE
SOE
DAE
DOE
NCE
...
```

는 TCD/address/offset/NBYTES/bus/configuration layer error다.

## 45. 계층

```text
Wire / Frame
 ↓
LPUART
 ├─ OR / NF / FE / PF
 ↓
eDMA
 ├─ ES / address / NBYTES related errors
 ↓
SRAM
```

이다.

한쪽 error가 없다고 다른 쪽도 정상이라고 단정하지 않는다.

## 46. 8-bit DMA의 Receive Metadata 한계

LPUART receive DATA word에는
payload 외의 side information이 함께 존재할 수 있다.

입력 package가 추적한 예:

```text
NOISY
PARITYE
FRETSC
RXEMPT
IDLINE
```

이다.

만약 eDMA가 destination에:

```text
DATA[7:0]
```

payload byte만 저장하는 설계라면
per-word metadata를 SRAM buffer에 함께 보존하지 못할 수 있다.

## 47. Metadata가 필요하면 별도 설계가 필요하다

후보:

```text
Error IRQ/counter를 별도로 사용
```

또는:

```text
더 넓은 raw DATA word를 DMA
```

등을 검토할 수 있다.

정확한 current DATA access-width / metadata layout을 확인한 뒤 결정한다.

## 48. DMA를 써도 UART OR가 가능하다

DMA는 CPU copy latency를 줄일 수 있지만
다음과 같은 경우 Hardware Overrun 가능성이 완전히 사라지는 것은 아니다.

```text
DMA request path disabled
Re-arm gap
DMAMUX/ERQ 문제
Bus service 지연
FIFO/Buffer service 부족
```

즉:

```text
DMA 사용
≠
UART Overrun 불가능
```

이다.

---

# Part VIII. RX Fixed-Length와 Variable-Length

## 49. Fixed-Length는 TCD와 자연스럽게 맞는다

예:

```text
항상 16 byte가 한 block
```

이라면:

```text
BITER/CITER = 16
```

으로 block completion을 정의하기 쉽다.

## 50. Variable-Length에서는 TCD가 Packet 끝을 모른다

예:

```text
"s\r\n"
"led on\r\n"
"status\r\n"
```

처럼 길이가 다르면 eDMA는:

```text
몇 번 request를 처리했는가
```

는 알 수 있지만:

```text
이 byte가 Application command의 마지막인가
```

는 모른다.

따라서 Framing이 별도로 필요하다.

---

# Part IX. TX Fixed-Block DMA

## 51. TX DMA 전체 흐름

```text
SRAM source
 ↓
eDMA
 ↓
LPUART DATA Write
 ↓
TX Buffer/FIFO
 ↓
TX Shift Register
 ↓
PTC7
```

이다.

## 52. `TDMAE`와 `TDRE`

```text
TDRE
= LPUART가 더 TX data를 받을 수 있다는 service condition

TDMAE
= 그 condition을 DMA request path에 연결
```

이다.

TDMAE가 TDRE를 만들어 내는 것이 아니다.

## 53. FIFO OFF TX Request 시간축

FIFO OFF candidate:

```text
TDRE=1
 ↓ DMA request
eDMA DATA Write
 ↓
TX Buffer가 채워짐
 ↓
TDRE deassert 가능
 ↓
Hardware가 Shift stage로 이동
 ↓
Buffer가 다시 비면 TDRE reassert
```

각 TDRE service opportunity에서 eDMA Minor Loop가 하나씩 진행한다.

## 54. TX와 RX TCD 방향 대칭

RX:

```text
Source      = Peripheral DATA
Destination = SRAM
```

TX:

```text
Source      = SRAM
Destination = Peripheral DATA
```

이다.

## 55. TX `SADDR`

```text
SADDR = &txBuffer[0]
SOFF  = +1
```

candidate다.

매 request마다 다음 source byte로 이동한다.

## 56. TX `DADDR`

```text
DADDR = &LPUART1->DATA
DOFF  = 0
```

candidate다.

Destination Peripheral register address는 고정한다.

## 57. 8-bit TX Candidate

현재 8-bit UART payload:

```text
SSIZE  = 8-bit
DSIZE  = 8-bit candidate
NBYTES = 1
```

방향을 사용한다.

그러나 current target에서 LPUART DATA destination write의 정확한 DMA access width는
실제 Build/Board/DMA ES로 검증해야 한다.

## 58. 9/10-bit Mode로 확장하면 단순 8-bit TCD를 그대로 쓰지 않는다

LPUART character length가 확장되면
DATA word의 payload/access requirement가 달라질 수 있다.

따라서 현재 candidate는:

```text
8-bit UART baseline
```

에 한정한다.

## 59. TX `BITER/CITER=16`

16-byte block:

```text
BITER = 16
CITER = 16
```

로 둔다.

## 60. TX `DREQ=1`

one-shot TX block에서는
Major 완료 후 ERQ를 끄는 policy로 DREQ를 사용할 수 있다.

## 61. TX `SLAST`

Source address는 16 byte 동안 +1씩 진행한다.

Baseline:

```text
SLAST = 0
```

이면 완료 후 source pointer는 buffer 끝 다음에 있다.

Variant:

```text
SLAST = -16
```

으로 Major 완료에서 시작 위치로 복원할 수 있다.

여기서도 address rewind와 source buffer ownership은 별개다.

---

# Part X. DMA DONE과 UART `TC`

## 62. 가장 중요한 TX 경계

```text
DMA DONE
≠
UART physical transmission complete
```

이다.

## 63. DMA DONE

TX DMA Major가 끝났다는 것은:

```text
마지막 source byte까지
eDMA가 LPUART DATA/FIFO에 공급 완료
```

했다는 뜻이다.

## 64. DMA DONE 순간의 가능한 Hardware 상태

```text
eDMA
= 마지막 byte 공급 완료

LPUART TX FIFO/Buffer
= 일부 byte 대기 가능

TX Shift Register
= 이전/마지막 byte 전송 중 가능
```

이다.

## 65. 따라서 `DONE=1`, `TC=0`은 정상일 수 있다

이 조합을:

```text
DMA 오류
```

라고 바로 판단하지 않는다.

오히려:

```text
DMA data supply stage 완료
하지만 physical serializer는 아직 동작 중
```

이라는 정상 pipeline 상태일 수 있다.

## 66. FIFO ON이면 DONE→TC Gap이 더 커질 수 있다

DMA는 LPUART FIFO에 여러 byte를 미리 채울 수 있다.

DMA Major는 빠르게 끝나도
UART wire는 설정된 Baud로 한 byte씩 계속 내보낸다.

따라서:

```text
DMA DONE
        ↓
상당한 시간
        ↓
TC
```

gap이 더 커질 수 있다.

## 67. Physical Completion이 필요한 경우

다음은 DMA DONE이 아니라 `TC`가 중요하다.

```text
RS-485 Driver Enable 해제
Half-duplex direction 변경
TX Pin reconfiguration
LPUART clock/power disable
```

공통점:

```text
마지막 Stop bit 완료 확인
```

이 필요하다는 것이다.

## 68. 2단계 Completion

입력 Stage 12C/12D의 비동기 설계:

```text
DMA Major Complete
        ↓
모든 bytes가 LPUART에 공급됨
        ↓
필요 시 TCIE enable
        ↓
UART TC
        ↓
Physical wire complete
```

이다.

## 69. DMA ISR에서 `TC`를 Busy Wait하지 않는다

DMA completion ISR 안에서:

```text
while (TC == 0)
{
}
```

로 기다리면 ISR latency가 길어지고
Interrupt 기반 구조의 장점을 훼손할 수 있다.

대신:

```text
DMA IRQ
→ TCIE on
→ Return

나중에
TC IRQ
→ physical completion 후처리
```

처럼 2단계 event로 나눌 수 있다.

## 70. `TCIE`도 On-demand

Idle에서는 TC가 이미 1일 수 있으므로
physical completion이 필요할 때만 TCIE를 켜고,
completion 처리 뒤 다시 끄는 policy를 고려한다.

---

# Part XI. TX DMA 초기화와 Re-arm

## 71. TX는 TDRE가 이미 1일 수 있다

TX idle 상태에서는:

```text
TDRE = 1
```

일 수 있다.

따라서 TCD가 완성되기 전에 TDMAE/request path를 연결하면
불완전한 TCD로 첫 request가 바로 들어올 위험이 있다.

## 72. TX 초기화 순서

입력 Stage 12C가 강조한 원칙:

```text
1. TDMAE / request path 차단
2. TCD 전체 작성
3. DMAMUX route 작성
4. ERQ 준비
5. 마지막에 TDMAE enable
```

이다.

## 73. 첫 Request는 별도 Software START 없이 시작될 수 있다

TDRE condition이 이미 active이고
request path가 모두 연결되면:

```text
TDMAE enable
→ Peripheral request
→ DMAMUX
→ eDMA service
```

가 시작될 수 있다.

즉 Peripheral-trigger DMA에서는 byte마다 CPU가 SSRT를 쓰지 않는다.

## 74. Re-arm

one-shot 완료 뒤 같은 block을 다시 보내려면:

```text
DONE/interrupt state 처리
Source address/count 복원
ERQ re-enable
필요한 request path 재연결
```

을 현재 eDMA semantic에 맞춰 수행해야 한다.

정확한 command sequence는 기존 eDMA Register Reference와 현재 Header를 따른다.

---

# Part XII. TX Source Buffer Ownership

## 75. DMA가 읽는 Source Buffer는 전송 중 수정하지 않는다

TX DMA:

```text
SRAM source
→ eDMA가 시간이 지나며 순차 read
```

한다.

Application이 DMA 진행 중 source buffer를 수정하면
wire에 나가는 값이 old/new가 섞이는 race가 생길 수 있다.

## 76. Source Buffer Lifetime

Application은 최소한:

```text
DMA가 해당 byte를 읽을 때까지
```

source contents를 안정적으로 유지해야 한다.

더 높은 layer에서는:

```text
DMA ownership
APP ownership
```

으로 상태를 명시하는 것이 안전하다.

## 77. Stack Buffer 주의

함수의 local stack buffer를 DMA source로 넘긴 뒤
함수가 return해 storage lifetime이 끝나거나
stack 내용이 재사용되면 위험하다.

DMA는 CPU 함수 lifetime과 별개로 계속 동작할 수 있다.

## 78. Cache-enabled MCU 확장

현재 주요 MCU S32K144의 이번 학습에서는 cache coherency가 핵심 문제가 아니지만,
향후 cache가 있는 MCU에서는:

```text
CPU cache
DMA bus access
```

사이 coherency 정책이 추가될 수 있다.

이 일반 확장 내용을 S32K144 현재 필수 절차로 쓰지 않는다.

---

# Part XIII. Bus Arbitration

## 79. DMA가 CPU를 완전히 방해하지 않는 것은 아니다

CPU와 eDMA는 서로 다른 Bus Master지만
같은 memory/peripheral resource를 요구할 수 있다.

```text
CPU
 ┐
 ├→ Crossbar / Bus
eDMA
 ┘
```

에서 arbitration이 발생할 수 있다.

## 80. DMA의 의미를 "CPU가 0 cycle 사용"으로 과장하지 않는다

DMA는 byte-by-byte copy instruction 부담을 줄인다.

하지만:

```text
TCD setup
completion handling
bus contention
buffer processing
```

비용은 존재한다.

---

# Part XIV. TX Hardware Error와 DMA Error

## 81. `TXOF`

LPUART TX FIFO capacity를 넘어
잘못 refill하는 Hardware FIFO layer 문제다.

## 82. eDMA `ES`

입력 package가 추적한 예:

```text
SAE
SOE
DAE
DOE
NCE
```

등은 source/destination address, offset, NBYTES, bus/TCD configuration layer 문제다.

## 83. Error Layer를 분리한다

```text
Application / source lifetime
 ↓
eDMA TCD/Bus
 ├─ ES
 ↓
LPUART TX FIFO
 ├─ TXOF
 ↓
TX Shift / Wire
```

로 본다.

---

# Part XV. Completion Interrupt

## 84. Polling DONE에서 Interrupt DONE으로

초기 학습:

```text
Main
→ DONE Polling
```

후속:

```text
TCD CSR[INTMAJOR] = 1
→ Major completion
→ DMA channel interrupt source
→ NVIC
→ DMA ISR
```

구조를 사용할 수 있다.

## 85. `INTMAJOR`

입력 Stage 12D는:

```text
CITER reaches 0
→ Major Loop Complete
→ DMA channel INT
```

과 연결한다.

## 86. `INTHALF`

입력 Stage 12D:

```text
CITER == (BITER >> 1)
```

시점의 half-way interrupt와 연결하며,
Ping-Pong / double-buffer scheme에 유용한 indication으로 설명한다.

## 87. DMA Interrupt Source와 NVIC Pending은 다르다

UART Interrupt와 동일한 계층 분리:

```text
eDMA channel INT
 ↓
NVIC Pending/Enable/Priority
 ↓
Vector
 ↓
ISR
```

이다.

## 88. DMA ISR에서 Source Clear

입력 Stage 12D는 DMA channel interrupt source를:

```text
CINT
```

command로 clear하는 구조를 설명한다.

즉 NVIC Pending만 clear하고
eDMA source를 그대로 두는 방식으로 끝내지 않는다.

정확한 current instance/member naming은 현재 Header 확인 대상이다.

## 89. Exact DMA ISR Symbol은 OPEN

현재 package는:

```text
DMA0_IRQHandler
DMA1_IRQHandler
```

같은 이름을 현재 프로젝트의 최종 Handler로 확정하지 않는다.

이전 LPIT 학습에서처럼
current project의 startup/vector management를 확인한 뒤
실제 Handler symbol을 연결한다.

---

# Part XVI. Continuous RX Ping-Pong

## 90. Fixed-block One-shot의 Gap

16-byte one-shot RX:

```text
Major Complete
→ ERQ off
→ CPU가 buffer 처리/re-arm
```

사이에 gap이 생길 수 있다.

Continuous stream에서는 그 동안 계속 incoming byte가 도착할 수 있다.

## 91. Ping-Pong의 목적

```text
DMA가 한 영역을 채우는 동안
Application이 다른 완료 영역을 처리
```

하는 것이다.

## 92. Stage 12D Candidate Layout

입력 package:

```text
Total RX Buffer = 128 bytes

Half 0 = buffer[0..63]
Half 1 = buffer[64..127]
```

이다.

이 크기는 학습 candidate이며 실제 최종 architecture requirement가 아니다.

## 93. Candidate TCD

입력 Stage 12D:

```text
SADDR    = LPUART DATA
SOFF     = 0
SSIZE    = 8-bit candidate
NBYTES   = 1
DADDR    = buffer[0]
DOFF     = +1
DSIZE    = 8-bit
CITER    = 128
BITER    = 128
DLASTSGA = -128, ESG=0
INTHALF  = 1
INTMAJOR = 1
DREQ     = 0
```

이다.

현재 verified code가 아니라 source package candidate다.

## 94. 왜 `DREQ=0`인가

Continuous Ping-Pong에서는 Major 완료마다 ERQ가 자동으로 꺼지면
다음 cycle을 받을 수 없다.

따라서 candidate는:

```text
DREQ = 0
```

으로 hardware request enable을 유지한다.

## 95. 왜 `DLASTSGA=-128`인가

128 byte destination을 모두 채우고 나면
DADDR는 buffer 끝 다음까지 진행한다.

Major 완료에서:

```text
DLASTSGA = -128
```

adjustment를 사용하면 시작 주소로 되돌아가는 candidate가 된다.

## 96. Address Wrap만으로 Ping-Pong Protocol이 완성되는 것은 아니다

DMA는 주소를 다시 Half 0으로 가져올 수 있다.

하지만 Application이 Half 0 처리를 아직 끝내지 않았다면
DMA가 그 데이터를 overwrite할 수 있다.

따라서:

```text
Wrap mechanism
≠
Ownership protocol
```

이다.

---

# Part XVII. Half Interrupt와 Ownership Deadline

## 97. 128-byte / 64-byte Half

초기:

```text
DMA
→ Half 0을 채움
```

64 byte가 완료되면:

```text
INTHALF event
→ Half 0 ready
```

관점이다.

그 뒤 DMA는 Half 1을 계속 채운다.

## 98. Half 0을 처리할 수 있는 시간

Application은 대략:

```text
DMA가 Half 1을 채우고
다시 Half 0으로 wrap하기 전
```

까지 Half 0 처리를 끝내야 한다.

즉 ownership deadline은:

```text
다음 같은 half를 DMA가 덮기 시작하기 전
```

이다.

## 99. 9600 baud에서 64-byte Time Scale

8-N-1:

```text
64 bytes × 10 bits / 9600
≈ 66.7 ms
```

규모다.

이는 계산상 wire time이며 실측 latency가 아니다.

## 100. Baud가 올라가면 같은 Buffer의 Deadline이 짧아진다

예를 들어 115200 baud:

```text
64 × 10 / 115200
≈ 5.56 ms
```

규모다.

같은 64-byte Half라도
Baud가 높아지면 Application processing deadline이 급격히 짧아진다.

## 101. Half-ready 상태

간단한 bare-metal candidate:

```text
half0Ready
half1Ready
```

같은 상태를 둘 수 있다.

DMA ISR:

```text
completed half → ready
```

Main:

```text
ready half 처리
→ 처리 완료 후 ready clear
```

한다.

## 102. Deadline Miss

DMA가 다시 Half 0에 쓰려는데:

```text
half0Ready == 1
```

또는 Application이 Half 0을 아직 processing 중이면
이전 데이터가 overwrite될 위험이 있다.

이를:

```text
Ping-Pong Ownership Deadline Miss
```

로 별도 error로 관리한다.

## 103. 이것은 UART OR와 다르다

UART OR:

```text
LPUART receive storage에서 data loss
```

Ping-Pong miss:

```text
LPUART/eDMA는 정상으로 SRAM까지 저장
하지만 Application이 이전 SRAM block을 제때 처리하지 못해 overwrite
```

이다.

## 104. 이것은 eDMA ES와도 다르다

eDMA ES가 0이어도:

```text
Application ownership deadline miss
```

가 발생할 수 있다.

따라서 streaming system의 정상 여부를
DMA ES 하나로 판단하지 않는다.

## 105. Error 계층

```text
Wire
 ↓
LPUART
 ├─ OR / NF / FE / PF
 ↓
eDMA
 ├─ ES
 ↓
Ping-Pong SRAM
 ├─ Ownership Deadline Miss
 ↓
Parser
 ├─ Protocol/Framing Error
```

처럼 분리한다.

---

# Part XVIII. Buffer Ownership State Machine

## 106. 최소 State

각 Half에 대해:

```text
DMA_OWNED
APP_READY
APP_PROCESSING
```

정도를 생각할 수 있다.

## 107. 정상 Transition

```text
DMA_OWNED
 ↓ Half/Major event
APP_READY
 ↓ Main starts
APP_PROCESSING
 ↓ Main complete
DMA_OWNED
```

이다.

## 108. 실패 Transition

```text
APP_READY 또는 APP_PROCESSING
 ↓
DMA가 동일 Half로 wrap
 ↓
Deadline Miss / Corruption Risk
```

이다.

## 109. Ready Flag보다 더 많은 Metadata

더 복잡한 system에서는 Half마다:

```text
generation
ready
length
errorFlags
timestamp
```

같은 metadata를 둘 수 있다.

이것은 missed block이나 stale data를 추적하는 데 도움이 된다.

## 110. RTOS로 확장

Bare-metal:

```text
DMA ISR
→ ready flag
→ Main
```

RTOS:

```text
DMA ISR
→ Queue/Event/Task Notification
→ UART Processing Task
```

로 바뀔 수 있다.

핵심 ownership 원리는 동일하다.

---

# Part XIX. DMA ISR의 역할

## 111. ISR은 짧게 유지한다

DMA ISR에서:

```text
completed region 식별
source clear
ready/generation metadata update
deadline miss 확인
```

정도를 하고 빠르게 return한다.

## 112. ISR에서 Parser를 돌리지 않는다

Delimiter scan, command parse, protocol state update는
Main/Application/Task로 넘긴다.

## 113. ISR에서 TC Busy Wait하지 않는다

TX DMA completion에서도
physical completion이 필요하면 TCIE로 별도 event를 만들고
DMA ISR 안에서 기다리지 않는다.

---

# Part XX. DMA Block과 Application Packet은 다르다

## 114. Half = 64 byte는 Protocol Message Length가 아니다

예:

```text
DMA Half = 64 bytes

Packet #1 = 20 bytes
Packet #2 = 80 bytes
```

이면:

```text
Half 0:
Packet1 20
Packet2 first 44

Half 1:
Packet2 remaining 36
...
```

처럼 배치될 수 있다.

## 115. DMA Block Boundary

```text
Half Interrupt
= 일정 byte 수가 SRAM에 준비됨
```

이다.

## 116. Protocol Packet Boundary

```text
Delimiter
Length field
Idle gap
기타 framing rule
```

을 parser가 확인한 결과다.

두 boundary를 동일시하지 않는다.

## 117. Parser State는 Half를 넘을 수 있다

Packet이 Half boundary를 넘으면
Main parser는:

```text
previous half의 partial packet state
```

를 다음 Half까지 이어서 기억해야 한다.

---

# Part XXI. Variable-Length RX Framing

## 118. 가능한 Framing

입력 Stage 12D:

```text
Fixed Length
Delimiter
Length Field
Idle Gap
Break
Timeout
```

을 구분한다.

DMA TCD의 fixed CITER는 Fixed Length와 가장 자연스럽게 맞는다.

## 119. Human Command Console

현재:

```text
1
0
t
s
h
```

또는:

```text
led on\r\n
status\r\n
```

정도에서는:

```text
RX Interrupt + Software Ring
```

이 DMA + Idle/EOP보다 구현과 검증이 단순할 수 있다.

DMA 학습 가치와 실제 application 적합성을 구분한다.

## 120. Continuous Binary Stream

지속적인:

```text
Sensor stream
Large binary block
High baud
```

에서는 DMA + Ping-Pong 가치가 커질 수 있다.

## 121. Variable-Length Burst

Idle gap이 명확한 burst protocol이라면:

```text
DMA + IDLE
```

또는 RIDMAE 계열을 검토할 수 있다.

---

# Part XXII. LPUART IDLE

## 122. `IDLE`의 개념

입력 Stage 12D는 idle character를
설정된 UART character-time에서 mark 상태가 지속되는 조건과 연결한다.

정확한 device-specific definition은 최신 RM 검증 대상이다.

## 123. `IDLECFG`

입력 Draft 자료가 보존한 encoding:

```text
000 → 1 idle character
001 → 2
010 → 4
011 → 8
100 → 16
101 → 32
110 → 64
111 → 128
```

이다.

이 표는 source trace를 보존하되
최신 RM과 현재 Header 직접 대조 전까지 최종 검증 완료로 표시하지 않는다.

## 124. `ILT`

입력 Stage 12D:

```text
ILT = 0
→ previous start bit 이후부터 idle count에 반영될 수 있음

ILT = 1
→ previous stop bit 이후부터 idle count 시작
```

으로 설명한다.

따라서 IDLE framing을 사용한다면:

```text
IDLECFG
+
ILT
```

를 함께 기록해야 한다.

## 125. IDLE은 단순 Periodic Timer가 아니다

입력 Stage 12D는
IDLE flag를 clear한 뒤 line이 계속 조용하다고
새 IDLE event가 무한 반복되는 timer처럼 이해하지 않도록 한다.

새 Character/LIN break 등 receive activity와의 관계가 있다.

정확한 reassert rule은 최신 RM 확인 대상이다.

---

# Part XXIII. Software-assisted IDLE + DMA Length Snapshot

## 126. 개념

큰 maximum buffer를 arm:

```text
BITER/CITER = MAX_LEN
```

각 byte를 DMA로 받는다.

Sender가 packet 끝 후 silent:

```text
IDLE
 ↓
CPU IRQ
```

로 boundary를 감지할 수 있다.

## 127. Length 계산 후보

DMA를 안정된 상태로 snapshot할 수 있다면:

```text
receivedLength
≈ initialBITER - currentCITER
```

관점으로 현재 받은 byte 수를 계산할 수 있다.

## 128. CITER 한 번 읽는 것으로 항상 Race-free라고 할 수 없다

IDLE ISR 진입 순간:

```text
eDMA ACTIVE?
pending RDRF request?
last Minor Loop commit 완료?
```

가 별개일 수 있다.

CPU가 CITER를 읽는 순간 DMA가 동시에 iteration을 retire하면
length가 한 byte 어긋나는 race를 고려해야 한다.

## 129. Robust Snapshot에 필요한 검토

개념적으로:

```text
1. 새 RX DMA request 차단
2. 기존 active transfer 완료 여부 확인
3. residual RX FIFO/RDRF 확인
4. CITER / DADDR snapshot
5. length 확정
6. re-arm
```

같은 순서를 검토한다.

**정확한 race-free sequence는 현재 Target에서 추가 검증 필요**다.

---

# Part XXIV. `RIDMAE`

## 130. Source package에서 확정한 범위

입력 Stage 12D는:

```text
RIDMAE=1
→ STAT[IDLE]을 DMA request에 연결
```

한다고 설명한다.

또 RIDMAE 상태의 DATA read에서 특정 idle/empty 조건이면
End Of Packet response가 발생하는 것으로 추적한다.

## 131. EOP Response `0x000033FF`

입력 Draft 자료:

```text
RIDMAE EOP response 중
DATA read value = 0x000033FF
```

이고,
이 경우 실제 FIFO data를 pop하지 않는 것으로 설명한다.

## 132. `0x000033FF`를 Protocol Delimiter Byte로 보면 안 된다

이 값은:

```text
Application payload 0xFF
```

가 아니라:

```text
LPUART의 synthetic End Of Packet response
```

개념이다.

따라서 protocol byte와 같은 의미로 parser에 넘기면 안 된다.

## 133. 현재 OPEN인 핵심

현재 source package만으로 다음을 최종 확정하지 않는다.

```text
EOP response를 eDMA가 어떤 termination으로 처리하는가?
CITER는 정확히 어떻게 변하는가?
DONE은 언제 set되는가?
ERQ는 어떻게 되는가?
DADDR는 어떻게 변하는가?
8-bit destination에 synthetic response가 저장되는가?
```

## 134. 따라서 하지 않는 것

다음과 같이 추측 기반 final code를 만들지 않는다.

```text
RIDMAE를 켜면
자동으로 packet length에서 CITER가 멈추고
Major DONE이 정확히 packet boundary에 뜬다
```

이 동작은 최신 공식 문서/errata/current example/실제 trace가 확보되기 전
`추가 확인 필요`다.

---

# Part XXV. `RXIDEN`과 `RIDMAE`

## 135. `RXIDEN`

입력 FIFO 학습의 역할:

```text
Partial RX FIFO
+
receiver idle
→ RDRF service condition을 보조
```

한다.

## 136. `RIDMAE`

```text
STAT[IDLE]
→ DMA request path
+
EOP response behavior
```

와 연결한다.

## 137. 둘은 이름이 비슷하지만 목적이 다르다

```text
RXIDEN
→ partial FIFO service

RIDMAE
→ idle event DMA/EOP path
```

이다.

---

# Part XXVI. Delimiter와 Idle Framing

## 138. Delimiter

예:

```text
led on\r\n
```

장점:

```text
Packet end가 byte 값으로 명확
```

단점:

```text
Binary payload에서는 escaping이 필요할 수 있음
Parser가 byte stream을 검사해야 함
```

이다.

## 139. Idle Framing

```text
Data burst
→ configured silence
→ Packet boundary
```

로 해석한다.

장점:

```text
특정 delimiter byte를 payload에서 예약하지 않을 수 있음
Burst + DMA와 잘 맞을 수 있음
```

이다.

## 140. Idle Framing의 Timing Contract

Packet 내부에서 sender가
configured idle gap보다 긴 pause를 만들면
packet 중간을 end로 오판할 수 있다.

따라서 protocol 차원에서:

```text
Packet 내부에는
configured idle threshold보다 긴 silence가 없다
```

는 timing contract가 필요하다.

UART Hardware가 이 contract 자체를 보장하지 않는다.

---

# Part XXVII. DMA Error와 Buffer / Protocol Error 분리

## 141. LPUART Error

```text
OR / NF / FE / PF
```

이다.

## 142. eDMA Error

```text
ES / TCD / bus / address / size
```

계층이다.

## 143. Ping-Pong Deadline Error

```text
DMA Hardware는 정상
하지만 Application이 completed half를 제때 처리하지 못함
```

이다.

## 144. Protocol Error

예:

```text
Delimiter 없음
Length field invalid
Idle contract 위반
```

등은 parser/application framing 문제다.

## 145. 계층별 Counter

개념적으로 다음을 분리할 수 있다.

```text
uartHardwareOverrunCount
dmaErrorCount
dmaHalfDeadlineMissCount
protocolErrorCount
```

실제 counter 변수 이름은 후속 구현에서 결정한다.

---

# Part XXVIII. DMA를 쓰는 목적

## 146. DMA의 장점

DMA는:

```text
CPU가 byte마다
Peripheral DATA Read/Write
+
SRAM Load/Store
```

를 직접 수행하는 부담을 줄인다.

## 147. DMA가 제거하지 않는 문제

DMA를 도입해도 다음은 남는다.

```text
Buffer sizing
Ownership
Completion
Error recovery
Application parsing
Backpressure
Variable-length framing
```

이다.

## 148. Human Console에서는 DMA가 과할 수 있다

현재 Day 7 command 규모:

```text
1/0/t/s/h
```

또는 짧은 line command라면
Interrupt + Software Ring이 더 단순할 수 있다.

DMA Stage는 UART/eDMA 통합 구조를 이해하기 위한 확장 학습이다.

---

# Part XXIX. 현재 실제 Code와 Candidate Code의 경계

## 149. Verified Code

현재 실제 Build/Board 동작 코드:

```text
Polling
No IRQ
No DMA
```

이다.

## 150. Source Package의 DMA Candidate

원본 package에는:

```text
uart_rx_dma_stage12b_candidate.c
uart_tx_dma_stage12c_candidate.c
uart_rx_dma_pingpong_stage12d_candidate.c
```

가 존재한다.

## 151. Candidate를 `examples/`에 넣지 않는 이유

아직 다음이 OPEN이다.

```text
exact DMAMUX sources
current symbols/macros
DMA IRQ/vector
actual Build
actual Board run
actual buffer result
actual DMA ES
```

따라서 이 source는 학습 설계 trace로만 사용하고
현재 GitHub verified example로 승격하지 않는다.

---

# Part XXX. 이번 단계에서 의도적으로 제외한 내용

## 152. Debugging 제외

다음은 원본 Stage 12B/12C의 디버깅/관찰 항목이지만
현재 사용자 요청에 따라 Concept에서 제외한다.

```text
Debugger Arm 상태
1/8/16 byte register snapshot
Breakpoint가 UART/DMA에 미치는 영향
DMA 시작 안 함 진단 checklist
첫 문자만 출력 진단
같은 문자 반복 진단
이상한 memory read 진단
```

## 153. Measurement 제외

제외:

```text
GPIO로 DONE vs TC 측정
Polling detection latency 측정
DMA IRQ latency 측정
16-byte waveform 측정
Higher Baud 실측
Ping-Pong deadline miss 강제 실험
IDLE 실제 측정
```

## 154. 유지한 것은 Architecture 관계다

실측 절차는 제거했지만 다음은 유지한다.

```text
DONE ≠ TC
Half-buffer wire-time deadline
Bus arbitration
One-shot re-arm gap
IDLE snapshot race
```

---

# Part XXXI. 관련 문서

## 155. UART Concept

- [UART Frame, Signal and Timing Fundamentals](uart-frame-signal-and-timing.md)
- [LPUART Clock, Baud, Oversampling and Resynchronization](lpuart-clock-baud-oversampling-and-resynchronization.md)
- [LPUART TX/RX Data Path and Status Semantics](lpuart-tx-rx-data-path-and-status.md)
- [LPUART Polling, Super-Loop Limits and Error-Aware Receive](lpuart-polling-and-error-handling.md)
- [LPUART FIFO, Interrupt Service and Software Ring Buffers](lpuart-fifo-interrupt-and-ring-buffer.md)

## 156. Existing eDMA Concept / Reference

- [eDMA Architecture, TCD and Transfer Flow](../edma/edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing, Modulo, Scatter-Gather and BWC](../edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- [DMAMUX and Peripheral DMA Requests](../edma/dmamux-and-peripheral-dma-requests.md)
- [eDMA / DMAMUX Register Reference](../register-reference/edma-dmamux-registers.md)
- [LPUART BAUD and CTRL Registers](../register-reference/lpuart-baud-control-registers.md)
- [LPUART STAT, DATA, FIFO and WATER Registers](../register-reference/lpuart-status-data-fifo-registers.md)

---

# Part XXXII. 전체 RX DMA 구조

## 157. Fixed-block RX

```text
PTC6
 ↓
LPUART RX Shift
 ↓
RX Buffer/FIFO
 ↓ RDRF
RDMAE
 ↓
DMAMUX
 ↓
eDMA ERQ
 ↓
TCD
SADDR = LPUART DATA
SOFF  = 0
DADDR = SRAM buffer
DOFF  = +1
 ↓
1-byte Minor Loops
 ↓
CITER/BITER
 ↓
Major Completion
```

One-shot:

```text
DREQ = 1
→ ERQ off
→ consume buffer
→ re-arm
```

Continuous Ping-Pong:

```text
DREQ = 0
DLASTSGA = -bufferSize
INTHALF / INTMAJOR
→ ownership handoff
```

---

# Part XXXIII. 전체 TX DMA 구조

## 158. Fixed-block TX

```text
SRAM txBuffer
 ↓
TCD
SADDR = SRAM
SOFF  = +1
DADDR = LPUART DATA
DOFF  = 0
 ↓
eDMA
 ↓
DMAMUX request from TDRE
 ↑
TDMAE
 ↑
LPUART TX service condition
 ↓
TX FIFO/Buffer
 ↓
TX Shift
 ↓
PTC7
```

Completion:

```text
DMA DONE
→ all bytes supplied to LPUART

TC
→ actual wire complete
```

---

# Part XXXIV. 핵심 OPEN 항목

## 159. DMAMUX

```text
LPUART1 RX request source number
LPUART1 TX request source number
```

추가 확인 필요.

## 160. eDMA / Header

```text
current eDMA instance symbol
current DMAMUX instance symbol
current TCD member/field macros
current ERQ/CINT APIs
```

추가 확인 필요.

## 161. DMA IRQ

```text
exact DMA channel IRQ
exact handler symbol
current vector registration
```

추가 확인 필요.

## 162. LPUART DATA Access

```text
8-bit RX peripheral read candidate
8-bit TX peripheral write candidate
wider raw receive DMA feasibility
```

실제 current target 검증 필요.

## 163. RIDMAE EOP

```text
CITER
DADDR
DONE
ERQ
synthetic EOP destination behavior
```

최신 공식 자료/실제 trace 확인 필요.

---

# Part XXXV. 정리

## 164. 핵심 규칙

1. UART DMA에서도 UART wire protocol은 바뀌지 않는다.
2. DMA는 DATA Register와 SRAM 사이 반복적인 data movement의 주체를 CPU에서 eDMA로 옮긴다.
3. `RDMAE/TDMAE`는 기존 `RDRF/TDRE` service condition을 DMA request path에 연결한다.
4. DMAMUX는 request router이며 data를 이동하지 않는다.
5. `DMAMUX SOURCE`와 `TCD SADDR`는 완전히 다른 의미다.
6. TRGMUX encoding을 DMAMUX source number로 재사용하지 않는다.
7. exact LPUART1 RX/TX DMAMUX source는 아직 OPEN이다.
8. Peripheral-trigger DMA에는 LPUART DMA Enable, DMAMUX route, eDMA ERQ의 세 계층이 필요하다.
9. RX fixed-block에서는 Peripheral DATA source는 고정되고 SRAM destination이 진행한다.
10. TX fixed-block에서는 SRAM source가 진행하고 Peripheral DATA destination은 고정된다.
11. `SSIZE/DSIZE`와 `NBYTES`는 다른 개념이다.
12. 현재 8-bit DMA access는 candidate이며 실제 current Target 검증이 필요하다.
13. `DREQ=1`은 one-shot ERQ policy이지 LPUART/DMAMUX 전체를 끄는 기능이 아니다.
14. One-shot RX 완료 후 re-arm gap 동안 UART Overrun이 발생할 수 있다.
15. Address rewind는 buffer ownership protocol이 아니다.
16. UART error와 eDMA error는 서로 다른 계층이다.
17. 8-bit RX DMA는 per-word error metadata를 잃을 수 있다.
18. TX `DMA DONE`은 마지막 byte를 LPUART에 공급했다는 뜻이지 physical TX complete가 아니다.
19. Physical completion이 필요하면 `TC`를 별도 확인한다.
20. DMA Major IRQ와 UART TC IRQ를 2단계 completion으로 연결할 수 있다.
21. DMA ISR에서 `TC`를 Busy Wait하지 않는다.
22. TX source buffer는 DMA가 읽는 동안 안정적으로 유지해야 한다.
23. Continuous RX에서는 `INTHALF/INTMAJOR`와 Ping-Pong ownership을 사용할 수 있다.
24. Ping-Pong에서 `DREQ=0`과 destination address wrap은 continuous transfer를 만들지만 ownership deadline을 자동 해결하지 않는다.
25. Ping-Pong deadline miss는 UART OR 및 eDMA ES와 다른 Software timing error다.
26. DMA Half boundary와 Application packet boundary를 동일시하지 않는다.
27. Variable-Length RX에는 fixed CITER 외의 framing rule이 필요하다.
28. `IDLECFG/ILT`는 Idle-based framing timing에 영향을 준다.
29. `RXIDEN`과 `RIDMAE`는 다른 기능이다.
30. RIDMAE EOP response `0x000033FF`는 Application delimiter byte가 아니다.
31. RIDMAE가 eDMA CITER/DONE을 정확히 어떻게 종료시키는지는 현재 source만으로 확정하지 않는다.
32. 짧은 Human Command Console에는 DMA보다 Interrupt + Ring이 더 단순할 수 있다.
33. 원본 DMA candidate code는 현재 GitHub verified example로 올리지 않는다.

## 165. 참고 자료

입력 학습 패키지:

- Stage 12A — DMA Architecture
- Stage 12B — RX DMA Fixed-Block TCD
- Stage 12C — TX DMA Fixed-Block TCD
- Stage 12D — Completion / Ping-Pong / IDLE / RIDMAE
- `uart_rx_dma_stage12b_candidate.c`
- `uart_tx_dma_stage12c_candidate.c`
- `uart_rx_dma_pingpong_stage12d_candidate.c`
- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- 입력 패키지가 사용한 S32K144 Reference Manual Rev.1 Draft H
- S32K1xx Data Sheet Rev.15 식별정보

현재 개발 기준:

- S32 Design Studio 3.6.6
- S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
- S32K144EVB-Q100
