---
title: S32K144 ADC Trigger, Polling and Interrupt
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
last_verified: 2026-08-10
---

# S32K144 ADC Trigger, Polling and Interrupt

> [!NOTE]
> **Revision / verification boundary**
>
> 저장소의 현재 S32K144 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2와
> S32K1xx Data Sheet Rev.15이다. 이 문서의 상세 section 번호와 일부 직접 대조 내용에는
> 입력 학습 패키지에서 사용한 S32K144 standalone 자료 및 Rev.13 교차검수 흔적이 남아 있다.
> 따라서 설명 깊이와 최신 Revision 검증 완료 상태를 동일하게 취급하지 않는다.
> Rev.14.2 본문, 현재 RTD header, 실제 MCU Mask Set과의 최종 대조는 `OPEN-008` 추적 대상으로 둔다.

## 0. 목적

현재 동작 코드는 다음 구조이다.

```text
Trigger Source        = Software
Conversion Mode       = One-shot
Completion Detection  = Polling
Result Transfer       = CPU Read
```

코드로 보면:

```c
IP_ADC0->SC1[0] =
    ADC_SC1_ADCH(channel);

while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}

result = IP_ADC0->R[0];
```

이 문서의 목적은 이 구조를 기준점으로 삼아 다음 네 질문을 분리하는 것이다.

```text
1. 누가 Conversion을 시작하는가?
2. ADC는 한 번 시작한 뒤 몇 번 변환하는가?
3. 완료 사실을 CPU가 어떻게 아는가?
4. 결과를 누가 가져가는가?
```

이 문서에서는 1번과 3번을 중심으로 다룬다.

```text
Trigger:
- Software Trigger
- Hardware Trigger

Completion:
- Polling
- Interrupt
```

Result transfer의 DMA 방식은 ADC-DMA 파이프라인 문서에서 별도 문서로 다룬다.

---

## 1. 반드시 분리해야 하는 네 축

ADC 사용 방식을 한 단어로 "Polling ADC", "Interrupt ADC", "DMA ADC"라고 부르면
Trigger와 Result transfer까지 섞일 수 있다.

정확한 분류:

| 축 | 현재 코드 | 다른 선택지 |
|---|---|---|
| Trigger Source | Software | Hardware |
| Conversion Repetition | One-shot | Continuous |
| Completion Notification | Polling | Interrupt |
| Result Transfer | CPU Read | DMA |

예를 들어 다음 조합은 모두 가능하다.

```text
Software Trigger + One-shot + Polling + CPU Read
Software Trigger + One-shot + Interrupt + CPU Read
Hardware Trigger + One-shot + Polling + CPU Read
Hardware Trigger + One-shot + Interrupt + CPU Read
Hardware Trigger + One-shot + DMA
Hardware Trigger + Continuous/periodic acquisition + DMA
```

따라서:

```text
Software Trigger ≠ Polling
Hardware Trigger ≠ Interrupt
Interrupt ≠ DMA
```

이다.

---

## 2. 현재 코드 — Software Trigger + Polling

현재 일반 Conversion:

```c
static uint32_t ADC0_ReadChannel(uint32_t channel)
{
    uint32_t result;

    IP_ADC0->SC1[0] =
        ADC_SC1_ADCH(channel);

    while ((IP_ADC0->SC1[0] &
            ADC_SC1_COCO_MASK) == 0u)
    {
    }

    result =
        IP_ADC0->R[0];

    adc_conversion_count++;

    return result;
}
```

Hardware 관점:

```text
CPU
 │
 │ SC1A.ADCH = 12
 ▼
ADC Trigger Control
 │
 │ Software Trigger
 ▼
Sample & Hold
 │
 ▼
SAR Conversion
 │
 ▼
RA Write
 │
 ▼
COCO = 1
 ▲
 │ CPU가 계속 SC1A Read
 │
CPU Polling 종료
 │
 │ RA Read
 ▼
adc_raw_pot
```

여기서 ADC Hardware는 CPU가 while loop를 도는 동안 독립적으로 Sampling/SAR를 수행한다.

즉:

```text
ADC 자체가 Blocking
```

이 아니라:

```text
CPU 코드가 완료까지 Busy-wait
```

하는 구조이다.

---

## 3. Software Trigger란 무엇인가

현재:

```text
SC2.ADTRG = 0
```

이다.

이 상태에서 SC1A의 ADCH에 유효 Channel을 Write하면 Conversion이 시작된다.

```text
CPU Register Write
       ↓
SC1A.ADCH = 12
       ↓
ADC Hardware가 Software Trigger Event로 해석
       ↓
Conversion Start
```

중요:

```text
SC1A Write
= 단순 Configuration 저장
```

만이 아니다.

현재 모드에서는 **Write 자체가 Hardware Event**다.

---

## 4. Software Trigger의 장점

현재 POT→PWM 실습에서는 Software Trigger가 매우 적합하다.

### 4.1 흐름이 명확하다

```text
ADC_Start
→ COCO
→ Rn
→ PWM Update
```

를 C 코드에서 직접 추적할 수 있다.

### 4.2 필요한 순간에만 변환

Application이:

```text
"지금 값이 필요하다"
```

고 판단한 순간 변환한다.

### 4.3 단순한 Channel 변경

```c
ADC0_ReadChannel(12u);
ADC0_ReadChannel(other_channel);
```

처럼 Software가 Conversion 순서를 직접 제어하기 쉽다.

### 4.4 Debug가 쉬움

Breakpoint로:

```text
Trigger 직전
Conversion 완료
Result Read
```

을 직접 관찰하기 쉽다.

---

## 5. Software Trigger의 한계 — Sampling 시점이 CPU 실행에 종속됨

예를 들어 정확히 1 ms 간격으로 Sensor를 Sampling하고 싶다고 가정한다.

Software가 다음처럼 동작하면:

```text
Loop A 수행 시간
Interrupt 지연
분기
Memory access
다른 peripheral 처리
        ↓
ADC Start 시점
```

이 영향을 받을 수 있다.

이상적인 목표:

```text
0.000 ms
1.000 ms
2.000 ms
3.000 ms
```

Software execution 영향을 받으면:

```text
0.000 ms
1.014 ms
2.008 ms
3.021 ms
```

처럼 시작 시점이 흔들릴 수 있다.

이러한 Sampling time variation을 일반적으로 **jitter**라고 부른다.

POT 밝기 제어처럼 사람이 천천히 돌리는 입력에서는 큰 문제가 아닐 수 있다.

하지만 다음 Application에서는 중요해진다.

```text
- Motor current sampling
- PWM 특정 위상에서의 전류/전압 측정
- Audio / waveform acquisition
- 일정 주기의 Sensor sampling
- Control loop
```

---

## 6. Hardware Trigger란 무엇인가

Hardware Trigger에서는 CPU가 Conversion 시작 Register Write를 매번 하지 않는다.

기본 개념:

```text
다른 Hardware Peripheral
        ↓
Trigger Signal / Pulse
        ↓
ADC Trigger Control
        ↓
Conversion Start
```

ADC에서는:

```text
SC2.ADTRG = 1
```

로 Hardware Trigger mode를 사용한다.

이때 Conversion 시작 조건은 ADC Hardware Trigger input과 pre-trigger/channel selection 조건에 의해 결정된다.

---

## 7. Hardware Trigger가 바꾸는 것은 “시작 주체”

Software Trigger:

```text
CPU
 ↓ Register Write
ADC
```

Hardware Trigger:

```text
Timer / PDB / Trigger network
 ↓ Hardware Event
ADC
```

Sample & Hold와 SAR 자체는 바뀌지 않는다.

즉:

```text
Trigger 방식이 바뀜
≠
ADC 변환 알고리즘이 바뀜
```

이다.

둘 다 결국:

```text
Channel
 ↓
Sample
 ↓
Hold
 ↓
SAR
 ↓
Result
 ↓
COCO
```

경로를 사용한다.

---

## 8. S32K144의 Hardware Trigger 구조 — 두 가지 큰 방식

S32K144 Reference Manual은 ADC Hardware Trigger scheme을 크게 두 가지로 구분한다.

```text
1. PDB Triggering
2. TRGMUX Triggering
```

### 8.1 PDB Triggering

Reference Manual이 **default / suggested** 방식으로 설명한다.

S32K144에서는 Pair가 고정되어 있다.

```text
PDB0 ↔ ADC0
PDB1 ↔ ADC1
```

PDB는 ADC에 단순 Trigger pulse만 보내는 것이 아니라,
ADC Channel을 사전에 준비시키는 **pre-trigger**도 제공한다.

개념:

```text
Timer / FTM / 외부 Trigger
        ↓
TRGMUX
        ↓
PDB0
 ├─ pre-trigger
 │     ↓
 │  ADC0 channel preconditioning
 │
 └─ trigger
       ↓
     ADC0 conversion start
```

현재 POT Polling 실습에서는 이 경로를 사용하지 않는다.

---

## 9. Pre-trigger가 왜 따로 필요한가

Hardware Trigger에서:

```text
"Conversion 시작"
```

만 알려줘서는 어떤 ADC Channel을 측정할지 미리 결정해야 한다.

PDB pre-trigger는 ADC의 Hardware Channel Selection을 준비시키는 역할을 한다.

개념:

```text
Pre-trigger
   ↓
ADC에게
"다음 Conversion은 이 SC1 slot/channel을 준비"
   ↓
Trigger
   ↓
실제 Conversion Start
```

Reference Manual의 ADC Trigger Concept에서는 PDB pre-trigger가 실제 Trigger보다 먼저 발생하여
ADC Block을 precondition한다고 설명한다.

---

## 10. PDB0 ↔ ADC0의 COCO Feedback

PDB Hardware Trigger에는 중요한 Closed-loop 성격이 있다.

한 PDB pre-trigger/trigger가 ADC Conversion을 시작하면:

```text
PDB 내부 해당 pre-trigger lock 활성
```

된다.

그 lock은 ADC에서:

```text
COCO
```

가 돌아오면 해제된다.

```text
PDB0
 │
 │ pre-trigger + trigger
 ▼
ADC0
 │
 │ conversion
 ▼
COCO
 │
 └─────────────→ PDB0 lock release
```

즉 COCO는 CPU Polling용 Flag일 뿐 아니라 PDB-ADC Hardware handshake에도 사용될 수 있다.

이 때문에 Hardware Trigger 환경에서 COCO 동작을 임의로 바꾸는 Compare/Average 설정은 Trigger scheduling과 함께 검토해야 한다.

---

## 11. Optional TRGMUX Triggering

S32K144는 PDB를 거치지 않고 TRGMUX scheme으로 ADC Hardware Trigger를 구성할 수도 있다.

Reference Manual의 chip-specific ADC 정보는 TRGMUX를 통해 ADC를 Trigger할 수 있는 source 예로 다음을 제시한다.

```text
CMP output
LPIT
RTC
LPTMR
```

특히 LPIT은 최대 4개의 ADC pre-trigger 경로와 연결될 수 있다.

구조:

```text
LPIT channel
    ↓
TRGMUX
    ↓
ADC hardware trigger / pre-trigger
    ↓
ADC conversion
```

PDB 방식과 비교하면 TRGMUX direct scheme의 pre-trigger 수에는 더 강한 제한이 있다.

---

## 12. FTM과 ADC Hardware Trigger의 관계를 정확히 구분

FTM은 ADC trigger timing과 연결할 수 있지만,
현재 자료에서 대표적으로 설명되는 구조는 다음이다.

```text
FTM counter-init / channel-match trigger
        ↓
PDB trigger input
        ↓
PDB pre-trigger / ADC trigger
        ↓
ADC
```

즉:

```text
FTM → PDB → ADC
```

구조를 먼저 이해하는 것이 안전하다.

반면 LPIT은 chip-specific ADC 설명에서 TRGMUX를 통해 직접 ADC Hardware Trigger source로 명시된다.

---

## 13. Hardware Trigger의 가장 큰 장점 — Timing Determinism

예:

```text
PWM
 ├─ 전류 ripple 큰 구간
 └─ 전류가 안정된 구간
```

특정 위치에서 ADC를 Sampling해야 한다면:

```text
CPU가 언제 ADC_Start()를 실행하느냐
```

보다:

```text
PWM counter match
        ↓
Hardware trigger
        ↓
정해진 위치에서 ADC start
```

가 훨씬 재현성이 좋다.

CPU가 다음 일을 하고 있어도:

```text
CAN processing
UART
Main loop
Interrupt handling
```

Trigger timing은 Peripheral Hardware가 만든다.

단, 실제 ADC Sample point에는 Hardware path latency와 ADC Sampling start latency가 존재하므로,
정밀 제어에서는 Reference Manual timing을 기준으로 설계해야 한다.

---

## 14. Hardware Trigger는 CPU를 “완전히 없애는 것”이 아니다

Hardware Trigger를 사용하더라도 결과 처리 방식은 별도다.

예:

```text
Hardware Trigger
        ↓
ADC Conversion
        ↓
COCO
```

그 다음:

```text
Polling
```

할 수도 있고,

```text
Interrupt
```

를 발생시킬 수도 있고,

```text
DMA
```

로 결과를 SRAM에 옮길 수도 있다.

따라서:

```text
Hardware Trigger = DMA
```

가 아니다.

---

## 15. Trigger Latching과 Arbitration

Hardware Trigger source가 여러 개거나 ADC가 이미 바쁜 상태일 수 있다.

S32K144 ADC에는 Multiplexed Trigger request를 Latched하고 처리하는 구조가 존재한다.

제어·보정 Register 문서에서 본:

```text
SC2.TRGSTLAT
SC2.TRGPRNUM
SC2.TRGSTERR
CFG1.CLRLTRG
```

가 여기에 연결된다.

개념:

```text
Trigger 0 도착
Trigger 1 도착
ADC가 현재 conversion 중
        ↓
Trigger Handler가 request latch
        ↓
우선순위 / 처리 가능 시점 판단
        ↓
다음 conversion
```

---

## 16. Trigger가 너무 빠르면 어떻게 되는가

ADC 처리 능력보다 Trigger가 빠르면 새 Trigger를 놓칠 수 있다.

```text
Trigger A
   ↓
ADC busy
   ↓
Trigger B 도착
   ↓
기존 request가 이미 latch/processing
   ↓
miss / trigger status error
```

이 경우 `TRGSTERR` 같은 Status를 통해 문제를 진단할 수 있다.

따라서 Hardware Trigger는:

```text
Timer만 원하는 주기로 설정하면 끝
```

이 아니다.

반드시:

```text
Trigger Period
>
최악 조건 ADC Conversion / Average / Compare handling time
```

을 고려해야 한다.

---

## 17. PDB 방식의 중요한 주의 — CLRLTRG

Reference Manual은 PDB Trigger handler 동작 중에:

```text
CFG1.CLRLTRG
```

로 latched trigger를 임의 Clear하지 말라고 명시한다.

이유:

```text
PDB
→ ADC trigger
→ lock
→ ADC COCO feedback 기다림
```

이라는 Closed loop가 있기 때문이다.

처리 중 trigger latch를 중간에서 Clear하면:

```text
미래 conversion이 발생하지 않음
COCO가 돌아오지 않음
PDB가 불명확한 상태에 빠질 수 있음
```

이라는 문제가 생길 수 있다.

즉 `CLRLTRG`는 Hardware Trigger 환경에서 매우 조심해야 하는 command bit다.

---

## 18. Polling — 현재 방식

현재:

```c
while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}
```

CPU 흐름:

```text
Read COCO
 ↓
0?
 ├─ YES → 다시 Read
 └─ NO  → 다음 코드
```

이 방식을 Busy-wait Polling이라고 볼 수 있다.

---

## 19. Polling의 장점

### 단순함

Control flow가 매우 명확하다.

```text
Start
→ Wait
→ Read
```

### 결과 ordering이 쉬움

함수 return 시점에 결과가 이미 존재한다.

```c
adc_raw_pot = ADC0_ReadChannel(12u);
```

다음 줄에서는 `adc_raw_pot`을 바로 사용해도 된다.

### Debug가 쉬움

Polling loop와 result read 사이를 직접 관찰 가능하다.

---

## 20. Polling의 단점

ADC Hardware가 변환하는 동안 CPU는:

```text
COCO?
COCO?
COCO?
...
```

만 한다.

즉 CPU 시간이 낭비된다.

현재 POT 실습에서는 ADC conversion 시간이 매우 짧고 Application이 단순하므로 큰 문제가 아닐 수 있다.

그러나 다음에서는 불리해진다.

```text
여러 ADC channel
높은 sampling rate
RTOS task
CAN/UART processing
Control algorithm
저전력 mode
```

---

## 21. Polling의 가장 위험한 점 — Timeout이 없음

현재:

```c
while (COCO == 0u)
{
}
```

에는 탈출 조건이 COCO 하나뿐이다.

ADC Clock 문제나 Trigger 문제로 COCO가 영원히 0이면:

```text
CPU 영구 대기
```

가 된다.

실전에서는:

```text
while(COCO==0)
{
    if(timeout)
    {
        error handling;
        break;
    }
}
```

같은 방식을 고려한다.

현재 학습 코드에서는 Hardware 흐름을 단순하게 보기 위해 Timeout을 넣지 않았다.

---

## 22. Interrupt — 완료를 CPU가 “계속 확인하지 않아도” 되는 방식

ADC `SC1n.AIEN`:

```text
0 → Conversion complete interrupt disable
1 → Conversion complete interrupt enable
```

Reference Manual의 핵심 조건:

```text
COCO becomes set
+
AIEN = 1
        ↓
ADC interrupt request asserted
```

즉 Interrupt source는 독립적인 "ADC 완료 이벤트"가 하나 더 존재하는 것이 아니라:

```text
COCO
```

완료 조건을 Interrupt request path에 연결하는 것이다.

---

## 23. Polling과 Interrupt의 공통점

두 방식 모두 ADC 완료 판단의 뿌리는:

```text
COCO
```

이다.

Polling:

```text
COCO
 ↑
CPU가 계속 읽음
```

Interrupt:

```text
COCO
 ↓
AIEN
 ↓
ADC IRQ request
 ↓
NVIC
 ↓
CPU ISR
```

따라서:

```text
Polling → Interrupt로 바뀌면 ADC conversion 자체가 바뀐다
```

는 잘못된 이해다.

Sampling/SAR는 동일하다.

**완료 사실을 CPU에 전달하는 방법만 달라진다.**

---

## 24. Interrupt Hardware Path

개념적으로:

```text
ADC conversion complete
        ↓
RA result transfer
        ↓
SC1A.COCO = 1
        ↓
SC1A.AIEN = 1 ?
        ↓ YES
ADC interrupt request
        ↓
NVIC
 ├─ enable?
 ├─ pending?
 ├─ priority?
 └─ CPU가 받을 수 있는 상태?
        ↓
Cortex-M exception entry
        ↓
ADC ISR
```

NVIC의 ISER/ICPR/IPR/Vector 구조 자체는 이전 LPIT Interrupt 학습에서 이미 다뤘으므로 이 문서에서는 반복하지 않는다.

---

## 25. AIEN이 1이어도 NVIC가 Disable이면?

```text
ADC:
COCO=1
AIEN=1
→ ADC IRQ request 생성
```

까지는 가능하다.

하지만 NVIC에서 ADC IRQ가 Disable이면:

```text
CPU ISR 진입
```

까지 이어지지 않는다.

즉 Interrupt path는 최소 두 계층을 모두 Enable해야 한다.

```text
Peripheral:
AIEN

Core:
NVIC IRQ enable
```

이전 LPIT의:

```text
LPIT TIE
+
NVIC ISER
```

와 같은 구조다.

---

## 26. ADC Interrupt에서 Peripheral Flag를 별도로 W1C할 필요가 있는가

LPIT에서는:

```text
MSR.TIF0 = W1C
```

였기 때문에 ISR에서 Flag를 직접 Clear했다.

ADC는 다르다.

`COCO`는:

```text
Rn read
또는
SC1n write
```

에 의해 Clear된다.

따라서 ADC ISR에서 Result를:

```c
adc_raw = IP_ADC0->R[0];
```

읽으면 이 Read 자체가 COCO clear와 연결된다.

즉:

```text
ADC ISR:
R[0] Read
→ result 획득
→ COCO clear
```

이다.

이 차이를 LPIT 방식과 혼동하면 안 된다.

---

## 27. Interrupt 방식의 기본 Software 구조

현재 Polling:

```text
main
 ↓
ADC start
 ↓
while(COCO==0)
 ↓
R read
 ↓
PWM update
```

Interrupt 구조:

```text
main
 ↓
ADC start
 ↓
다른 작업 수행
        │
        │ ADC complete
        ▼
       ISR
        │
        ├─ R read
        ├─ adc_raw 저장
        └─ data_ready flag
        │
        ▼
       return

main
 ↓
data_ready?
 ↓
PWM update
```

---

## 28. ISR에서 어디까지 할 것인가

두 가지 설계가 가능하다.

### 방식 A — ISR에서 전부 처리

```text
ADC ISR
 ├─ RA read
 ├─ mV scaling
 ├─ PWM scaling
 └─ FTM C1V write
```

장점:

```text
ADC 완료 → PWM 반영 지연 최소
```

단점:

```text
ISR 실행시간 증가
다른 Interrupt 지연
분석 복잡
향후 Filtering 추가 시 더 무거워짐
```

---

## 29. 방식 B — ISR은 결과만 확보

추천 학습 구조:

```text
ADC ISR
 ├─ RA read
 ├─ adc_raw 저장
 └─ flag = 1
```

Main:

```text
if(flag)
{
    flag = 0;
    mV 계산;
    PWM 계산;
    C1V update;
}
```

장점:

- ISR이 짧음
- ISR과 Application processing 역할 분리
- Moving Average 추가 쉬움
- RTOS Task 구조로 확장 쉬움

현재 실습의 다음 Interrupt 변형에서는 이 방식이 학습상 더 적합하다.

---

## 30. Interrupt Latency

ADC가 COCO를 Set한 순간과 ISR 첫 instruction 실행 사이에는 시간이 존재한다.

```text
COCO Set
  ↓
Peripheral IRQ request
  ↓
NVIC arbitration
  ↓
현재 CPU 상태
  ↓
Register stacking
  ↓
Vector fetch
  ↓
ISR
```

이 시간을 Interrupt Latency라고 본다.

Latency는 다음에 따라 달라질 수 있다.

```text
현재 실행 중인 ISR
다른 높은 priority IRQ
critical section / global mask
bus/memory timing
```

따라서 Interrupt는 Polling보다 CPU 효율은 좋지만:

```text
완료 즉시 0 cycle 후 ISR
```

은 아니다.

---

## 31. Polling과 Interrupt의 Response 비교

Polling은 CPU가 이미 Flag를 보고 있으므로:

```text
COCO Set
→ 다음 Poll read에서 즉시 감지
```

될 수 있다.

Interrupt:

```text
COCO Set
→ IRQ path
→ exception entry
→ ISR
```

Overhead가 있다.

따라서 작은 단일 ADC conversion에서:

```text
Interrupt가 무조건 더 빠르다
```

고 말할 수 없다.

Interrupt의 핵심 장점은:

```text
CPU가 기다리지 않아도 된다
```

는 것이다.

---

## 32. Interrupt Overhead

ISR 진입에는 일반적으로:

```text
exception entry
automatic stacking
vector fetch
handler execution
exception return
unstacking
```

비용이 있다.

ADC가 극도로 높은 빈도로 매 sample interrupt를 발생시키면:

```text
CPU가 대부분 ISR만 처리
```

하는 상황도 가능하다.

이때 DMA가 유리해진다.

ADC-DMA 파이프라인 문서의 핵심으로 연결된다.

---

## 33. Interrupt Overrun / Data 손실 사고방식

ADC가 새 결과를 만들기 전에 이전 Result를 CPU가 처리할 수 있는지 생각해야 한다.

현재 One-shot Software Trigger에서는:

```text
ISR 또는 Main이 다음 Trigger를 내기 전
새 Conversion이 없음
```

이므로 관리가 쉽다.

하지만 다음 조합에서는 경쟁이 생긴다.

```text
Continuous conversion
Hardware periodic trigger
빠른 trigger rate
```

예:

```text
Result 1 complete
  ↓
IRQ pending
  ↓
CPU 다른 높은 priority ISR 처리 중
  ↓
Result 2 complete
```

이때 Result slot과 COCO semantics, Trigger queue/latching, Application buffer 구조를 함께 고려해야 한다.

즉 Interrupt를 쓴다고 자동으로 모든 sample이 보존되는 것은 아니다.

---

## 34. ISR에서 Rn을 읽어야 하는 이유

ADC COCO는 Rn read에 의해 Clear된다.

ISR이:

```text
flag만 set하고
Rn을 안 읽음
```

하면 COCO가 계속 Set된 상태로 남을 수 있다.

Interrupt request가 level/event path에서 어떻게 유지되는지는 Peripheral/Core 구현에 따라 주의가 필요하므로,
ADC ISR에서는 일반적으로 해당 완료 Result를 읽어 completion condition을 소비하는 흐름이 자연스럽다.

```text
ISR entry
 ↓
Rn read
 ↓
COCO clear
 ↓
new data 저장
 ↓
return
```

---

## 35. Interrupt와 Calibration

제어·보정 Register 문서에서 본 것처럼 Calibration 완료도:

```text
COCO = 1
```

을 사용한다.

따라서 해당 SC1n의:

```text
AIEN = 1
```

이면 Calibration 완료도 Interrupt path를 사용할 수 있다.

현재 코드에서는 Calibration을 Polling한다.

즉 Application은 필요에 따라:

```text
Calibration completion Polling
일반 conversion completion Interrupt
```

처럼 서로 다른 정책을 사용할 수도 있다.

---

## 36. Interrupt와 Hardware Averaging

Hardware Averaging이 Enable되면:

```text
개별 conversion 완료
→ COCO 안 뜸
```

선택한 4/8/16/32회가 모두 완료된 뒤:

```text
Average result
 ↓
Rn
 ↓
COCO=1
 ↓
AIEN=1이면 IRQ
```

이다.

따라서 Interrupt rate도 Average set 단위로 낮아진다.

예:

```text
ADC raw conversion 32회
→ Interrupt 1회
```

가능.

---

## 37. Interrupt와 Automatic Compare

Compare Enable 상태에서는:

```text
Conversion complete
 ↓
Compare False
 ↓
COCO=0
 ↓
Interrupt 없음
```

이다.

Compare True:

```text
COCO=1
 ↓
AIEN=1
 ↓
Interrupt
```

즉 ADC Interrupt를:

```text
"매 Conversion 완료 notification"
```

가 아니라:

```text
"Hardware 조건이 만족된 Sensor event notification"
```

으로 사용할 수도 있다.

---

## 38. Low-Power와 ADC Interrupt

Reference Manual은 Wait / Normal Stop 상황에서 ADC가 조건을 만족하면
ADC Interrupt로 MCU를 깨우는 동작을 설명한다.

예:

```text
MCU Wait
  │
  │ ADC Hardware trigger
  ▼
ADC conversion
  ↓
COCO
  ↓
AIEN
  ↓
IRQ
  ↓
CPU Wake
```

Compare 기능까지 결합하면:

```text
Sensor threshold를 Hardware가 감시
        ↓
조건 만족할 때만 CPU Wake
```

구조도 가능하다.

이는 Polling으로 계속 CPU를 깨워두는 방식과 근본적으로 다른 저전력 설계다.

---

## 39. 현재 POT→PWM 코드의 Polling 구조를 Interrupt로 바꾼다면

현재:

```text
Main:
ADC0_ReadChannel()
  ├─ Start
  ├─ Poll
  └─ Result

PWM_SetFromADC()
```

Interrupt 변형의 권장 구조:

```text
Initialization
 ├─ ADC AIEN enable
 ├─ ADC NVIC enable
 └─ ADC first software trigger

Main loop
 ├─ 다른 작업
 └─ if(adc_data_ready)
       ├─ raw→mV
       ├─ raw→PWM
       ├─ flag clear
       └─ next ADC trigger

ADC ISR
 ├─ R[0] read
 ├─ raw 저장
 └─ data_ready=1
```

이렇게 하면:

```text
Software Trigger
+
Interrupt Completion
```

조합이 된다.

즉 Trigger 방식은 아직 그대로다.

---

## 40. 왜 다음 학습에서 Software Trigger + Interrupt부터 해야 하는가

Polling→Interrupt와 Software→Hardware Trigger를 동시에 바꾸면:

```text
동작이 달라졌을 때
무엇 때문에 달라졌는지 구분 어려움
```

이다.

추천 순서:

```text
현재:
Software Trigger + Polling

Step 1:
Software Trigger + Interrupt

Step 2:
Hardware Trigger + Interrupt

Step 3:
Hardware Trigger + DMA
```

이렇게 한 축씩 변경하면 Hardware flow가 명확하다.

---

## 41. Software Trigger + Interrupt의 시간 흐름

```text
t0
CPU: SC1A.ADCH=12

t1
ADC: Sampling

t2
ADC: SAR

t3
ADC: RA write
ADC: COCO=1
ADC: IRQ assert

t4
NVIC: pending/arbitration

t5
CPU: ADC ISR entry

t6
CPU: RA read
ADC: COCO clear

t7
CPU: ISR exit

t8
Main: data_ready 처리
Main: PWM update

t9
Main: next SC1A.ADCH=12
```

Polling과 비교하면 CPU가 `t1~t3` 동안 다른 일을 할 수 있다.

---

## 42. Hardware Trigger + Interrupt의 시간 흐름

```text
t0
Timer/PDB hardware event

t1
ADC hardware trigger

t2
Sampling

t3
SAR

t4
RA / COCO / IRQ

t5
NVIC

t6
ISR
```

CPU가 ADC start Register를 Write하지 않는다.

따라서 Sampling start timing이 CPU code flow와 분리된다.

---

## 43. Hardware Trigger + Polling도 가능한가

가능하다.

```text
Timer/PDB
 ↓
ADC Start

CPU
 ↓
COCO polling
```

이 조합은:

```text
Sampling 시작 시점은 Hardware에 맡기고
완료는 Software가 기다림
```

이다.

실용성은 Application에 따라 다르지만,
Trigger와 completion mechanism이 독립이라는 것을 보여주는 좋은 예다.

---

## 44. 정확한 ADC0 IRQ 번호에 대한 문서 정책

이 문서에서는 ADC Interrupt의 **하드웨어 원리**를 문서화한다.

정확한 S32K144 ADC0 IRQ number는 실제 구현 단계에서 다음 중 현재 Project가 사용하는 공식 mapping을 확인해 확정한다.

```text
- Device interrupt/DMA mapping
- Startup vector table
- Device header IRQn enum
```

이 문서에서는 검증되지 않은 숫자를 임의로 적지 않는다.

이미 학습한 NVIC의:

```text
IRQ / 32
IRQ % 32
IRQ / 4
priority field
```

계산 자체는 반복하지 않는다.

---

## 45. Trigger / Polling / Interrupt 정리표

| 항목 | Software Trigger | Hardware Trigger |
|---|---|---|
| 시작 주체 | CPU | Peripheral Hardware |
| 대표 설정 | `ADTRG=0` | `ADTRG=1` |
| 시작 방식 | SC1A Write | PDB/TRGMUX trigger |
| Timing | CPU flow 영향 | Hardware timing 기반 |
| Debug | 단순 | Trigger network까지 확인 |
| 적합 | 단순 sensor read | 일정 sampling / control |

Completion 비교:

| 항목 | Polling | Interrupt |
|---|---|---|
| 완료 확인 | CPU가 COCO 반복 Read | COCO+AIEN→IRQ |
| CPU Wait | Busy-wait | 다른 일 가능 |
| Overhead | polling cycles | ISR entry/exit |
| 단순성 | 높음 | 중간 |
| 저전력 | 불리 | 유리 |
| 고빈도 sample | CPU 부담 | ISR 폭주 가능 |

---

## 46. 현재 코드에서 CPU와 Hardware 역할 재정리

### Software Trigger + Polling 현재 구조

CPU:

```text
SC1A Write
COCO 반복 Read
RA Read
PWM 계산
```

ADC Hardware:

```text
Channel apply
Sample
SAR
RA write
COCO set
```

### Software Trigger + Interrupt

CPU Main:

```text
SC1A Write
다른 작업
data-ready processing
```

ADC Hardware:

```text
Sample
SAR
RA
COCO
IRQ request
```

NVIC/Core:

```text
pending
priority
exception entry
ISR
```

ISR:

```text
RA read
data ready
```

### Hardware Trigger + Interrupt

CPU는 start에서도 빠진다.

```text
PDB/Timer
 ↓
ADC
 ↓
IRQ
 ↓
CPU
```

---

## 47. Failure Injection / Debugging

### 47.1 AIEN=1, NVIC disable

예상:

```text
COCO는 정상 Set
ADC IRQ request 생성 가능
하지만 ISR 진입 안 함
```

확인:

```text
SC1A.COCO
SC1A.AIEN
NVIC enable/pending
```

---

### 47.2 NVIC enable, AIEN=0

예상:

```text
ADC conversion 정상
COCO=1
IRQ request 없음
ISR 진입 안 함
```

즉 Peripheral source enable과 NVIC enable은 둘 다 필요하다.

---

### 47.3 ISR에서 R[0]을 읽지 않음

가능 문제:

```text
COCO가 clear되지 않음
completion event가 소비되지 않음
다음 interrupt/result 흐름이 꼬일 수 있음
```

ADC 완료 ISR에서는 결과 Read와 Flag side effect를 함께 고려해야 한다.

---

### 47.4 Hardware Trigger인데 ADTRG=0

Hardware trigger signal이 와도 Software Trigger mode이므로 기대한 방식으로 Conversion이 시작되지 않는다.

---

### 47.5 ADTRG=1인데 Hardware trigger network 미구성

현재 `ADC0_ReadChannel()`처럼 SC1A Write 후 COCO polling하면:

```text
실제 hardware trigger가 없음
→ conversion start 안 됨
→ COCO 0
→ 무한 Polling
```

가능.

---

### 47.6 Trigger period가 conversion보다 너무 빠름

```text
ADC busy
새 trigger
새 trigger
...
```

Trigger latch/error 또는 sample loss 가능.

확인:

```text
ADACT
TRGSTLAT
TRGSTERR
PDB sequence error / trigger status
```

ADC-DMA 파이프라인 문서에서 Trigger frequency와 DMA buffer까지 연결한다.

---

## 48. Debugger 관찰 추천

현재 Polling 코드에서 먼저 볼 것:

```text
SC2.ADTRG
SC1A.AIEN
SC1A.COCO
SC2.ADACT
RA
```

Interrupt 변형 후 추가:

```text
NVIC Enable
NVIC Pending
NVIC Active
Vector/handler
adc_data_ready
ISR entry counter
```

Hardware Trigger 변형 후 추가:

```text
SIM ADC trigger scheme select
PDB trigger/pre-trigger status
또는 TRGMUX route
TRGSTLAT
TRGSTERR
ADACT
COCO
```

---

## 49. 추천 실습 순서

### 실습 A — 현재 Polling 관찰

코드 변경 없음.

목표:

```text
SC1A Write
→ ADACT
→ COCO
→ RA
```

상태 전이 확인.

---

### 실습 B — Software Trigger + Interrupt

변경:

```text
AIEN = 1
ADC IRQ NVIC Enable
ADC ISR
```

Trigger는 그대로:

```text
SC1A Write
```

유지.

목표:

```text
Polling while 제거
Main이 다른 작업 가능
ISR에서 RA Read
```

확인.

---

### 실습 C — Hardware Trigger + Interrupt

Trigger를:

```text
PDB0 또는 TRGMUX/LPIT
```

로 이동.

목표:

```text
ADC start 시점에서 CPU 제거
```

확인.

---

### 실습 D — Trigger timing 비교

Software trigger와 timer-based hardware trigger의 sampling scheduling 차이를
Debugger counter/log로 비교한다.

측정 장비 확보 후에는 실제 trigger/pin timing 측정으로 확장한다.

---

## 50. Trigger/Polling/Interrupt 문서 확인 문제

1. Software Trigger와 Polling은 같은 개념인가?
2. 현재 ADC conversion을 실제 시작시키는 CPU write는 무엇인가?
3. Hardware Trigger로 바꾸면 Sample & Hold와 SAR 알고리즘도 달라지는가?
4. S32K144에서 기본/권장 ADC Hardware Trigger scheme은 무엇인가?
5. PDB0는 어느 ADC와 pair를 이루는가?
6. PDB pre-trigger와 trigger의 역할 차이는?
7. PDB가 ADC COCO를 feedback으로 사용하는 이유는?
8. LPIT은 어떤 경로로 ADC Hardware Trigger source가 될 수 있는가?
9. Hardware Trigger timing이 Software Trigger보다 일정해질 수 있는 이유는?
10. Hardware Trigger를 사용하면 결과도 자동으로 SRAM에 저장되는가?
11. Polling이 Blocking이라는 말은 ADC가 CPU를 멈춘다는 뜻인가?
12. 현재 Polling loop에 Timeout이 없으면 어떤 failure가 가능한가?
13. ADC Interrupt는 어떤 flag/event를 기반으로 발생하는가?
14. AIEN=1이더라도 NVIC가 disable이면 ISR에 들어가는가?
15. NVIC가 enable이어도 AIEN=0이면 ADC 완료 IRQ가 발생하는가?
16. ADC ISR에서 Rn read가 중요한 이유는?
17. Polling에서 Interrupt로 바꾸면 ADC conversion 속도가 자동으로 빨라지는가?
18. Interrupt 방식에서 CPU가 얻는 가장 큰 이점은 무엇인가?
19. Hardware Average 32회를 사용할 때 ADC Interrupt는 일반적으로 몇 개의 개별 conversion마다 발생하는가?
20. Compare가 False이면 Interrupt가 발생하지 않을 수 있는 이유는?
21. Hardware Trigger period가 ADC processing보다 빠르면 어떤 상태를 확인해야 하는가?
22. 왜 다음 실습에서는 Software Trigger + Interrupt부터 먼저 해야 하는가?

---

## 51. 출처 추적

| 내용 | 기준 자료 |
|---|---|
| 현재 Polling 코드 | [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c) |
| AIEN / COCO 관계 | S32K144 RM §35.4.1 |
| Software/Hardware Trigger | S32K144 RM §35.4.6, §35.5.3 |
| ADC trigger source/scheme | S32K144 RM §35.1.5~§35.1.7 |
| PDB0-ADC0 / PDB1-ADC1 | S32K144 RM chip-specific ADC trigger information |
| PDB trigger concept / COCO feedback | S32K144 RM §35.1.9 |
| PDB 기능 | S32K144 RM Ch.37 |
| LPIT ADC trigger | S32K144 RM §39.1.2 |
| Hardware average interrupt timing | S32K144 RM §35.5.4.6 |
| Compare와 interrupt 관계 | S32K144 RM §35.5.5 |
| Wait/Stop wakeup | S32K144 RM §35.5.8~§35.5.9 |

## 관련 문서

- [ADC Core Conversion Registers](../register-reference/adc-core-conversion-registers.md)
- [ADC Control and Calibration Registers](../register-reference/adc-control-calibration-registers.md)
- [ADC DMAMUX and eDMA Pipeline](adc-dmamux-edma-pipeline.md)
- [ADC/PWM Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
