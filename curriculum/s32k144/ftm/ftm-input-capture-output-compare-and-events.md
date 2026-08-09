---
title: S32K144 FTM Input Capture, Output Compare and Events
document_type: concept
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-09
---

# S32K144 FTM Input Capture, Output Compare and Events

FTM Channel은 PWM 출력만 담당하지 않는다. Mode에 따라 **외부 Edge의 시간을 Hardware로 기록하는 Input Capture**, 특정 Counter 시점에 Event를 만드는 **Output Compare**, 주기적인 파형을 반복하는 **PWM**으로 사용할 수 있다.

이 문서는 세 기능을 같은 Counter/Channel 구조 위에서 비교하고, `CnV`, `CHF`, `CHIE`, Polling, Interrupt, DMA가 어떤 관계인지 설명한다.

> 현재 저장소 공식 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2이다. 이 문서의 상세 Field 동작은 업로드된 Day 5 자료에서 직접 대조한 Rev.13을 우선적인 기술 근거로 사용하며, Rev.14.2 FTM 본문 직접 재대조는 Pending이다.

## 관련 문서

- [FTM Counter, Channel and PWM](ftm-counter-channel-and-pwm.md)
- [GPIO Pin Control과 Register 구조](../gpio/gpio-registers-and-pin-control.md)
- [Interrupt Routing, NVIC and Vector Table](../interrupts/interrupt-routing-nvic-and-vector-table.md)
- [eDMA Architecture, TCD and Transfer Flow](../edma/edma-architecture-tcd-and-transfer-flow.md)
- [DMAMUX and Peripheral DMA Requests](../edma/dmamux-and-peripheral-dma-requests.md)
- [FTM Core Registers](../register-reference/ftm-core-registers.md)
- [FTM PWM / Synchronization / Output Registers](../register-reference/ftm-pwm-sync-output-registers.md)
- [FTM Fault / Filter / Configuration Registers](../register-reference/ftm-fault-filter-config-registers.md)
- [FTM Document Index](../../../references/s32k144-ftm-document-index.md)

---

## 1. Channel 방향은 Mode에 따라 달라진다

FTM Channel은 고정 Input 전용 또는 Output 전용이 아니다.

```text
                 FTM Channel n
                       │
          ┌────────────┴────────────┐
          │                         │
        Input                     Output
          │                         │
   Input Capture          Output Compare / PWM
```

PORT MUX로 Pad를 FTM Channel에 연결한 뒤, FTM 내부 Mode 설정이 해당 Channel을 Input 또는 Output으로 사용한다.

```text
Input Capture
→ CHn = Input

Output Compare
→ CHn = Output

PWM
→ CHn = Output
```

---

## 2. GPIO Input과 Input Capture의 질문이 다르다

### GPIO `PDIR`

GPIO Input은 현재 Logic Level을 읽는다.

```text
Pin
 ↓
Input Buffer
 ↓
GPIO PDIR[n]
 ↓
CPU Read
```

질문은:

```text
"지금 이 순간 HIGH인가 LOW인가?"
```

이다.

Button처럼 느린 상태를 확인할 때 적합하다.

### FTM Input Capture

Input Capture의 질문은:

```text
"Pin Edge가 정확히 어느 Counter 시점에 발생했는가?"
```

이다.

예를 들어 FTM Counter가 진행 중일 때:

```text
... 1248 1249 1250 1251 ...
              ↑
          External Edge
```

Hardware가 Event 순간의 Counter 값을 저장한다.

```text
External Edge
    ↓
FTM Input Logic
    ↓
현재 CNT = 1250
    ↓
CnV ← 1250
    ↓
CHF = 1
```

CPU가 나중에 `CnV`를 읽더라도 저장된 값은 Event 발생 시점의 Timestamp이다.

---

## 3. Hardware Capture가 필요한 이유

Software Polling만으로 Edge를 검출하면 실제 Edge와 CPU가 발견한 시점 사이에 지연이 생길 수 있다.

원인은 다음과 같다.

- Main Loop 실행 시간
- 다른 함수 실행
- Interrupt 처리
- Flash wait state
- Compiler optimization
- Branch 실행 시간
- RTOS Scheduling

```text
실제 Edge
    ↓
____|‾‾‾‾‾‾‾‾‾

        ↑
  CPU가 나중에 확인
```

Input Capture에서는 Timestamp 저장 자체를 FTM Hardware가 수행한다.

```text
Edge
 ↓
Hardware Capture
 ↓
CnV에 Timestamp 보존
 ↓
CPU가 나중에 처리
```

따라서 Interrupt Latency가 존재하더라도 ISR 진입 시각 자체가 Capture Timestamp가 되는 것은 아니다.

---

## 4. Input Capture Hardware 경로

단순화한 흐름은 다음과 같다.

```text
Physical Pin
    ↓
Pin MUX
    ↓
FTM_CHn Input
    ↓
Synchronizer
    ↓
Optional Input Filter
    ↓
Edge Detector
    ↓
Rising / Falling 선택
    ↓
Capture Event
    ├─ CNT → CnV
    ├─ CHF = 1
    ├─ 조건에 따라 Interrupt request
    ├─ 조건에 따라 DMA request
    └─ ICRST 조건에 따라 Counter reset
```

비동기 외부 신호가 MCU 내부 Sequential Logic에 직접 들어가는 것이 아니라 Synchronizer와 필요한 경우 Filter를 거친다는 점이 중요하다.

---

## 5. Independent Input Capture Mode

기본 Independent Input Capture를 이해할 때는 `MSB:MSA`와 `ELSB:ELSA`만 보는 것으로 끝내지 않는다. 다른 고급 Mode 설정도 Channel 해석에 영향을 줄 수 있다.

기본적인 Independent 설정에서는 다음 조건을 전제로 한다.

```text
DECAPEN = 0
MCOMBINE = 0
COMBINE = 0
CPWMS = 0
MSB:MSA = 00
ELSB:ELSA != 00
```

이 상태에서 Edge Selection은:

| `ELSB` | `ELSA` | Input Capture 의미 |
|---:|---:|---|
| 0 | 0 | Capture disabled |
| 0 | 1 | Rising edge |
| 1 | 0 | Falling edge |
| 1 | 1 | Rising + Falling edge |

Cookbook의 CH6 예제 `CnSC=0x0C`는 기본 Independent 설정에서:

```text
MSB:MSA   = 00
ELSB:ELSA = 11
```

이므로 Both-edge Input Capture로 해석할 수 있다.

---

## 6. `CnV`의 방향이 Mode에 따라 반대다

### Output Compare / PWM

```text
Software
  ↓
CnV = Match Value
  ↓
FTM Hardware가 CNT와 비교
```

### Input Capture

```text
External Edge
    ↓
FTM Hardware
    ↓
현재 CNT
    ↓
CnV에 저장
    ↓
Software가 읽음
```

정리하면:

```text
Output Mode
Software → CnV → Hardware

Input Capture
External Event → Hardware → CnV → Software
```

Input Capture Mode에서 `CnV`는 "설정값"이 아니라 Hardware가 기록하는 Capture Result이다.

---

## 7. `CHF`는 Event Flag다

`CHF`는 Channel Event가 발생했음을 나타내는 상태 Flag이다.

Input Capture에서는:

```text
선택한 Edge 발생
  ↓
CNT → CnV
  ↓
CHF = 1
```

이다.

`CHF=1`을 곧바로 "CPU Interrupt가 발생했다"라고 해석하면 안 된다.

```text
CHF
= FTM Channel Event가 발생했다는 Hardware 상태
```

이다.

---

## 8. `CHIE`와 Capture는 별개다

`CHIE`는 Channel Interrupt 관련 Enable이다.

기본적인 Capture 관점에서는:

```text
CHIE = 0
→ Capture / CnV update / CHF set 가능
→ CPU Interrupt는 요청하지 않음

CHIE = 1
→ Channel Event가 Interrupt/DMA 경로와 연결될 수 있음
```

즉 Interrupt가 Capture를 수행하는 것이 아니다.

```text
Edge
 ↓
FTM Hardware Capture
 ├─ CNT → CnV
 └─ CHF = 1
 ↓
필요하면 Interrupt request
 ↓
NVIC
 ↓
ISR
```

**측정은 FTM이 먼저 하고, Interrupt는 결과를 CPU에 알리는 경로**다.

> S32K144 FTM DMA에서는 `DMA`와 `CHIE` 조합에 별도 의미가 있으므로 `CHIE`를 모든 상황에서 단순 CPU Interrupt Enable이라고만 기억하면 안 된다.

---

## 9. Polling과 Interrupt

### Polling

```text
FTM Hardware
 ├─ Edge Capture
 ├─ CnV 저장
 └─ CHF = 1
       ↓
CPU Main Loop
       ↓
CHF 확인
       ↓
CnV 읽기
```

장점:

- 구조가 단순하다.
- NVIC 설정이 필요하지 않다.
- 초기 학습에 적합하다.

단점:

- CPU가 상태를 반복 확인해야 한다.
- Event 처리 시점이 Main Loop 부하의 영향을 받는다.
- 빠른 Event에서는 Software 처리 정책이 중요해진다.

### Interrupt

```text
Input Edge
 ↓
FTM Capture
 ↓
CHF = 1
 ↓
Interrupt condition
 ↓
NVIC
 ↓
ISR
```

ISR에서는 일반적으로 다음과 같은 최소 처리를 수행한다.

```text
Source 확인
→ Capture Value 읽기
→ Flag 처리
→ 필요한 데이터 저장
→ ISR 종료
```

실제 IRQ 번호와 Handler 이름은 사용하는 FTM Instance와 현재 Startup/RTD Mapping에서 확인해야 한다.

---

## 10. `STATUS`와 Channel Event 확인

각 Channel의 Event 상태는 개별 `CnSC.CHF`에 존재한다. 여러 Channel을 사용하는 경우 FTM `STATUS` Register는 Channel Flag를 한 번에 확인하는 데 유용하다.

개념적으로:

```text
STATUS bit0 → CH0 event flag
STATUS bit1 → CH1 event flag
...
STATUS bit7 → CH7 event flag
```

즉 ISR 또는 Debugger에서 어떤 Channel이 Event를 만들었는지 빠르게 확인할 수 있다.

---

## 11. `CHF` Clear는 일반 W1C와 다르게 취급한다

S32K144 FTM의 Channel Flag Clear를 LPIT `MSR.TIF` 같은 일반 W1C 동작으로 동일하게 취급하면 안 된다.

업로드된 Rev.13 기반 분석에서는 다음 절차를 사용한다.

```text
1. CHF가 Set된 상태에서 CnSC Read
2. CHF bit에 0 Write
```

즉 단순히 `1`을 Write해서 Clear하는 W1C Flag와 semantic이 다르다.

Read와 Clear 사이에 새로운 Event가 들어오는 경우를 포함한 상세 동작은 FTM Register Living Reference에서 최신 RM과 다시 검증해야 한다.

---

## 12. Output Compare

Output Compare는 Input Capture와 반대 방향으로 이해할 수 있다.

```text
Input Capture
외부 Event가 언제 왔는가?
→ Event 시점의 CNT를 저장
```

```text
Output Compare
CNT가 언제 내가 지정한 값에 도달하는가?
→ 그 시점에 Output/Event 생성
```

예:

```text
CnV = 500

CNT
0
1
...
499
500 ← Compare Match
```

Match 시 설정에 따라 Output을 다음처럼 변경할 수 있다.

- Toggle
- Clear
- Set
- 변화 없음

---

## 13. Independent Output Compare Mode

기본 Independent Output Compare에서는 다음 조건을 전제로 한다.

```text
DECAPEN = 0
MCOMBINE = 0
COMBINE = 0
CPWMS = 0
MSB:MSA = 01
```

이때 `ELSB:ELSA`는 Match 시 Output 동작을 선택한다.

| `ELSB` | `ELSA` | Output Compare Match 동작 |
|---:|---:|---|
| 0 | 0 | Output 변화 없음 |
| 0 | 1 | Toggle |
| 1 | 0 | Clear |
| 1 | 1 | Set |

중요한 점은 **같은 ELS bit pattern이라도 Channel Mode가 다르면 의미가 달라진다**는 것이다.

```text
Input Capture + ELS=10
→ Falling edge

Output Compare + ELS=10
→ Clear output

EPWM + ELS=10
→ PWM polarity/level 의미
```

항상 Mode를 먼저 결정한 뒤 ELS를 해석한다.

---

## 14. Cookbook `0x14` Output Compare

Cookbook의 CH0 설정:

```text
CnSC = 0x14
```

Raw decode:

```text
0x14 = 0001 0100b
MSB:MSA   = 01
ELSB:ELSA = 01
```

기본 Independent 설정에서는:

```text
Output Compare + Toggle
```

로 해석한다.

Cookbook은 Counter Clock에 맞춰 다음 Compare 값을 계속 갱신하여 일정 간격의 Toggle Event를 만든다.

```text
C0V = 6250
→ Match

다음 C0V = 12500
→ Match

다음 C0V = 18750
→ Match
```

Output Compare의 핵심은 "다음 Event를 Counter의 어느 위치에서 만들 것인가"를 지정하는 것이다.

---

## 15. Input Capture, Output Compare, PWM의 관계

세 기능을 한 줄로 정리하면:

```text
Input Capture
= Event → Time
```

```text
Output Compare
= Time → Event
```

```text
PWM
= Period + Compare → 반복적인 Time Pattern
```

Input Capture와 Output Compare는 서로 대칭적으로 이해할 수 있다.

```text
Input Capture
Physical Edge → Timestamp → CnV

Output Compare
CnV → Timestamp Match → Physical Output/Event
```

PWM도 Counter와 Compare를 사용하지만 Hardware Mode로는 Output Compare와 동일한 기능이 아니다. Period 경계, Polarity, Synchronization, Combined Mode 등의 추가 규칙이 존재한다.

---

## 16. Synchronizer와 기본 Detection Delay

외부 Pin 신호는 MCU System Clock과 비동기일 수 있다.

```text
System Clock  ↑   ↑   ↑   ↑

External Pin     ___|‾‾‾
                 ↑
            비동기 변화
```

따라서 FTM Input은 내부 Synchronization 과정을 거친다.

업로드된 Rev.13 기반 분석에서는 Filter가 Disable된 Input Capture에서도 유효 Edge가 내부 Synchronizer와 Edge Detector를 거치면서 **System Clock Rising Edge 기준의 Detection Delay**가 존재한다고 정리되어 있다.

이 의미는 다음과 같다.

```text
Input Capture
≠ 이상적인 Analog 순간을 무한 해상도로 기록

Input Capture
= Timer Clock Resolution + Digital Synchronization 구조를 가진 Hardware Timestamp
```

빠른 신호를 측정할 때는 Counter Resolution뿐 아니라 Input synchronization limit도 고려해야 한다.

---

## 17. Input Filter

외부 Digital Signal에는 짧은 Noise 또는 Glitch가 존재할 수 있다.

```text
정상 LOW __________________

Glitch          _|‾|_
```

Filter는 새로운 Logic 상태가 일정 시간 유지되는지 확인한 뒤 유효한 변화로 전달한다.

```text
Input 변화
 ↓
Filter 확인 시작
 ↓
새 상태가 충분히 유지되는가?
 ├─ No  → Glitch로 제거
 └─ Yes → Valid edge
```

Trade-off:

```text
Noise rejection 증가
        ↔
Detection latency 증가
```

정밀 Timing 측정에서는 Filter Delay 자체가 측정값에 영향을 줄 수 있다.

업로드된 Day 5 자료에서 정리한 S32K144 기본 FTM Channel Input Filter 범위는 CH0~CH3이다. Cookbook의 Input Capture 예제는 CH6을 사용하므로 해당 예제에 동일한 Channel Filter를 그대로 적용할 수 있다고 가정하면 안 된다. 이 Instance/Channel 지원 범위는 최신 RM에서 다시 확인한다.

---

## 18. `CHIS`, `CHOV`, `TRIGMODE`

### `CHIS`

FTM이 내부에서 인식한 Channel Input State를 나타내는 Debug 관점의 상태이다.

```text
Physical Input
 ↓
Synchronizer / Filter
 ↓
CHIS
```

### `CHOV`

FTM Channel 내부 Output Value를 확인하는 데 사용할 수 있다.

```text
FTM Output Logic
 ↓
CHOV
 ↓
Polarity / Mask / Output path
 ↓
Pin MUX
 ↓
Physical Pad
```

따라서 `CHOV`와 실제 Pin 전압을 완전히 동일한 개념으로 취급하지 않는다.

### `TRIGMODE`

PWM/Compare Match를 일반 Output 파형 대신 Hardware Trigger 용도로 활용하는 기능과 관련된다. Day 5 LED PWM에서는 사용하지 않으며 ADC/PDB/TRGMUX 계열 Trigger 학습에서 다시 확인한다.

---

## 19. `ICRST` — Capture 시 Counter Reset

기본 Input Capture에서는 연속 Capture 값의 차이를 Software가 계산한다.

```text
Edge #1 → CnV = 1000
Edge #2 → CnV = 2500

Delta = 2500 - 1000 = 1500 count
```

`ICRST=1` 계열 기능을 사용하면 Capture Event와 함께 Counter를 `CNTIN` 기준으로 Reset하여 다음 Event까지의 Count를 직접 얻는 구조를 만들 수 있다.

```text
CNT 0 → ... → 1500
               ↑ Edge
               ├─ CnV = 1500
               └─ CNT reset
```

장점:

- Event-to-event Delta 계산 단순화
- Wrap-around 처리 단순화 가능

주의:

**Counter는 FTM Instance의 Channel들이 공유한다.** 한 Channel의 Capture가 Counter를 Reset하면 같은 Counter를 사용하는 다른 Channel의 Timing에도 영향을 줄 수 있다.

따라서 Multi-channel 설계에서 `ICRST`는 전체 FTM 사용 구조를 확인한 뒤 선택한다.

---

## 20. PWM Receiver를 Input Capture로 구현하는 원리

다른 MCU의 PWM을 S32K144가 측정한다고 가정한다.

```text
Transmitter MCU PWM
       ↓
      Wire
       ↓
S32K144 FTM Input Capture
```

측정하고 싶은 값:

```text
Period
Frequency
HIGH time
LOW time
Duty
```

Rising / Falling / Rising Timestamp를 확보하면 계산할 수 있다.

예:

```text
Rising #1 = 1000
Falling   = 1250
Rising #2 = 2000
Counter Clock = 1 MHz
```

그러면:

```text
HIGH Count = 1250 - 1000 = 250
Period Count = 2000 - 1000 = 1000

HIGH time = 250 us
Period = 1000 us = 1 ms
Duty = 250 / 1000 = 25%
Frequency = 1 kHz
LOW time = 750 us
```

FTM Hardware가 자동으로 수행하는 부분:

- Edge synchronization
- 선택 Edge detection
- CNT Timestamp Capture
- CnV 저장
- CHF Set
- 설정에 따른 Interrupt/DMA request

Software가 수행하는 부분:

- 이전/현재 Timestamp 관리
- Delta 계산
- Period / Frequency 계산
- Duty 계산
- Timeout / Range 판정
- 최종 Sensor 또는 Protocol 의미 해석

FTM이 곧바로 "Duty=25%"라는 결과를 Register 하나에 만들어주는 단순 Decoder는 아니다.

---

## 21. FTM Event와 DMA

개념적인 Hardware 경로는 다음과 같다.

```text
FTM Channel Event
      ↓
FTM DMA Request
      ↓
DMAMUX
      ↓
eDMA Channel
      ↓
TCD
      ↓
FTM data → SRAM buffer
```

Day 4 Software-triggered eDMA와 비교하면 eDMA가 데이터를 이동하는 원리는 같다.

```text
Day 4
CPU SSRT → eDMA Minor Loop

FTM 연계
FTM Event → DMAMUX → eDMA Minor Loop
```

달라지는 것은 **Minor Loop Request의 발생원**이다.

### S32K144의 `DMA` / `CHIE` 조합

업로드된 Rev.13 분석에서는 FTM Channel DMA Request를 사용할 때 `CnSC.DMA` 하나만으로 충분하지 않고 `CHIE`와의 조합을 함께 확인해야 한다.

정리된 조합:

| `DMA` | `CHIE` | DMA Request | Channel Interrupt |
|---:|---:|---|---|
| 0 | 0 | 없음 | 없음 |
| 0 | 1 | 없음 | `CHF=1` 조건에서 사용 |
| 1 | 0 | 없음 | 없음 |
| 1 | 1 | `CHF=1` 조건에서 사용 | DMA 경로가 우선 |

이 항목은 FTM+eDMA 실습을 진행할 때 최신 RM, DMAMUX Request Mapping, 현재 RTD Header와 다시 검증해야 한다.

필요한 전체 설정은 다음과 같이 분리해서 본다.

```text
FTM Event / DMA condition
+
Device DMA request source number
+
DMAMUX SOURCE / ENBL
+
eDMA ERQ
+
TCD
+
CHF clear timing
```

---

## 22. Counter Overflow와 Capture 계산

16-bit Counter는 Wrap-around한다.

예:

```text
... 65534 → 65535 → 0 → 1 → 2 ...
```

Capture 값이:

```text
previous = 65000
current = 500
```

이면 단순 signed subtraction은 잘못된 결과를 만들 수 있다.

Counter가 한 번 Wrap했다고 가정하면:

```text
delta = (65536 - previous) + current
      = (65536 - 65000) + 500
      = 1036 count
```

Counter Clock 1 MHz라면:

```text
1036 us
```

이다.

Capture 사이에 여러 번 Overflow할 수 있다면 두 `CnV` 값만으로는 몇 번 Wrap했는지 알 수 없다.

대응 방법 예:

- TOF Polling / Interrupt와 Software overflow counter 사용
- 더 긴 Timer 사용
- Prescaler / Counter Clock을 측정 범위에 맞게 조정
- `ICRST` 사용 검토
- 입력 신호의 유효 범위를 제한

---

## 23. Timing Resolution과 Measurement Range의 Trade-off

Counter Clock이 빨라지면 Timing Resolution은 좋아지지만 16-bit Counter가 더 빨리 Wrap한다.

예:

```text
1 MHz
→ 1 us/count
→ 약 65.536 ms 후 16-bit wrap

10 MHz
→ 0.1 us/count
→ 약 6.5536 ms 후 wrap
```

즉:

```text
Counter Clock 증가
→ Resolution 향상
→ 무Overflow 측정 범위 감소
```

Prescaler는 이 Trade-off를 설계하는 핵심 도구다.

---

## 24. GPIO Interrupt와 FTM Input Capture

둘 다 Pin Edge에 반응할 수 있지만 목적이 다르다.

| 항목 | GPIO / PORT Event | FTM Input Capture |
|---|---|---|
| 핵심 질문 | 사건이 발생했는가? | 사건이 언제 발생했는가? |
| 데이터 | Logic/Event 상태 | Timer Timestamp |
| 시간 기준 | Software 처리 영향 큼 | FTM Counter 기준 |
| 대표 용도 | Button, Wakeup | Period, Frequency, Pulse Width |

Timing 측정이 목적이면 FTM Input Capture가 더 직접적인 Hardware 기능이다.

---

## 25. Dual Edge Capture

FTM은 Channel Pair를 활용하여 두 Edge를 각각 Capture하는 고급 Mode를 제공한다.

예:

```text
Rising  → C(n)V
Falling → C(n+1)V
```

또는:

```text
Rising #1 → C(n)V
Rising #2 → C(n+1)V
```

같은 Edge 두 번은 Period 측정에, 다른 Edge 두 번은 Pulse Width 측정에 사용할 수 있다.

Day 5 필수 실습 범위는 아니지만 PWM Receiver, Sensor pulse 측정으로 확장할 때 중요하다.

---

## 26. 실제 사용 예

### Input Capture

- PWM input duty/frequency 측정
- Wheel speed / RPM Hall pulse
- Ultrasonic echo pulse width
- RC receiver pulse
- Tachometer / external pulse period

### Output Compare

- 정확한 Pin Toggle
- One-shot event
- Counter 기반 Deadline event
- 다른 Peripheral용 Trigger event

---

## 27. `CnSC` Field를 Mode와 함께 읽는 법

업로드된 Rev.13 기반 분석에서 사용하는 주요 `CnSC` Field 개념은 다음과 같다.

| Field | 개념 |
|---|---|
| `CHOV` | Channel internal output value |
| `CHIS` | Synchronized/filtered channel input state |
| `TRIGMODE` | Trigger-mode output 관련 |
| `CHF` | Channel event flag |
| `CHIE` | Interrupt/DMA request condition과 관련 |
| `MSB:MSA` | Channel mode select |
| `ELSB:ELSA` | Mode에 종속되는 edge/level select |
| `ICRST` | Capture event 시 counter reset 관련 |
| `DMA` | Channel DMA request 관련 |

정확한 bit position, access type, write-protection, clear semantic은 Register Living Reference에서 관리한다.

### 대표 Raw Value 비교

```text
0x0C
MS=00, ELS=11
→ Independent Input Capture Both Edges
```

```text
0x14
MS=01, ELS=01
→ Independent Output Compare Toggle
```

```text
0x28
MS=10, ELS=10
→ Edge-Aligned PWM 계열
```

같은 ELS Encoding이라도 Mode에 따라 의미가 달라진다는 점을 항상 함께 본다.

---

## 28. Debugger / 측정 체크리스트

Input Capture를 실습할 때 최소 다음을 확인한다.

```text
1. Counter가 정상적으로 진행하는가?
2. Pin MUX가 FTM_CHn으로 설정되었는가?
3. Input Capture Mode 조합이 맞는가?
4. 선택 Edge와 실제 Signal Edge가 일치하는가?
5. Event 후 CHF가 Set되는가?
6. CnV가 Event마다 Timestamp로 갱신되는가?
7. Delta Count가 예상 Period/Pulse Width와 일치하는가?
```

Debugger 후보:

- `FTM_SC`
- `FTM_CNT`
- `FTM_CnSC`
- `FTM_CnV`
- `FTM_STATUS`
- Input Filter Register

외부 계측기를 사용할 수 있다면 실제 PWM Period/Pulse Width와 Capture Count를 비교한다.

예:

```text
Scope Period = 약 1 ms
Capture Period Count ≈ 1000 @ 1 MHz counter
```

차이가 크면 다음 순서로 확인한다.

```text
Counter Clock 계산
→ Prescaler
→ Pin MUX
→ Edge Selection
→ Input Filter
→ Overflow 처리
→ Ground / Signal Integrity
```

---

## 29. 자주 생기는 오해

1. **Interrupt가 시간을 측정한다.**  
   아니다. FTM Capture Hardware가 Timestamp를 먼저 저장한다.

2. **`CHIE=0`이면 Capture도 동작하지 않는다.**  
   Capture/Event와 CPU Interrupt request는 구분한다.

3. **`CnV`는 항상 Software가 쓰는 Compare 값이다.**  
   Input Capture에서는 Hardware가 Captured CNT를 기록한다.

4. **`ELSB:ELSA=10`은 항상 Output Clear다.**  
   Mode에 따라 Falling Edge, Clear, PWM polarity 등 의미가 달라진다.

5. **Input Filter는 켤수록 무조건 좋다.**  
   Noise rejection과 detection latency 사이에 Trade-off가 있다.

6. **모든 FTM Channel이 동일한 Input Filter 기능을 가진다.**  
   Channel/Instance별 지원 범위를 확인해야 한다.

7. **`DMA=1`이면 FTM Event가 곧바로 eDMA로 전달된다.**  
   Channel 조건, DMAMUX, ERQ, TCD까지 전체 경로를 확인해야 한다.

8. **두 Capture 값을 빼면 항상 Period가 나온다.**  
   Counter Wrap-around와 여러 번의 Overflow 가능성을 처리해야 한다.

---

## 30. 현재 검증 상태

이 문서는 Input Capture / Output Compare를 설명하지만 이번 Day 5 Board Runtime은 **FTM0_CH1 PWM 출력**을 중심으로 수행되었다.

따라서 다음 항목은 개념/문서 분석 상태이며 실제 Runtime 검증으로 승격하지 않는다.

```text
Input Capture Board Run
Output Compare Board Run
FTM Channel Interrupt
FTM Channel DMA request
DMAMUX 연계
Input Filter 실측
Dual Edge Capture
Overflow 처리 Runtime 검증
```

후속 실습에서 위 기능을 실제로 사용하면 Lab/Example/Result를 추가하고 이 문서를 Related Evidence로 연결한다.
