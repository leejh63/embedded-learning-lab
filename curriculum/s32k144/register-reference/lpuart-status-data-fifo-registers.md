---
title: S32K144 LPUART STAT, DATA, FIFO and WATER Register Reference
document_type: register-reference
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
scope: device
verification:
  document_checked: false
  code_tested: true
  register_checked: false
  hardware_tested: true
  measured: false
  fault_tested: false
last_verified: 2026-08-12
---

# S32K144 LPUART STAT, DATA, FIFO and WATER Register Reference

> [!IMPORTANT]
> 이 파일은 Day 7 Stage 6, Stage 7B, Stage 11A 및 실제 동작 코드를
> Register lookup 형태로 재구성한 후보본이다.
>
> 특히 `STAT`는 live status, W1C event/error, R/W control 성격이 섞인 Register로 설명되므로
> 일반적인 `|=` / `&= ~` 습관을 그대로 적용하지 않는다.
> 입력 자료가 구 RM 계보를 포함하므로 정확한 access semantic은
> 최신 RM/Header 직접 대조 전까지 pending 상태로 유지한다.

## 1. 역할

이 문서의 범위:

```text
STAT  @ +0x14
DATA  @ +0x1C
FIFO  @ +0x28
WATER @ +0x2C
```

현재 Day 7 baseline에서 직접 사용하는 핵심:

```text
STAT.TDRE
STAT.RDRF
STAT.OR
DATA
```

FIFO/WATER는 후속 Interrupt/DMA 학습을 위한 Register coverage이며
현재 한 글자 명령 baseline에서는 enable하지 않는다.

## 2. Register 요약

| Register | Offset | 입력 자료가 보존한 Reset | 현재 사용 |
|---|---:|---:|---|
| STAT | `0x14` | `0x00C00000` | 사용 |
| DATA | `0x1C` | 숫자 추가 확인 필요 | 사용 |
| FIFO | `0x28` | `0x00C00011` | baseline에서는 미사용 |
| WATER | `0x2C` | 추가 확인 필요 | baseline에서는 미사용 |

Reset 값은 입력 패키지에서 numeric value가 명확히 보존된 경우만 기록했다.

## 3. STAT Register

입력 Stage 7B의 핵심:

```text
STAT
≠ 순수 Read-Only status register
```

하나의 Register 안에 다음 성격이 섞여 있다.

```text
Live status
+
W1C event/error
+
R/W configuration/control
```

따라서 어떤 bit를 읽거나 쓸 때
먼저 field의 access category를 확인해야 한다.

## 4. STAT Reset `0x00C00000`

입력 Stage 7B:

```text
STAT reset = 0x00C00000
```

그리고 별도 항목으로:

```text
Reset에서 TDRE = 1
Reset에서 TC   = 1
```

을 추적한다.

현재 실제 코드가 fallback으로 직접 사용하는 위치:

```text
TDRE = bit 23
```

TC exact bit position은 이 후보 문서에서 추측하지 않고
최신 RM/Header 확인 대상으로 둔다.

## 5. STAT Field 분류

입력 Stage 7B coverage:

### Event / Control 관련

```text
LBKDIF
RXEDGIF
MSBF
RXINV
RWUID
BRK13
LBKDE
```

### Core UART Status / Error

```text
RAF
TDRE
TC
RDRF
IDLE
OR
NF
FE
PF
```

### Match Event

```text
MA1F
MA2F
```

각 field의 정확한 access type은 최신 RM 대조에서 최종 확정한다.

입력 패키지의 핵심 분류 원칙:

```text
Field 이름을 보고
모두 RO라고 가정하지 않는다.
```

## 6. `TDRE`

현재 실제 code fallback:

```text
STAT.TDRE = bit 23
```

FIFO OFF baseline에서:

```text
TDRE = 1
→ TX Data Buffer가 다음 DATA write를 받을 수 있음
```

현재 송신 code:

```c
while ((IP_LPUART1->STAT & UART_STAT_TDRE_MASK) == 0u)
{
}

IP_LPUART1->DATA = (uint32_t)(uint8_t)data;
```

FIFO ON에서는 입력 Stage 11A의 watermark condition으로 의미가 확장된다.

## 7. `TC`

입력 패키지의 의미:

```text
TC = physical transmission complete 관점
```

즉:

```text
queued TX data 없음
+
Shift Register activity 완료
```

와 연결한다.

`TDRE`와 같은 flag로 취급하지 않는다.

현재 code는 TC를 직접 사용하지 않는다.

## 8. `RDRF`

현재 actual code fallback:

```text
STAT.RDRF = bit 21
```

FIFO OFF baseline:

```text
RDRF = 1
→ Software가 읽을 completed RX data가 있음
```

현재 code:

```c
if ((status & UART_STAT_RDRF_MASK) != 0u)
{
    received = (char)(uint8_t)IP_LPUART1->DATA;
}
```

DATA Read는 receive storage를 소비하는 동작으로 취급한다.

## 9. `RAF`

입력 Stage 6/7B:

```text
RAF = Receiver Active Flag 관점
```

`RDRF`와 분리한다.

예상 가능한 개념 조합:

```text
RAF=1, RDRF=0
→ Frame receive activity 중이지만 completed data는 아직 없음

RAF=0, RDRF=1
→ 현재 activity는 끝났지만 completed word가 buffer에 남아 있을 수 있음
```

exact timing은 최신 RM 확인 대상이다.

## 10. `OR`

현재 actual code fallback:

```text
STAT.OR = bit 19
```

의미:

```text
Receiver Overrun
```

입력 Stage 6의 학습 모델:

```text
A가 RX storage에 남아 있음
B 수신 완료
B를 넣을 공간 없음
→ OR
```

현재 코드에서 OR를 Polling으로 처리한다.

## 11. `NF`

입력 패키지:

```text
NF = Noise 관련 condition
```

Oversampling center sample disagreement와 연결해 설명한다.

중요:

```text
NF set
≠
decoded byte가 반드시 잘못됨
```

으로 단정하지 않는다.

정확한 assertion/clear condition은 최신 RM 확인 대상이다.

## 12. `FE`

입력 패키지:

```text
FE = Framing Error
```

Stop 위치에서 기대한 framing condition 불일치와 연결한다.

가능한 원인을 개념적으로:

- Baud/Clock mismatch
- Frame format mismatch
- Noise
- 비정상적인 line 상태

와 연결하지만,
이번 문서에서는 Fault Injection이나 Debugging 절차를 다루지 않는다.

## 13. `PF`

```text
PF = Parity Error
```

현재 Day 7:

```text
8-N-1
No parity
```

이므로 정상 baseline에서는 주된 runtime 관찰 대상이 아니다.

Parity mode를 사용할 때 의미가 커진다.

## 14. `IDLE`, `LBKDIF`, `RXEDGIF`, `MA1F/MA2F`

입력 Stage 7B에는 다음 event category도 포함된다.

```text
IDLE
LBKDIF
RXEDGIF
MA1F
MA2F
```

현재 한 글자 Polling baseline에서는 사용하지 않는다.

후속 FIFO/IRQ/DMA/Address Match 확장 시
해당 event의 W1C/access semantics와 enable path를 다시 대조한다.

## 15. STAT의 R/W Control Field

입력 Stage 7B는 다음을 `STAT` 안의 control 성격 field로도 추적한다.

```text
MSBF
RXINV
RWUID
BRK13
LBKDE
```

따라서 `STAT`를 다음처럼 생각하면 안 된다.

```text
STAT = 읽기만 하는 상태 Register
```

이 사실이 W1C clear를 다룰 때 중요하다.

## 16. W1C

입력 Stage 7B가 정리한 W1C 기본 의미:

```text
해당 W1C bit 위치에 1 write
→ clear command

0 write
→ 해당 W1C bit를 clear하는 command가 아님
```

따라서 일반 R/W field와 같은 방식으로
`0으로 만들기 위해 0을 write`한다고 생각하면 안 된다.

## 17. `STAT |= OR_MASK`의 위험

일반 C 코드:

```c
STAT |= OR_MASK;
```

은 실제로:

```text
Read STAT
→ OR
→ Write STAT
```

의 Read-Modify-Write다.

읽은 시점에 다른 W1C event가 이미 1이었다면
그 1도 write-back되어 함께 clear될 수 있다.

즉:

```text
OR 하나만 clear하려고 했는데
다른 pending W1C event까지 clear
```

될 수 있다.

## 18. `STAT &= ~OR_MASK`도 W1C clear가 아니다

일반 R/W bit를 clear할 때 자주 쓰는:

```c
STAT &= ~OR_MASK;
```

역시 W1C에는 그대로 적용할 수 없다.

OR bit 위치에는 0이 write되므로:

```text
W1C clear command
```

가 되지 않는다.

## 19. `STAT = OR_MASK`도 범용 공식으로 만들지 않는다

현재 실제 Day 7 code:

```c
IP_LPUART1->STAT = UART_STAT_OR_MASK;
```

를 사용한다.

현재 code의 comment는:

```text
현재 실습에서는 STAT의 다른 R/W 설정 Field를 사용하지 않으므로
OR W1C bit만 Write한다.
```

라는 제한 조건을 둔다.

입력 Stage 7B는 STAT에 R/W control도 존재한다고 설명하므로
다른 configuration을 사용하는 설계에서 이 pattern을
무조건적인 범용 safe-write 공식으로 확장하지 않는다.

최종 write value는:

```text
현재 R/W configuration 보존 요구
+
clear하려는 W1C event mask
```

를 최신 RM access rule에 맞춰 구성해야 한다.

## 20. Event Snapshot 원칙

W1C event를 처리할 때 중요한 개념:

```text
어떤 event가 동시에 set되어 있었는지 먼저 snapshot
```

한 뒤 clear policy를 적용한다.

현재 actual code도:

```c
status = IP_LPUART1->STAT;
```

로 snapshot을 잡고
RDRF/OR를 같은 polling iteration의 기준으로 사용한다.

## 21. DATA Register

### 21.1 Offset

```text
DATA @ LPUART base + 0x1C
```

입력 Stage 7B가 명시한다.

### 21.2 Reset Value

입력 Stage 7B에는 `DATA reset value` 항목은 존재하지만
numeric reset value는 후보 문서 본문에 구체적으로 보존되지 않았다.

따라서:

```text
DATA Reset Value = 추가 확인 필요
```

로 유지한다.

## 22. DATA Write Path

```text
CPU / ISR / DMA
      ↓
DATA Write
      ↓
TX Buffer / FIFO enqueue
```

일반 memory cell write가 아니다.

현재 actual code:

```c
IP_LPUART1->DATA =
    (uint32_t)(uint8_t)data;
```

이다.

## 23. DATA Read Path

```text
RX Buffer / FIFO
      ↓
DATA Read
      ↓
CPU / ISR / DMA
```

현재 actual code:

```c
received =
    (char)(uint8_t)IP_LPUART1->DATA;
```

이다.

## 24. 같은 Address, 다른 Hardware Path

가장 중요한 lookup 규칙:

```text
Write DATA
≠
Read DATA
```

구조:

```text
                    DATA @ +0x1C
                         │
              ┌──────────┴──────────┐
              │                     │
           Write                  Read
              │                     │
              ▼                     ▼
      TX Buffer / FIFO       RX Buffer / FIFO
```

따라서:

```c
DATA = 'A';
x = DATA;
```

에서 `x == 'A'`를 일반 register read-back처럼 기대하지 않는다.

## 25. DATA Low Payload

현재 Day 7은 8-bit character mode이므로
Software에서는:

```c
(uint8_t)IP_LPUART1->DATA
```

로 low 8-bit payload를 사용한다.

입력 Stage 7B는 `R0~R7` payload와
9/10-bit mode에서의 확장 bit를 별도 항목으로 추적한다.

정확한 R8/R9/T8/T9 field layout은 최신 RM/Header 확인 대상이다.

## 26. DATA Receive Metadata

입력 Stage 7B는 receive DATA word에 다음 side-information field를 추적한다.

```text
NOISY
PARITYE
FRETSC
RXEMPT
IDLINE
```

개념적으로:

```text
payload
+
그 word의 receive/error/idle context
```

를 한 raw receive value 안에서 함께 볼 수 있는 구조로 설명한다.

현재 baseline은 low 8-bit payload만 사용하고
이 metadata를 application policy에 사용하지 않는다.

## 27. DATA는 한 번 읽어 Raw Snapshot을 만든다

FIFO를 포함한 receive path에서:

```c
raw = IP_LPUART1->DATA;
```

한 번 읽고:

```text
payload  = raw에서 decode
metadata = 같은 raw에서 decode
```

하는 방향을 사용한다.

다음처럼 두 번 읽으면:

```c
payload_raw = DATA;
error_raw   = DATA;
```

FIFO에서:

```text
첫 read  → A pop
둘째 read → B pop
```

가 될 수 있으므로
같은 word의 payload와 metadata를 읽었다고 볼 수 없다.

## 28. DATA Read Side Effect와 Ownership

DATA Read는 receive element를 소비할 수 있으므로
Read owner를 하나의 policy로 정한다.

```text
Polling → polling function
IRQ     → ISR
DMA     → eDMA
```

Main/ISR/DMA가 동시에 receive DATA를 읽는 구조는
의도하지 않은 dequeue를 만들 수 있다.

현재 baseline owner:

```text
UART_ReceiveChar()
```

이다.

## 29. DATA Write Ownership

송신도 동일하다.

```text
Polling → CPU send function
IRQ     → TX ISR
DMA     → eDMA
```

현재 baseline owner:

```text
UART_SendChar()
```

이다.

## 30. DATA Access Width

입력 Stage 7B에는 다음 항목이 별도 추적된다.

```text
Register access width 주의
8-bit / 16-bit / 32-bit DATA access
9/10-bit coherency
```

그러나 후보 패키지에는 현재 Header와 최신 RM 기준의
구체적인 허용 access-width 조건이 충분히 보존되어 있지 않다.

따라서:

```text
Exact DATA access width rule = 추가 확인 필요
```

로 둔다.

현재 verified code는 32-bit member access 후 low 8-bit cast를 사용한다.

## 31. FIFO Register

### 31.1 Offset

```text
FIFO @ LPUART base + 0x28
```

### 31.2 Reset

입력 Stage 11A:

```text
FIFO reset = 0x00C00011
```

이 값에서 입력 자료는:

```text
TX/RX FIFO size capability 표시
+
empty 상태
+
TXFE/RXFE enable은 꺼진 상태
```

를 구분한다.

## 32. FIFO Capability와 Enable은 다르다

입력 Stage 11A:

```text
S32K144 LPUART
TX FIFO capability = 4 words
RX FIFO capability = 4 words
```

로 설명한다.

하지만 size field가 capability를 표시해도:

```text
TXFE = 0
RXFE = 0
```

이면 reset operational behavior를
depth-1 legacy buffer 관점으로 설명한다.

이 4-word capability와 exact size encoding은
최신 RM/Header 직접 대조 전까지 `pending` 상태를 유지한다.

## 33. FIFO Field Coverage

입력 Stage 11A에서 추적하는 주요 field:

```text
TXFIFOSIZE
RXFIFOSIZE
TXFE
RXFE
TXEMPT
RXEMPT
TXFLUSH
RXFLUSH
TXOF
RXUF
RXIDEN
```

exact bit position/access type은
최신 RM/Header 확인 대상으로 둔다.

## 34. FIFO Configuration 순서

입력 Stage 11A의 기본 모델:

```text
TE/RE disable
+
Buffer/FIFO가 안정된 empty 상태
+
FIFO 관련 설정
+
다시 TX/RX enable
```

정확한 required sequence는 최신 RM programming rule을 최종 기준으로 한다.

현재 baseline은 FIFO를 enable하지 않는다.

## 35. `TXEMPT` / `RXEMPT`

입력 Stage 11A:

```text
TXEMPT / RXEMPT
= FIFO/Buffer empty 상태
```

로 설명한다.

중요:

```text
TXEMPT = 1
≠
TC = 1
```

일 수 있다.

TX FIFO/Buffer는 비었지만
TX Shift Register가 마지막 frame을 전송 중일 수 있기 때문이다.

## 36. `TXFLUSH` / `RXFLUSH`

입력 Stage 11A의 핵심 경계:

```text
FIFO queued content flush
≠
현재 Shift Register의 physical serial activity 즉시 abort
```

즉 flush field를
`wire 전송을 즉시 멈추는 kill switch`처럼 해석하지 않는다.

정확한 current frame behavior는 최신 RM 확인 대상이다.

## 37. `TXOF`

입력 Stage 11A:

```text
TXOF
= Hardware TX FIFO가 수용 가능한 것보다 더 쓰려 한 overflow 관점
```

Software TX Ring full과 다른 계층이다.

## 38. `RXUF`

입력 Stage 11A:

```text
RXUF
= 실제 RX FIFO에 있는 것보다 consumer가 더 읽으려 한 underflow
```

`OR`와 방향이 반대다.

```text
OR
= producer가 들어오는데 storage를 제때 못 비움

RXUF
= consumer가 storage보다 더 읽음
```

## 39. `RXIDEN`

입력 Stage 11A는
Interactive command처럼 짧은 data가 watermark를 넘지 못하고
partial FIFO로 남는 문제와 `RXIDEN`을 연결한다.

개념:

```text
partial RX FIFO
+
line idle
→ service request 기회를 만들기 위한 idle-related control
```

정확한 encoding과 request semantics는 최신 RM 확인 대상이다.

## 40. WATER Register

### 40.1 Offset

```text
WATER @ LPUART base + 0x2C
```

입력 Stage 11A가 명시한다.

### 40.2 Reset

입력 패키지에 numeric reset value가 구체적으로 보존되지 않았다.

```text
WATER Reset Value = 추가 확인 필요
```

## 41. WATER Field Coverage

입력 Stage 11A:

```text
RXCOUNT
RXWATER
TXCOUNT
TXWATER
```

를 추적한다.

핵심은 COUNT와 WATERMARK를 분리하는 것이다.

```text
COUNT
= 현재 queued/completed word 수

WATER
= service request가 발생할 threshold
```

## 42. `RXCOUNT`

입력 Stage 11A의 개념:

```text
RXCOUNT
= RX FIFO/Buffer에 들어 있는 completed/queued word 수
```

현재 RX Shift Register에서 아직 frame을 받고 있는 word는
COUNT에 포함하지 않는 것으로 설명한다.

## 43. `TXCOUNT`

입력 Stage 11A:

```text
TXCOUNT
= TX FIFO/Buffer 안에서 대기 중인 word 수
```

현재 TX Shift Register에서 wire로 전송 중인 word는
COUNT와 별도로 본다.

따라서:

```text
TXCOUNT = 0
```

이 곧:

```text
TC = 1
```

을 의미하지 않는다.

## 44. RX Watermark Condition

입력 Stage 11A의 Draft RM 기반 학습식:

```text
RDRF = (RXCOUNT > RXWATER)
```

예:

```text
RXWATER = 1

RXCOUNT = 1
→ RDRF가 아직 0일 수 있음

RXCOUNT = 2
→ threshold 초과
→ RDRF service condition
```

중요:

```text
>
```

조건으로 학습했으며
`>=`로 임의 변경하지 않는다.

다만 이 exact formula는 현재 후보 자료의 Draft RM 계보를 가지므로
최신 RM/Header 검증 전까지 device verified로 올리지 않는다.

## 45. TX Watermark Condition

입력 Stage 11A의 학습식:

```text
TDRE = (TXCOUNT <= TXWATER)
```

RX와 반대 방향으로 생각한다.

```text
TX queue가 줄어듦
→ 설정 threshold 이하
→ 더 넣어 달라는 service condition
```

따라서 FIFO ON에서는:

```text
TDRE = 1
```

이:

```text
TX FIFO가 완전히 empty
```

를 뜻하지 않을 수 있다.

## 46. `RDRF=0`인데 Data가 있을 수 있는 이유

FIFO ON + Watermark 사용 시:

```text
RXCOUNT > 0
```

이어도:

```text
RXCOUNT <= RXWATER
```

이면 RDRF threshold를 아직 만족하지 않을 수 있다.

따라서:

```text
RDRF=0
→ RX FIFO empty
```

라는 단순 등식은 FIFO ON에서 성립하지 않을 수 있다.

## 47. `TDRE=1`인데 FIFO가 Empty가 아닐 수 있는 이유

FIFO ON:

```text
TXCOUNT <= TXWATER
```

면 TDRE service condition이 올라올 수 있다.

예를 들어 queue에 일부 word가 남아 있어도
threshold 이하라면 다음 data 공급 요청이 가능하다.

따라서:

```text
TDRE
```

와:

```text
TXEMPT
```

와:

```text
TC
```

를 각각 구분한다.

## 48. FIFO와 External UART Waveform

FIFO를 켠다고 UART Protocol Frame 자체가 바뀌는 것은 아니다.

wire는 여전히 설정된:

```text
Idle
Start
Data
Stop
```

구조를 사용한다.

변하는 것은:

```text
LPUART 내부 buffering
service request timing
CPU/ISR/DMA가 data를 공급/소비하는 방식
```

이다.

## 49. 현재 실제 코드와의 연결

### TX

현재 code-used:

```text
STAT.TDRE
DATA Write
```

FIFO OFF Polling.

### RX

현재 code-used:

```text
STAT.RDRF
STAT.OR
DATA Read
```

FIFO OFF Polling.

### FIFO/WATER

현재:

```text
Not used
```

이며 Stage 11A 학습 coverage만 Register Reference에 등록한다.

## 50. Living Reference 등록 후보

`register-index.md` 최종 통합 후보:

```text
LPUART STAT live status
LPUART STAT W1C event/error
LPUART STAT R/W control
LPUART DATA TX/RX access semantic
LPUART DATA receive metadata
LPUART FIFO capability/enable/empty/flush/error
LPUART WATER count/watermark
```

Tracking origin:

```text
2026-08-12 / Day 7 UART source
```

Runtime 분리:

```text
TDRE/RDRF/OR/DATA → code-used
FIFO/WATER        → not-used
```

## 51. Raw Value Catalog 등록 후보

최종 통합 후보:

### `0x00C00000` — LPUART STAT reset

입력 Stage 7B:

```text
TDRE / TC reset-active 상태와 연결
```

정확한 full field decode는 최신 RM 확인 후 확정한다.

### `0x00C00011` — LPUART FIFO reset

입력 Stage 11A:

```text
FIFO size capability
+
empty 상태
+
enable bits off
```

로 해석한다.

exact bit decode는 최신 RM 확인 후 확정한다.

## 52. 미검증 항목

- STAT의 모든 field exact bit position
- TC exact bit position
- STAT의 각 field exact access type
- W1C event 전체 목록의 current Revision 확인
- STAT R/W control write-preservation rule
- DATA numeric reset value
- DATA exact bit layout
- DATA exact supported access width
- R8/R9/T8/T9 exact semantics
- NOISY/PARITYE/FRETSC/RXEMPT/IDLINE exact bit 위치
- FIFO 4-word capability의 최신 RM/Header 확인
- FIFO size field encoding
- FIFO field exact bit positions/access types
- WATER field exact bit positions
- RXWATER exact threshold rule current Revision 확인
- TXWATER exact threshold rule current Revision 확인
- RXIDEN exact semantics
- FIFO flush/current shift behavior current Revision 확인
- Actual register snapshot

## 53. 관련 문서

- [LPUART TX/RX Data Path and Status Semantics](../uart/lpuart-tx-rx-data-path-and-status.md)
- [LPUART BAUD and CTRL Registers](lpuart-baud-control-registers.md)
- [Register Access Fundamentals](register-access-fundamentals.md)
- [Raw Value Catalog](raw-value-catalog.md)
- [Register Master Index](register-index.md)
- [Open Issues](open-issues.md)

## 54. 참고 자료

입력 자료:

- Day 7 Stage 5 — TX Internals
- Day 7 Stage 6 — RX Internals
- Day 7 Stage 7B — STAT / DATA
- Day 7 Stage 11A — FIFO / WATER
- Interlude — DATA Read/Write is not the same storage
- 사용자 제공 실제 Day 7 Build/Board 동작 코드
- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- 입력 패키지가 사용한 S32K144 Reference Manual Rev.1 Draft H

후속 검증 기준:

- 저장소가 채택한 최신 S32K1xx MCU Family Reference Manual 기준선
- 현재 설치된 `S32K144_LPUART.h`
- 실제 S32K144EVB-Q100 환경
