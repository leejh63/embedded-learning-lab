---
title: S32K144 LPUART Clock, Baud, Oversampling and Resynchronization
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

# S32K144 LPUART Clock, Baud, Oversampling and Resynchronization

> [!NOTE]
> **Revision / implementation boundary**
>
> 이 문서는 Day 7 UART 학습 패키지의 Stage 3, Stage 4 및 관련 Q&A를
> 하나의 Clock / RX Timing 문서로 재구성한 후보본이다.
>
> 현재 실제 Day 7 코드에서는 `SOSC 8 MHz → SOSCDIV2 /1 → PCC LPUART1 → LPUART1`을 사용하고,
> `BAUD.OSR=15`, `BAUD.SBR=52`, `BOTHEDGE=0`, `RESYNCDIS=0` 구조를 사용한다.
> 현재 프로젝트는 S32 Design Studio 3.6.6 /
> `S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06`을 기준으로 한다.
>
> 입력 학습 패키지의 일부 세부 Register 설명은 구 Reference Manual 자료를 기반으로 하므로
> 정확한 bit 조건과 낮은 OSR 영역의 Programming Rule은 후속 최신 RM / Header 대조 전까지
> 검증 완료로 취급하지 않는다.

## 1. 문서 목적

UART의 Baud Rate를 이해할 때 가장 흔한 혼동은 다음 두 질문을 섞는 것이다.

```text
CPU가 몇 MHz로 실행되는가?
```

와:

```text
LPUART가 어느 Clock으로 bit timing을 만드는가?
```

는 같은 질문이 아니다.

이 문서는 다음 흐름을 연결한다.

```text
Clock Source
    ↓
SCG Divider
    ↓
PCC Source Select / Gate
    ↓
LPUART Functional Clock
    ↓
OSR / SBR
    ↓
Baud Rate
    ↓
RX Oversampling
    ↓
Start Detection / Sampling
    ↓
Resynchronization
```

이 문서를 읽은 뒤 다음을 설명할 수 있어야 한다.

- CPU Core Clock과 LPUART Functional Clock이 왜 다를 수 있는가?
- S32K144의 현재 8 MHz Clock이 LPUART1까지 어떻게 도달하는가?
- `OSR field = 15`가 왜 actual 16x를 의미하는가?
- `SBR=52`에서 실제 Baud가 왜 약 9615.38이 되는가?
- Receiver는 Clock wire 없이 어떻게 Start / Data / Stop 위치를 찾는가?
- Oversampling은 왜 wire에 16개의 pulse를 추가하는 기능이 아닌가?
- Resynchronization이 왜 Baud mismatch를 완전히 없애지는 못하는가?
- UART에는 왜 CAN식 bit stuffing이 필요하지 않은가?

## 2. CPU Clock과 Peripheral Functional Clock

CPU는 Core/System Clock을 이용해 instruction을 실행한다.

LPUART는 자신의 내부 Baud Generator와 Receiver Sampling을 구동하기 위한
Peripheral Functional Clock을 사용한다.

개념적으로:

```text
Clock Generator / Source Tree
        │
        ├── CPU Core / System Clock
        │
        ├── Bus / Interface Clock
        │
        ├── Flash / Slow Clock
        │
        └── Peripheral Functional Clock
                  ↓
               LPUART
```

따라서:

```text
CPU = 80 MHz
```

라고 해서:

```text
LPUART Baud Generator 입력 = 80 MHz
```

라고 자동으로 결론내리면 안 된다.

현재 Day 7에서는 LPUART1이 별도의 8 MHz functional clock 경로를 사용한다.

## 3. BUS / Interface Clock과 Functional Clock도 구분한다

Peripheral Register를 CPU가 읽고 쓰는 경로와
Peripheral 내부 logic이 실제 기능을 수행하는 clock은 역할이 다를 수 있다.

개념:

```text
CPU
 ↓
Bus / Register Interface
 ↓
LPUART Registers
```

와:

```text
LPUART Functional Clock
 ↓
Baud Generator
 ↓
TX / RX Timing
```

은 서로 다른 관점이다.

즉 다음 질문을 분리한다.

```text
CPU가 LPUART Register에 접근하는 timing은 무엇인가?
```

```text
LPUART가 TX bit width를 만드는 Clock은 무엇인가?
```

Day 7의 Baud 계산에서는 두 번째가 핵심이다.

## 4. SCG와 PCC의 역할

현재 학습에서 Clock 역할을 크게 나누면:

```text
SCG
= Clock Source와 Divider를 구성

PCC
= Peripheral별 Functional Clock Source 선택과 Gate 제어
```

이다.

SCG는 SOSC, FIRC, SIRC, SPLL 등 Clock Source와
관련 Divider output을 제공한다.

PCC는 특정 Peripheral이 그중 어느 source를 받을지 선택한다.

```text
SCG clock outputs
      ↓
PCC PCS
      ↓
PCC CGC
      ↓
Peripheral
```

## 5. 현재 Day 7 LPUART1 Clock 경로

현재 코드의 실제 학습 기준:

```text
S32K144EVB-Q100
Y3 External Crystal
        ↓
      8 MHz
        ↓
       SOSC
        ↓
SOSCDIV2 /1
        ↓
      8 MHz
        ↓
PCC LPUART1 PCS=1
        ↓
CGC Enable
        ↓
LPUART1 Functional Clock
      8 MHz
```

즉 Baud Generator 계산의 입력은:

```text
fLPUART = 8,000,000 Hz
```

로 사용한다.

## 6. SOSC 설정과 Valid 상태

현재 코드의 학습 흐름은 다음과 같다.

```text
SOSCDIV2 = /1
      ↓
SOSCCFG
- RANGE 설정
- External Crystal / Resonator mode
      ↓
SOSC Enable
      ↓
SOSCVLD 대기
      ↓
8 MHz clock 사용 가능
```

여기서 중요한 원칙은
Clock Source를 단순히 Register에 enable했다고 바로 사용 가능하다고 가정하지 않고
Hardware의 valid 상태를 확인하는 것이다.

정확한 RANGE encoding 등은 후속 Register Reference에서
현재 RM / Header와 별도로 추적한다.

## 7. UART를 위해 SPLL / Core 80 MHz가 반드시 필요한 것은 아니다

이전 Clock 학습에서는 대표적으로:

```text
SOSC 8 MHz
    ↓
SPLL
    ↓
Core / System 80 MHz
```

같은 System Clock 경로를 사용했다.

하지만 현재 UART 실습의 Baud 생성은:

```text
SOSC 8 MHz
    ↓
SOSCDIV2 /1
    ↓
LPUART1 8 MHz
```

경로를 직접 사용한다.

따라서 UART를 9600 baud로 동작시키기 위해
반드시 먼저 SPLL 160 MHz / Core 80 MHz 전환을 해야 한다고 볼 수 없다.

정리하면:

```text
CPU Core Clock 설정
≠
LPUART Functional Clock 설정
```

이다.

물론 실제 전체 Project에서는 다른 Peripheral과 System Clock 요구가 있을 수 있으므로
Project Clock Configuration 전체를 무시한다는 뜻은 아니다.

## 8. PCC의 PCS와 CGC

현재 학습 코드에서는 LPUART1 PCC 설정을 다음 역할로 구분한다.

```text
PCS
= LPUART1 Functional Clock Source 선택

CGC
= LPUART1 Clock Gate Enable
```

현재 코드에서는 PCS 값 `1`을 사용해 `SOSCDIV2`를 선택한다.

개념 초기화 순서:

```text
1. LPUART1 Clock Gate Disable
2. PCS 변경
3. Clock Gate Enable
4. LPUART Register 설정
```

실제 코드 역시 PCS 변경 전 CGC를 clear한 뒤
source select와 gate enable을 수행한다.

정확한 encoding과 변경 제한 조건은 후속 Register Reference에서
현재 공식 자료와 다시 대조한다.

## 9. Baud Rate Generator

LPUART의 Baud Rate는
Functional Clock을 그대로 wire에 출력하는 것이 아니다.

입력 Clock을 `OSR`과 `SBR` 조건으로 나누어 원하는 line rate를 만든다.

현재 학습에서 사용하는 공식:

```text
Baud =
LPUART Functional Clock
-----------------------
(OSR + 1) × SBR
```

현재 값:

```text
Functional Clock = 8,000,000 Hz
OSR field        = 15
Actual OSR       = 16
SBR              = 52
```

따라서:

```text
Baud =
8,000,000
-----------
16 × 52

= 8,000,000 / 832
≈ 9615.3846 baud
```

이다.

## 10. OSR Field 값과 Actual Oversampling Ratio

현재 코드:

```text
BAUD.OSR = 15
```

하지만 실제 Oversampling Ratio는:

```text
OSRactual = OSRfield + 1
          = 15 + 1
          = 16
```

이다.

따라서 문서에서 다음 둘을 구분한다.

```text
OSR field value = 15
Actual oversampling ratio = 16x
```

`OSR=15이므로 15x`라고 해석하지 않는다.

## 11. SBR

목표 9600 baud에서 ideal SBR을 역산하면:

```text
SBRideal =
8,000,000
-----------
16 × 9600

≈ 52.0833
```

SBR field는 현재 학습에서는 integer value를 사용하므로
`52`를 선택한다.

그 결과 실제 계산상 Baud는 정확히 9600이 아니라
약 9615.38이 된다.

## 12. Baud Error

목표:

```text
9600 baud
```

계산상 실제:

```text
9615.3846 baud
```

오차:

```text
(9615.3846 - 9600)
------------------- × 100
       9600

≈ +0.1603 %
```

이다.

이 값은 Register 설정과 Clock 값을 기준으로 한 계산값이다.

현재 단계에서는 실제 oscillator tolerance, Board component tolerance,
온도/전압 영향까지 포함한 실측 Baud Error를 의미하지 않는다.

## 13. Bit Time과 Character Time

목표 9600 baud:

```text
Tbit = 1 / 9600
     ≈ 104.1667 us
```

8-N-1은 10 line bits이므로:

```text
Tchar = 10 × Tbit
      ≈ 1.0417 ms
```

계산상 actual 9615.38 baud에서는:

```text
Tbit ≈ 104 us
Tchar ≈ 1.04 ms
```

규모가 된다.

이 시간 값은 이후 Polling, FIFO, Interrupt, DMA에서
`새 Byte가 어느 속도로 도착할 수 있는가`를 판단하는 기본 시간 척도다.

## 14. Payload Throughput

8-N-1:

```text
Start 1
Data  8
Stop  1
-------
10 line bits
```

이므로 payload efficiency는:

```text
8 / 10 = 80 %
```

목표 9600 baud 기준:

```text
9600 × 0.8
= 7680 payload bit/s
= 960 payload byte/s
```

이다.

이 값은 Frame overhead만 계산한 이상적 수치다.

## 15. 왜 Baud를 무조건 가장 높게 하지 않는가

Baud가 올라가면 Character를 더 빨리 전송할 수 있다.

8-N-1 기준:

```text
9600 baud
→ 약 1.0417 ms / char

115200 baud
→ 약 86.8 us / char

1 Mbaud
→ 10 us / char
```

하지만 bit time이 짧아질수록 다음 오차/지연이
한 bit에서 차지하는 상대적 비중이 커진다.

- TX/RX Clock mismatch
- Jitter
- Rise / Fall time
- Noise
- Line capacitance / loading
- Receiver sampling margin
- Software service latency
- 상대 장치 / Bridge의 지원 한계

따라서 높은 Baud는 `무조건 좋은 설정`이 아니라
필요 throughput과 전체 timing margin을 함께 보고 선택한다.

## 16. Oversampling은 Receiver 내부 Timing 기법이다

UART RX는 별도 Clock wire를 받지 않는다.

그렇다고 CPU가 PTC6를 GPIO처럼 계속 읽어서 bit를 만드는 것도 아니다.

개념적으로:

```text
PTC6
 ↓
LPUART Receiver Hardware
 ↓
Internal Sampling Clock
 ↓
Start / Data / Stop 판정
 ↓
완성된 Data
 ↓
DATA / Status
```

현재 16x oversampling에서는 한 UART bit time을
내부적으로 더 작은 timing unit으로 나누어 관찰한다.

목표 9600 baud를 단순 계산하면:

```text
1 bit ≈ 104.17 us
104.17 us / 16
≈ 6.51 us
```

규모의 internal sampling timing이 된다.

## 17. Oversampling은 Wire에 16개 Pulse를 추가하지 않는다

`16x Oversampling`을 다음과 같이 이해하면 잘못이다.

```text
한 UART bit를 wire에 16번 보낸다
```

또는:

```text
wire에 sampling pulse 16개를 추가한다
```

가 아니다.

wire는 여전히:

```text
Start
D0
D1
...
D7
Stop
```

만 존재한다.

16x는 Receiver 내부에서
각 bit의 시간 위치를 더 세밀하게 추적하기 위한 timing 기준이다.

또한 16개의 sample 결과를 일반 RAM array에 모두 저장한다는 의미도 아니다.

## 18. Receiver가 Start를 찾는 개념

Receiver가 Idle 상태에서 HIGH를 관찰하고 있다고 생각해 보자.

새 Frame이 오면:

```text
Idle HIGH
    ↓
1 → 0 transition
    ↓
Start Candidate
```

가 된다.

하지만 짧은 Noise pulse도 순간적으로 `1 → 0`을 만들 수 있다.

따라서 입력 학습 자료는 다음 두 단계를 구분한다.

```text
Falling edge 검출
≠
Valid Start 확정
```

개념적으로 Receiver는 Start 후보 timing을 잡은 뒤
예상 Start bit의 중심 부근에서 LOW가 계속 유효한지 확인한다.

## 19. Bit Center를 보는 이유

Bit 경계 부근은 다음 영향에 상대적으로 취약하다.

- TX/RX Clock 차이
- Edge transition
- Jitter
- Noise

따라서 bit의 중앙 부근은
정상적으로 안정된 logic level을 관찰하기 좋은 위치다.

개념적으로:

```text
bit start              bit center              bit end
   |-----------------------|-----------------------|
                    sampling region
```

Receiver는 Start에서 timing 기준을 잡고
Data bit 위치의 중심 부근을 따라간다.

## 20. 모든 16개 Sample을 단순 Majority 하는 것은 아니다

`16x`라는 말 때문에:

```text
한 bit에서 16개를 전부 읽고
8개보다 많은 값을 선택한다
```

라고 단순화하면 안 된다.

입력 학습 자료는 bit center 주변의 여러 sample을 이용한
majority decision 개념을 설명한다.

예를 들어 center 부근 sample이:

```text
1 0 1
```

이라면 majority는 `1`이지만
sample disagreement 자체는 Noise 관찰과 연결될 수 있다.

정확한 S32K144 LPUART의 sampling point 정의는
최신 Reference Manual 재검증 대상이다.

## 21. Noise Flag를 해석할 때 주의할 점

입력 자료의 설명에서는 center sample이 서로 일치하지 않는 경우
Noise Flag가 의미를 가질 수 있다고 설명한다.

중요한 개념은:

```text
Noise Flag = 1
```

이 곧바로:

```text
최종 decoded byte가 반드시 틀렸다
```

는 뜻은 아니라는 것이다.

Noise 관련 sample disagreement가 관찰되었지만
majority 결과 자체는 원래 bit와 같을 수도 있다.

정확한 Flag set 조건과 clear semantic은
후속 Register Reference에서 현재 RM 기준으로 별도 검증한다.

## 22. Start와 Data 0은 왜 구분할 수 있는가

Start도 LOW이고 Data bit 0도 LOW다.

Receiver가 구분하는 이유는 전압이 다르기 때문이 아니다.

```text
Start 검출
   ↓
Frame timing 기준 확정
   ↓
Bit Counter / Receiver State 진행
   ↓
D0 slot
   ↓
D1 slot
   ↓
...
   ↓
Stop slot
```

처럼 **시간 위치와 State**가 있기 때문이다.

동일하게 다음 셋도 모두 HIGH일 수 있다.

```text
Data 1
Stop
Idle
```

하지만 Receiver는 현재 Frame State를 알고 있기 때문에 역할을 구분한다.

## 23. D0에서 Stop까지 Sampling 위치가 진행된다

Start가 유효하다고 판단되면
Receiver는 내부 timing 기준을 이용해 다음 slot으로 진행한다.

```text
Start
  ↓
D0
  ↓
D1
  ↓
D2
  ↓
...
  ↓
D7
  ↓
Stop
```

각 slot에서 `HIGH/LOW가 무엇인가`뿐 아니라
`지금 어떤 slot인가`가 의미를 결정한다.

이 구조가 UART가 별도 Clock wire 없이도
Frame을 복원할 수 있는 핵심이다.

## 24. Stop과 Framing Error

정상적인 현재 8-N-1 Frame에서는 Stop 위치에서 HIGH가 기대된다.

만약 Receiver가 Stop slot이라고 판단한 시점에 LOW가 관찰되면
Framing Error와 연결될 수 있다.

가능한 원인을 개념적으로 나누면:

- 송수신 Baud / Clock mismatch
- 서로 다른 Frame format
- Noise
- 비정상적으로 긴 LOW
- Receiver가 Frame timing을 잘못 추적한 경우

이 문서는 실제 Fault 재현이나 Debugging 절차까지 다루지 않는다.

## 25. TX와 RX Clock이 독립이면 Phase Drift가 누적될 수 있다

UART 송신기와 수신기는 Clock wire를 공유하지 않는다.

예를 들어:

```text
TX의 실제 bit time
≠
RX가 예상하는 bit time
```

이라면 Start에서 timing이 맞았더라도
bit가 진행될수록 sample 위치가 조금씩 밀릴 수 있다.

개념적으로:

```text
Start
거의 일치
  ↓
D0
조금 차이
  ↓
D4
더 누적
  ↓
D7 / Stop
가장 큰 누적 차이가 나타날 수 있음
```

따라서 Frame 후반의 sampling margin이
worst-case 판단에서 중요하다.

## 26. TX가 빠른 경우와 RX가 빠른 경우

### TX가 더 빠른 경우

실제 TX bit가 RX 예상보다 짧으면
RX sample point는 상대적으로 점점 뒤쪽으로 이동한다.

### RX가 더 빠른 경우

RX가 bit 시간을 더 짧게 예상하면
sample point가 상대적으로 점점 앞쪽으로 이동한다.

어느 방향이든 중요한 것은
Start에서 잡은 timing 차이가 Frame 전체에서 누적될 수 있다는 것이다.

## 27. Resynchronization

현재 Day 7 코드에서는 BAUD 설정에서:

```text
RESYNCDIS = 0
```

상태를 사용하며
입력 학습 자료는 이를 `Resynchronization 사용 가능`으로 설명한다.

기본 개념:

```text
Frame 진행 중
새로운 유효 1 → 0 transition 관찰
        ↓
Receiver sampling phase를 다시 보정할 기회
```

즉 Start에서 잡은 timing에만 완전히 의존하지 않고
Frame 내부 transition을 이용해 phase error를 줄일 수 있는 구조다.

## 28. Resynchronization은 새로운 Start로 처리하는 것이 아니다

Frame 내부의 모든 falling edge를 새 Character Start로 해석하면
정상 Data pattern 자체를 받을 수 없다.

따라서 Resynchronization의 의미는:

```text
현재 Frame bit index는 유지
+
Sampling phase만 보정
```

하는 개념으로 이해해야 한다.

즉:

```text
Resync
≠
Frame Reset
≠
새 Character 시작
```

이다.

## 29. Resynchronization이 Baud Mismatch를 완전히 해결하지 못하는 이유

Resynchronization은 reliability를 높일 수 있지만
worst-case Baud mismatch 자체를 없애지는 못한다.

가장 중요한 이유는
모든 Data pattern이 Frame 내부에 추가 falling edge를 제공하지 않기 때문이다.

### 0x00

```text
Start = 0
D0~D7 = 0
```

Start 이후 긴 LOW가 이어질 수 있다.

즉 Frame 내부 추가 `1 → 0` edge가 없을 수 있다.

### 0xFF

```text
Start = 0
D0~D7 = 1
```

Start 이후 HIGH 영역이 길어져
역시 Frame 내부의 보정 기회가 제한될 수 있다.

### Alternating Pattern

```text
10101010...
```

같은 pattern은 transition이 많기 때문에
phase correction 기회가 상대적으로 많을 수 있다.

하지만 이것도 arbitrary한 Clock mismatch를 허용한다는 뜻은 아니다.

## 30. Worst-Case에서는 Edge가 적은 Pattern을 고려해야 한다

Resynchronization이 잘 동작하는 edge-rich byte만 보면
Clock mismatch 내성이 실제보다 좋아 보일 수 있다.

worst-case 관점:

```text
Start에서 timing을 잡음
        ↓
Frame 내부 추가 보정 edge가 거의 없음
        ↓
D7 / Stop까지 drift 누적
```

가능성을 고려해야 한다.

따라서:

> Resynchronization은 noise나 baud mismatch가 있을 때 reliability를 개선하지만
> worst-case baud mismatch 자체를 해결하지는 않는다.

라는 결론을 유지한다.

## 31. Back-to-Back Frame과 다음 Start

UART Frame 사이에 긴 Idle gap은 필수가 아니다.

```text
Frame A
...
Stop = 1
        ↓
Frame B
Start = 0
```

이면 Stop의 HIGH에서 다음 Start의 LOW로
`1 → 0` transition이 생긴다.

이것은 새 Frame의 Start 후보로 사용된다.

따라서 다음을 구분한다.

```text
Frame 내부 falling edge
→ Resynchronization 기회

Stop / Idle → Start falling edge
→ 새 Frame Start 후보
```

## 32. BOTHEDGE

현재 Day 7 baseline은:

```text
OSR field = 15
Actual OSR = 16x
BOTHEDGE = 0
```

이다.

입력 학습 자료는 낮은 Oversampling Ratio 영역에서는
sampling edge를 보강하기 위해 `BOTHEDGE` 설정 조건을 함께 고려해야 한다고 설명한다.

다만 정확히 어느 OSR field / actual OSR 구간에서
BOTHEDGE가 필수 또는 허용되는지는
입력 패키지가 사용한 구 RM 조건을 그대로 최신 규칙으로 승격하지 않는다.

후속 Register Reference에서:

- 최신 S32K1xx RM
- 현재 RTD Header의 BAUD field
- 실제 사용 OSR 범위

를 기준으로 재확인한다.

현재 16x baseline에서는 `BOTHEDGE=0`을 사용한다.

## 33. 낮은 OSR과 높은 Baud의 Trade-off

Baud 공식:

```text
Baud =
Functional Clock
-----------------
Actual OSR × SBR
```

만 보면 OSR을 낮추어 더 높은 Baud 조합을 만드는 것이 가능해 보일 수 있다.

하지만 OSR은 단순한 산술 divider가 아니라
Receiver sampling resolution과도 연결된다.

따라서:

```text
OSR을 낮춤
→ 가능한 Baud 조합 증가 가능
```

만 보고 결정하지 않는다.

함께 볼 항목:

- Baud Error
- Receiver Sampling Margin
- BOTHEDGE 조건
- 상대 장치 Clock mismatch
- 실제 line condition
- Software service rate

이다.

## 34. Oversampling과 CAN Bit Stuffing은 완전히 다른 기능이다

UART Oversampling:

```text
Wire Data는 그대로
↓
RX Hardware가 내부적으로 더 세밀한 timing으로 관찰
```

CAN Bit Stuffing:

```text
Protocol 규칙에 따라
Wire bit stream 자체에 추가 bit 삽입
```

이다.

따라서 UART가 16x oversampling을 사용해도:

```text
Start + 8 Data + Stop
```

이라는 8-N-1 Character 길이는 그대로 10 line bits다.

Oversampling 때문에 160개의 wire bit가 되는 것이 아니다.

## 35. Sampling Clock과 Wire Baud를 분리한다

현재 9600 baud / 16x 개념에서:

```text
Wire
약 104 us마다 한 line bit

Receiver 내부 timing
그보다 더 작은 간격으로 sampling 위치 추적
```

이다.

즉:

```text
Wire Baud
≠
Internal Sampling Clock
```

이다.

이 구분이 없으면
OSR을 `wire에 신호를 더 많이 넣는 기능`으로 오해하게 된다.

## 36. Current Code의 BAUD 설정

현재 코드는 raw literal 하나를 직접 넣는 대신
OSR과 SBR을 의미 단위로 나누어 설정한다.

개념적으로:

```c
BAUD =
    OSR(15)
  | SBR(52);
```

결과:

```text
OSR field = 15
Actual OSR = 16
SBR = 52
BOTHEDGE = 0
RESYNCDIS = 0
SBNS = 0 → 1 Stop
TDMAE = 0
RDMAE = 0
```

현재 단계의 핵심은
`0x0F000034` 같은 raw value를 외우는 것이 아니라
그 값이 어떤 Field 조합을 의미하는지 이해하는 것이다.

정확한 Raw Decode와 bit position은 후속 Register Reference로 이동한다.

## 37. Cookbook Clock Helper와 현재 Project를 구분한다

Cookbook 예제는 예제 자체가 동작하도록
Clock initialization helper를 포함할 수 있다.

그러나 현재 Project가 이미 별도의 Clock 설정을 갖고 있다면
Cookbook helper를 그대로 추가 실행하는 방식이 항상 적절한 것은 아니다.

이 문서에서 Cookbook의 역할:

```text
예제 흐름 / 개념 참고
```

현재 구현의 기준:

```text
현재 Project의 실제 Clock Source
+
현재 RTD Header
+
현재 사용 Register / Symbol
```

이다.

따라서 Cookbook의 이전 API / Helper / raw literal이
현재 RTD 3.0.0 QLP06 코드와 다를 수 있음을 전제로 한다.

## 38. 이전 Clock 학습과의 관계

기존 Clock 학습에서는 System Clock 전체를 다음처럼 구성할 수 있었다.

```text
SOSC
 ↓
SPLL
 ↓
Core / Bus / Flash
```

현재 UART 학습에서는 그 전체 경로를 다시 복제하는 것이 목적이 아니다.

UART에서 필요한 질문은:

```text
현재 LPUART1 Functional Clock Source가 무엇인가?
주파수는 실제로 얼마인가?
OSR과 SBR은 무엇인가?
그 결과 Baud는 얼마인가?
```

이다.

따라서 기존 Clock 일반 이론은 재사용하고
UART-specific clock path만 이 문서에서 연결한다.

## 39. 이 문서에서 의도적으로 제외하는 내용

현재 요청에 따라 다음은 제외한다.

- Oscilloscope로 실제 bit width 측정
- Logic Analyzer raw waveform / decoder 비교
- Clock / Baud Hardware Debugging 절차
- Noise injection
- Baud mismatch fault test
- Frequency tolerance 실측
- Interrupt / DMA service timing 측정
- 실제 Receiver 내부 sampling point 계측
- Register View 기반 검증 절차

이 문서는 계산과 Hardware 구조 이해를 위한 Concept 문서다.

## 40. 현재 미검증 항목

후속 검증 대상:

- 최신 RM 기준 BAUD Register의 정확한 Field definition
- OSR 허용 범위
- 낮은 OSR에서 BOTHEDGE가 요구되는 정확한 조건
- Resynchronization의 정확한 device-specific 조건
- Noise Flag의 정확한 set / clear semantics
- 현재 Board의 실제 oscillator tolerance
- 실제 Baud waveform
- 실제 peer / OpenSDA가 허용하는 속도 범위
- Cookbook의 구 Clock 주석과 현재 공식 자료 간 차이

이 문서에서는 입력 학습 패키지에 설명이 존재한다는 이유만으로
미검증 세부값을 최신 기준 확정값으로 승격하지 않는다.

## 41. 관련 문서

- [UART Frame, Signal and Timing Fundamentals](uart-frame-signal-and-timing.md)
- [S32K144 EVB LPUART Routing and OpenSDA](s32k144-evb-lpuart-routing-and-opensda.md)
- [Clock Sources and Oscillators](../clock/clock-sources-and-oscillators.md)
- [SPLL, Clock Tree and Clock Domains](../clock/spll-clock-tree-and-clock-domains.md)
- [S32K144 Register Reference](../register-reference/README.md)

## 42. 정리

현재 Day 7의 Clock / Baud 경로:

```text
Y3 8 MHz
  ↓
SOSC
  ↓
SOSCDIV2 /1
  ↓
8 MHz
  ↓
PCC LPUART1
  ↓
LPUART1 Functional Clock
  ↓
OSR field 15 → actual 16x
SBR 52
  ↓
약 9615.38 baud
  ↓
약 104 us / line bit
  ↓
RX Oversampling / Start Detection
  ↓
Data / Stop Sampling
```

핵심 규칙:

1. CPU Clock과 LPUART Functional Clock은 같은 개념이 아니다.
2. UART Baud 계산에서는 실제 LPUART Functional Clock을 사용한다.
3. 현재 functional clock은 8 MHz로 사용한다.
4. `OSR field=15`는 actual 16x다.
5. `SBR=52`에서 계산상 약 9615.38 baud가 된다.
6. Oversampling은 wire에 추가 bit를 넣지 않는다.
7. Receiver는 Start timing, bit index, center sampling으로 Data를 복원한다.
8. TX/RX Clock 차이는 Frame 후반까지 phase drift로 누적될 수 있다.
9. Resynchronization은 추가 falling edge를 이용해 phase를 보정할 수 있다.
10. 그러나 edge가 없는 pattern이 있으므로 worst-case Baud mismatch 자체를 없애지는 못한다.
11. 낮은 OSR의 세부 BOTHEDGE 조건은 최신 RM 재검증 대상이다.
12. Cookbook Clock Helper를 현재 RTD Project에 무조건 그대로 적용하지 않는다.

## 43. 참고 자료

입력 학습 패키지에서 사용한 자료:

- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- S32K144EVB-Q100 Schematic Rev.C1
- 입력 패키지가 사용한 구 S32K144 Reference Manual 자료
- S32K1xx Data Sheet Rev.15 식별정보

현재 저장소 후속 검증 기준:

- S32K1xx MCU Family Reference Manual 최신 저장소 기준 Revision
- `S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06` Header
- 실제 S32K144EVB-Q100 Board / oscillator configuration
