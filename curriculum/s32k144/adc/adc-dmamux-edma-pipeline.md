---
title: S32K144 ADC DMAMUX and eDMA Acquisition Pipeline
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

# S32K144 ADC DMAMUX and eDMA Acquisition Pipeline

> [!NOTE]
> **Revision / verification boundary**
>
> 저장소의 현재 S32K144 기준선은 S32K1xx MCU Family Reference Manual Rev.14.2와
> S32K1xx Data Sheet Rev.15이다. 이 문서의 상세 section 번호와 일부 직접 대조 내용에는
> 입력 학습 패키지에서 사용한 S32K144 standalone 자료 및 Rev.13 교차검수 흔적이 남아 있다.
> 따라서 설명 깊이와 최신 Revision 검증 완료 상태를 동일하게 취급하지 않는다.
> Rev.14.2 본문, 현재 RTD header, 실제 MCU Mask Set과의 최종 대조는 `OPEN-008` 추적 대상으로 둔다.

> [!IMPORTANT]
> `SC2.DMAEN`이 ADC의 DMA request를 허용하더라도, 정확한 `DMAMUX CHCFG[SOURCE]`
> 번호는 실제 MCU Mask Set과 현재 프로젝트의 mapping/header를 확인하기 전 고정하지 않는다.
> S32K144의 ADC0 COCO DMA source mapping은 silicon revision에 따라 달라진 사례가 있으므로
> 이 저장소에서는 숫자를 추측하지 않고 `OPEN-008`로 추적한다.
>
> 또한 `Rn` read가 `COCO`를 Clear하는 register side effect와 DMA bus read의 관계는
> 실제 ADC→DMA 실습에서 register snapshot으로 확인하기 전까지 설계 추론으로 유지한다.

## 0. 목적

이 문서는 Day 4에서 이미 학습한 eDMA 자체의 기초를 다시 설명하지 않는다.

이미 알고 있는 것:

```text
eDMA Channel
TCD
SADDR / DADDR
SOFF / DOFF
SSIZE / DSIZE
NBYTES
CITER / BITER
Minor Loop / Major Loop
ERQ
INTMAJOR
DREQ
DMAMUX CHCFG
```

이번에 새로 연결할 핵심은 다음이다.

```text
ADC Conversion Complete
        ↓
ADC DMA Request
        ↓
DMAMUX
        ↓
eDMA Channel
        ↓
ADC Result Register → SRAM Buffer
```

현재 Polling 구현:

```text
CPU
 │ SC1A write
 ▼
ADC
 │ conversion
 ▼
COCO
 ▲
 │ CPU polling
 ▼
CPU reads R[0]
 │
 ▼
adc_raw_pot
```

DMA 적용 후 목표:

```text
Trigger
  ↓
ADC
  ↓ conversion complete
ADC DMA Request
  ↓
DMAMUX
  ↓
eDMA
  ↓
ADC R[0] → adc_samples[]
```

CPU는 **매 ADC sample마다 Result Register를 읽지 않는다.**

---

## 1. S32K144 ADC가 DMA를 지원하는 이유

Reference Manual의 chip-specific ADC 설명은 높은 sample rate에서 CPU 부하를 줄이기 위해
ADC가 Conversion Complete 시 DMA Request를 발생시킬 수 있다고 명시한다.

즉 ADC DMA의 목적은:

```text
ADC가 값을 계산하는 것을 DMA가 대신함
```

이 아니다.

ADC Conversion 자체:

```text
Sample
Hold
SAR
Result generation
```

은 계속 ADC Hardware가 수행한다.

DMA가 대신하는 것은:

```text
CPU가 R[n]을 읽고
SRAM 변수/배열에 저장하는 Bus transfer
```

이다.

정확한 역할:

```text
ADC = Analog → Digital
eDMA = Digital Result의 Bus 이동
```

이다.

---

## 2. 현재 Polling 코드에서 CPU가 담당하는 데이터 이동

현재:

```c
result =
    IP_ADC0->R[0];
```

이 한 줄은 CPU가 수행하는 Peripheral Read이다.

Hardware 관점:

```text
ADC R[0]
   │
   │ CPU Bus Read
   ▼
CPU Register
   │
   ▼
SRAM / local variable
```

DMA 사용 시:

```text
ADC R[0]
   │
   │ eDMA Bus Read
   ▼
eDMA data path
   │
   │ eDMA Bus Write
   ▼
SRAM adc_samples[n]
```

로 바뀐다.

---

## 3. SC2.DMAEN — ADC 쪽 DMA Request 출구

제어·보정 Register 문서에서 본 `ADC_SC2[DMAEN]`이 이 문서의 출발점이다.

```text
DMAEN = 0
→ ADC DMA Request disabled

DMAEN = 1
→ ADC Conversion Complete Event 시 DMA Request assert
```

Reference Manual에서 Conversion Complete Event는:

```text
어떤 SC1n[COCO]가 Assert되는 시점
```

과 연결된다.

따라서:

```text
ADC Conversion
       ↓
Result → Rn
       ↓
COCO = 1
       ↓
DMAEN = 1 ?
       ↓ YES
ADC DMA Request
```

이다.

---

## 4. DMAEN을 켠다고 데이터가 SRAM에 자동 저장되는 것은 아니다

매우 중요한 구분:

```text
SC2.DMAEN = 1
```

은 ADC가 DMA Request를 발생시킬 수 있게 만드는 것뿐이다.

다음이 모두 별도로 필요하다.

```text
ADC DMAEN
  ↓
DMAMUX SOURCE route
  ↓
DMAMUX ENBL
  ↓
eDMA ERQ
  ↓
TCD
  ├─ SADDR
  ├─ DADDR
  ├─ SSIZE / DSIZE
  ├─ SOFF / DOFF
  ├─ NBYTES
  ├─ CITER / BITER
  └─ CSR
```

즉:

```text
ADC.DMAEN
= Request 생성 허용

DMAMUX
= Request routing

eDMA
= 실제 data movement
```

이다.

---

## 5. ADC DMA Request와 DMAMUX의 관계

S32K144 DMAMUX는 Peripheral DMA Request source를 16개 eDMA Channel 중 하나로 route한다.

개념:

```text
ADC0 DMA Request ─┐
LPUART Request ───┤
LPSPI Request ────┼→ DMAMUX → eDMA Channel n
...               │
```

DMAMUX의 `SOURCE`는:

```text
"ADC Result Register의 주소"
```

가 아니다.

정확하게는:

```text
"ADC0 DMA Request를 나타내는 Request Slot 번호"
```

이다.

다시 구분:

```text
TCD.SADDR
= 실제 data source address

DMAMUX.SOURCE
= DMA request source number
```

---

## 6. DMAMUX CHCFGn

이미 Day 4에서 학습한 Field:

```text
bit 7   ENBL
bit 6   TRIG
bit 5:0 SOURCE
```

ADC Result 이동에서는 기본적으로:

```text
TRIG = 0
```

인 Normal routing부터 이해하는 것이 적절하다.

```text
ADC DMA Request
   ↓
CHCFG[n].SOURCE = ADC0 request slot
   ↓
CHCFG[n].ENBL = 1
   ↓
eDMA Channel n request
```

#### 설정 순서

Reference Manual:

```text
CHCFG.ENBL = 0
        ↓
SOURCE / TRIG 설정
        ↓
CHCFG.ENBL = 1
```

SOURCE/TRIG를 변경하기 전에 해당 DMAMUX channel을 disable해야 한다.

---

## 7. 정확한 ADC0 DMAMUX SOURCE 번호에 대한 현재 문서 범위

현재 제공된 S32K144 Reference Manual PDF는 Peripheral DMA Request slot 번호를
본문 표로 포함하지 않고, 별도 첨부 자료:

```text
DMA_Interrupt_mapping.xlsm
```

을 참조한다.

현재 학습 자료 묶음에는 이 첨부 spreadsheet의 실제 slot table이 포함되어 있지 않다.

따라서 이 문서에서는 다음처럼 기록한다.

```text
ADC0 DMAMUX SOURCE = DEVICE DMA MAPPING에서 확인 필요
```

검증되지 않은 숫자를 임의로 기입하지 않는다.

실제 DMA 구현 단계에서는 다음 중 하나의 공식 source에서 확정해야 한다.

```text
1. 해당 MCU Revision의 DMA_Interrupt_mapping.xlsm
2. 현재 Device Header의 DMA request enumeration
3. 사용 중인 SDK/RTD의 공식 request mapping
```

이번 문서화에서는 Cookbook/RTD 인터페이스 차이는 다루지 않지만,
**Request slot 자체는 실제 Hardware mapping 값이므로 구현 전 반드시 확정해야 한다.**

---

## 8. ADC Result Register를 TCD Source로 사용

현재 Software:

```c
result = IP_ADC0->R[0];
```

DMA에서는 개념적으로:

```text
TCD.SADDR = &ADC0->R[0]
```

가 된다.

즉 Source가 SRAM 배열에서 Peripheral Register로 바뀐다.

Day 4:

```text
SADDR = &source[0]
```

ADC DMA:

```text
SADDR = &ADC0_R0
```

이다.

---

## 9. 왜 SOFF = 0인가

ADC Sample마다 읽을 Source Register는 계속 같은 `R[0]`이다.

```text
Sample #1 → ADC R[0]
Sample #2 → ADC R[0]
Sample #3 → ADC R[0]
...
```

따라서:

```text
SOFF = 0
```

이 적절하다.

Day 4 배열 복사에서는:

```text
SOFF = +1
```

로 다음 Source element로 이동했다.

ADC Result Register에서는:

```text
같은 Peripheral Register 반복 Read
```

이므로 주소 증가가 필요 없다.

---

## 10. Source size를 어떻게 선택할 것인가

`ADC_Rn`은 32-bit Memory-mapped Result Register다.

12-bit mode에서는 의미 있는 Conversion Result가 하위 bit에 들어 있지만,
Register 자체의 bus/register width는 32-bit이다.

학습용 DMA 설계에서는 가장 단순하고 안전하게:

```text
SSIZE = 32-bit
DSIZE = 32-bit
NBYTES = 4
```

로 두고:

```c
uint32_t adc_samples[8];
```

에 저장하는 구조를 권장한다.

이렇게 하면:

```text
ADC R[0] 32-bit Read
       ↓
uint32_t buffer element
```

로 access width가 일치한다.

#### 16-bit buffer를 바로 쓰고 싶다면?

Conversion result는 12-bit이므로 저장 공간만 보면 `uint16_t`로 충분하다.

하지만 Peripheral Register에 대한 partial-width DMA access가 해당 device/bus에서
허용되는지, 그리고 실제 header/register access semantics가 어떻게 정의되는지 별도 확인이 필요하다.

따라서 첫 ADC DMA 학습에서는:

```text
32-bit Rn
→ uint32_t buffer
```

를 기준으로 설명한다.

---

## 11. Destination은 SRAM 배열

예:

```c
volatile uint32_t adc_samples[8];
```

TCD:

```text
DADDR = &adc_samples[0]
DOFF  = +4
DSIZE = 32-bit
```

각 ADC conversion complete마다:

```text
Request #1
R[0] → adc_samples[0]

Request #2
R[0] → adc_samples[1]

Request #3
R[0] → adc_samples[2]

...

Request #8
R[0] → adc_samples[7]
```

이다.

---

## 12. 8-sample buffer의 TCD 핵심 값

권장 첫 학습 구조:

```text
Source:
SADDR  = &ADC0_R0
SOFF   = 0
SSIZE  = 32-bit
SMOD   = 0
SLAST  = 0

Destination:
DADDR  = &adc_samples[0]
DOFF   = +4
DSIZE  = 32-bit
DMOD   = 0
DLAST  = -32

Transfer:
NBYTES = 4
CITER  = 8
BITER  = 8

Control:
INTMAJOR = 1
DREQ     = 1
ESG      = 0
BWC      = 0
```

이 설정은:

```text
ADC sample 8개를 한 buffer에 모으고
Major 완료 후 DMA를 멈춘 뒤
CPU에게 1회 Interrupt
```

하는 구조다.

---

## 13. 왜 NBYTES = 4인가

Minor Loop 한 번은 ADC Result 하나를 옮긴다.

Source/Destination을 32-bit로 잡으면:

```text
한 sample = 4 bytes
```

이다.

따라서:

```text
NBYTES = 4
```

이다.

한 ADC Conversion Complete Event:

```text
ADC DMA Request 1회
       ↓
eDMA Minor Loop 1회
       ↓
4-byte Result 1개 이동
```

이다.

---

## 14. CITER / BITER = 8의 의미

```text
1 DMA Request = ADC Sample 1개
```

이므로 8개를 모으려면:

```text
CITER = 8
BITER = 8
```

이다.

흐름:

```text
Sample #1  → CITER 8→7
Sample #2  → CITER 7→6
...
Sample #7  → CITER 2→1
Sample #8  → CITER 1→0
        ↓
Major Loop Complete
```

이후 eDMA Hardware가 Major 완료 처리를 수행한다.

---

## 15. Destination `DLAST = -32`

Destination 이동량:

```text
DOFF = +4
× 8 samples
= +32 bytes
```

Major 완료 후 Destination Address를 buffer 시작으로 복원하고 싶다면:

```text
DLASTSGA = -32
```

를 사용한다. (`ESG=0`일 때 Destination Last Address Adjustment 의미)

주의:

```text
DLAST=-32
```

가 "8-sample moving average를 자동으로 수행"하는 것은 아니다.

단지 DMA Destination Address를 시작 위치로 복원한다.

---

## 16. Source `SLAST = 0`

Source는:

```text
SADDR = ADC R[0]
SOFF = 0
```

으로 계속 같은 주소를 읽는다.

Major 동안 Source Address 이동량이 0이므로:

```text
SLAST = 0
```

이면 충분하다.

---

## 17. DREQ = 1을 첫 실습에 권장하는 이유

`CSR[DREQ]=1`:

```text
Major Loop 완료
→ 해당 Channel의 Hardware Request Enable(ERQ) 자동 clear
```

즉 sample 8개를 받은 뒤 DMA가 계속 buffer를 덮어쓰지 않게 한다.

학습 흐름:

```text
8 sample 완료
   ↓
DMA Major Complete
   ↓
ERQ off
   ↓
Buffer 안정
   ↓
CPU가 평균/분석
   ↓
다음 block을 위해 DMA 재arm
```

이 구조는 Debug가 쉽다.

---

## 18. DREQ=0이면 무엇이 달라지는가

DREQ=0:

```text
Major 완료 뒤에도 Hardware Request 허용
```

그리고 CITER는 BITER에서 reload된다.

DLAST로 DADDR까지 시작점으로 돌아갔다면:

```text
다음 8 samples가 같은 adc_samples[0..7]을 다시 덮어씀
```

이 가능하다.

장점:

```text
완전 연속 acquisition
```

단점:

```text
CPU가 buffer를 읽는 동안 DMA가 같은 buffer를 덮어쓸 수 있음
```

즉 Race 문제가 생긴다.

이 경우:

```text
Ping-Pong buffer
Scatter-Gather
Modulo + producer/consumer control
```

같은 고급 구조가 필요해진다.

첫 실습에서는 DREQ=1이 더 명확하다.

---

## 19. INTMAJOR = 1

```text
8번째 ADC sample
       ↓
CITER → 0
       ↓
Major Complete
       ↓
DMA INT[channel] = 1
       ↓
NVIC
       ↓
DMA ISR
```

CPU는 ADC sample마다 Interrupt를 받지 않고:

```text
8개 모였을 때 1회
```

만 받을 수 있다.

현재 과제의 Software Moving Average와 잘 맞는다.

---

## 20. ADC Interrupt와 DMA Interrupt를 구분

ADC Interrupt:

```text
매 COCO
→ SC1.AIEN
→ ADC IRQ
```

DMA 구조에서는 ADC AIEN을 사용하지 않아도 된다.

```text
COCO
→ ADC DMA Request
→ DMA transfer
```

후:

```text
8개 Major complete
→ DMA interrupt
```

를 사용할 수 있다.

즉:

```text
ADC IRQ
= ADC event마다 CPU notification 가능

DMA IRQ
= Buffer block이 완성되었을 때 CPU notification 가능
```

이다.

---

## 21. COCO와 DMA Request의 관계

SC2.DMAEN은:

```text
SC1n.COCO가 assert되는 Conversion Complete Event
```

에 ADC DMA Request를 연결한다.

따라서 ADC Register 문서에서 본 기능이 DMA 동작에도 영향을 준다.

### Compare OFF / Average OFF

```text
Conversion 하나 완료
→ COCO
→ DMA Request
```

### Hardware Average 8

```text
개별 Conversion 8회
→ Average Result
→ COCO 1회
→ DMA Request 1회
```

즉 8개 개별 Raw가 DMA buffer에 저장되는 것이 아니라:

```text
Average Result 1개
```

가 이동한다.

### Automatic Compare ON

Compare False:

```text
COCO 안 뜸
→ DMA Request 안 뜸
```

따라서 DMA buffer에 해당 sample 자체가 들어오지 않을 수 있다.

---

## 22. Software 8-sample Moving Average를 하려면 HW Average는 꺼야 한다

이번 추가 과제 목표:

```text
최근 8개의 개별 ADC Raw
→ Software Moving Average
```

이다.

따라서 일반 conversion에서는:

```text
SC3.AVGE = 0
```

를 유지해야 한다.

그래야 ADC Conversion Complete마다:

```text
COCO
→ DMA Request
→ Raw 하나
```

가 buffer에 들어간다.

Calibration 중의 32-sample averaging은 별개다.

---

## 23. ADC Rn DMA Read와 COCO

Reference Manual은:

```text
respective Rn register read
→ respective COCO clear
```

라고 정의한다.

eDMA가 `ADC R[0]`을 Source로 읽는 것도 Peripheral Register에 대한 bus read이다.

따라서 ADC DMA pipeline에서는 **DMA의 Rn read가 Result 소비와 COCO clear에 연결되는 것으로 해석하는 것이 자연스럽다.**

다만 제공된 Reference Manual의 ADC DMA 절에는
"DMA read가 COCO를 clear한다"라는 별도의 문장을 직접 제공하지 않는다.

따라서 문서 정책:

```text
Rn read side effect
+
eDMA peripheral read
→ COCO clear로 연결된다고 해석

실제 구현 시 Register View/Request 지속 여부로 검증
```

한다.

즉 이 부분은 **Register semantics에 근거한 설계 추론**으로 표시한다.

---

## 24. DMAMUX ENBL과 eDMA ERQ는 둘 다 필요하다

```text
ADC DMA Request
   ↓
DMAMUX
```

에서:

```text
CHCFG.ENBL = 0
→ request route 안 됨
```

그리고 route가 되더라도:

```text
eDMA ERQ[n] = 0
→ Hardware request를 Channel이 받지 않음
```

이다.

따라서:

```text
DMAMUX ENBL
+
eDMA ERQ
```

두 Enable을 구분해야 한다.

---

## 25. 초기화 순서

권장 개념 순서:

```text
1. ADC idle 상태 확보

2. eDMA Channel 상태 clear
   - DONE
   - ERR
   - INT

3. TCD 설정
   - R[0] → adc_samples[8]

4. DMAMUX channel disable

5. DMAMUX SOURCE 설정
   - ADC0 DMA request slot

6. DMAMUX TRIG=0
   - Normal mode

7. DMAMUX ENBL=1

8. eDMA ERQ[channel]=1

9. ADC SC2.DMAEN=1

10. ADC conversion trigger 시작
```

실행 중 Request path:

```text
ADC COCO
  ↓
DMA request
  ↓
DMAMUX
  ↓
ERQ-enabled eDMA channel
  ↓
TCD minor loop
```

---

## 26. ADC Trigger와 DMA Trigger를 혼동하지 않는다

매우 중요하다.

#### ADC Hardware Trigger

```text
PDB / LPIT / TRGMUX
      ↓
"ADC conversion을 시작해"
```

#### ADC DMA Request

```text
ADC conversion complete
      ↓
"결과를 DMA로 옮겨"
```

둘은 앞뒤 단계다.

```text
Timer/PDB
   ↓
ADC Trigger
   ↓
ADC Conversion
   ↓
ADC DMA Request
   ↓
eDMA
```

이다.

---

## 27. DMAMUX `TRIG` bit도 또 다른 개념

DMAMUX `CHCFG.TRIG=1`은:

```text
ADC conversion을 trigger
```

하는 bit가 아니다.

DMAMUX periodic trigger mode는:

```text
Peripheral DMA Request
+
Periodic Trigger
→ DMA service timing gating
```

기능이다.

즉 세 종류의 "trigger"를 분리한다.

```text
1. ADC Software/Hardware Trigger
   → ADC conversion 시작

2. ADC DMA Request
   → ADC result transfer 요청

3. DMAMUX Periodic Trigger
   → DMA request가 Channel로 전달되는 시점을 gating
```

현재 ADC result DMA의 기본 구성에서는:

```text
DMAMUX.TRIG = 0
```

Normal mode를 우선 사용한다.

---

## 28. 8-sample DMA — Software Trigger를 그대로 유지하는 경우

첫 DMA 학습을 최소 변경으로 진행할 수도 있다.

```text
CPU
 │ SC1A write
 ▼
ADC conversion
 │
 ▼
COCO / DMA request
 │
 ▼
eDMA → buffer
```

그 뒤 CPU가 다음 Software Trigger를 다시 발생시킨다.

장점:

```text
현재 코드와 차이가 작음
DMA Result transfer만 분리해 학습 가능
```

단점:

```text
CPU가 sample마다 Conversion start에는 여전히 개입
```

즉:

```text
CPU Result Read는 제거
CPU Trigger는 남음
```

이다.

---

## 29. Continuous Conversion + DMA

```text
SC3.ADCO = 1
```

후 Software Trigger 1회:

```text
CPU start
  ↓
ADC conversion
  ↓
DMA
  ↓
다음 ADC conversion
  ↓
DMA
  ↓
...
```

CPU가 sample마다 Trigger할 필요도 줄어든다.

장점:

```text
구조 단순
높은 throughput
```

단점:

```text
Sample interval이 ADC conversion time 자체에 의해 결정
원하는 1 ms / 10 ms 등 외부 sampling period 제어가 어려움
Sensor가 필요 이상으로 빠르게 sampling될 수 있음
```

POT 실습에서는 과도한 sampling이 될 가능성이 높다.

---

## 30. Hardware Periodic Trigger + DMA — 추천 최종 구조

Timing 제어까지 포함한 가장 좋은 확장 형태:

```text
LPIT / PDB
   │ periodic event
   ▼
ADC0
   │ one conversion
   ▼
COCO
   │ DMA request
   ▼
DMAMUX
   ▼
eDMA
   ▼
adc_samples[0..7]
   │
   ▼
Major Complete IRQ
   ▼
CPU
   ├─ moving average
   └─ PWM update
```

장점:

```text
ADC start timing을 Hardware가 관리
Result transfer를 DMA가 관리
CPU는 8-sample block마다 개입
```

이다.

---

## 31. PDB + ADC + DMA 구조

S32K144에서 기본/권장 ADC Hardware Trigger scheme은 PDB이다.

```text
Trigger source
   ↓
PDB0
   ├─ pre-trigger
   └─ trigger
       ↓
ADC0
       ↓
COCO
       ↓
ADC DMA request
       ↓
DMAMUX
       ↓
eDMA
```

PDB0와 ADC0는 pair다.

PDB의 pre-trigger lock은 ADC COCO feedback과 연결된다.

ADC Result가 정상 소비되어 다음 COCO rising edge를 만들 수 있어야 다음 trigger sequence가 정상적으로 반복된다.

---

## 32. LPIT + TRGMUX + ADC + DMA 구조

선택 구조:

```text
LPIT
  ↓
TRGMUX
  ↓
ADC0 hardware trigger
  ↓
ADC conversion
  ↓
DMA request
  ↓
eDMA
```

TRGMUX direct ADC triggering에서는 PDB와 달리 ADC COCO feedback lock 구조를 사용하지 않기 때문에,
Software가 ADC conversion 간 충분한 intermission time을 보장해야 한다.

즉:

```text
LPIT period > ADC total conversion time
```

뿐 아니라 실제 trigger handler / arbitration 여유까지 고려해야 한다.

---

## 33. Trigger 주기를 어떻게 잡아야 하는가

현재 POT→LED는 사람이 움직이는 입력이므로 매우 높은 sampling rate가 필요 없다.

예:

```text
1 ms  = 1 kHz sampling
10 ms = 100 Hz sampling
```

둘 다 사람 손 움직임에는 충분히 빠른 편이다.

학습에서는:

```text
1 ms 또는 10 ms
```

같이 이해하기 쉬운 주기로 잡고:

```text
8 samples
→ 8 ms 또는 80 ms window
```

가 되는 것을 계산하는 것이 좋다.

Moving Average 응답 지연과도 연결된다.

---

## 34. 8-sample DMA buffer와 Moving Average

DMA 완료 ISR:

```text
adc_samples[8] 준비 완료
```

Main 또는 Task:

```c
sum = 0;

for (i = 0; i < 8; i++)
{
    sum += adc_samples[i];
}

filtered = sum / 8;
```

최대 합:

```text
4095 × 8 = 32760
```

16-bit unsigned에도 들어가지만 향후 확장을 고려해:

```c
uint32_t sum;
```

사용이 안전하다.

---

## 35. DMA buffer가 uint32_t여도 ADC 값은 0~4095

각 element:

```text
adc_samples[n] = 32-bit storage
```

지만 12-bit ADC 일반 result라면 의미 있는 값은:

```text
0 ~ 4095
```

이다.

즉:

```text
buffer width = 32 bit
ADC information = 12 bit
```

을 구분한다.

---

## 36. DMA Major 완료 ISR에서 무엇을 해야 하는가

권장 최소 ISR:

```text
DMA ISR
  ├─ DMA interrupt flag clear
  ├─ buffer_ready = 1
  └─ exit
```

가능하면 ISR 안에서:

```text
8-sample sum
division
PWM scaling
```

까지 전부 하지 않는다.

Main:

```text
if(buffer_ready)
{
    buffer_ready = 0;
    average 계산;
    PWM update;
    DMA rearm;
}
```

구조가 학습상 명확하다.

---

## 37. DREQ=1 구조의 rearm

Major 완료 후:

```text
ERQ cleared
```

되므로 다음 block을 받으려면:

```text
DMA DONE clear
필요 시 DADDR 확인/복원
CITER는 BITER reload 상태 확인
ERQ enable
```

등의 rearm 절차가 필요하다.

정확한 rearm command/register 순서는 실제 구현 코드 작성 단계에서 현재 eDMA register 상태와 함께 검증한다.

첫 문서 단계에서는:

```text
DREQ=1
→ 8 samples 후 DMA가 멈춤
→ CPU가 안전하게 buffer 처리 후 rearm
```

개념을 우선한다.

---

## 38. Double Buffer로 확장하는 이유

DREQ=0으로 완전 연속 sample을 받으면서 같은 buffer를 계속 쓰면:

```text
DMA writes buffer
CPU reads same buffer
```

경쟁이 생길 수 있다.

Double Buffer:

```text
Buffer A
Buffer B
```

를 사용하면:

```text
DMA → Buffer A
CPU → Buffer B

다음 block

DMA → Buffer B
CPU → Buffer A
```

로 분리할 수 있다.

구현 방법 후보:

```text
Scatter-Gather
Major Channel Linking
Software DADDR swap
```

현재 범위에서는 개념만 연결하고 실제 구현은 확장 과제로 둔다.

---

## 39. Scatter-Gather를 ADC에 적용하면

Day 4에서 학습한 Scatter-Gather:

```text
같은 DMA Channel
TCD_A Major 완료
→ TCD_B auto load
```

ADC double buffer:

```text
TCD_A
DADDR = bufferA

Major complete
   ↓
TCD_B load

TCD_B
DADDR = bufferB
```

같은 구조로 사용할 수 있다.

CPU가 매 block마다 TCD 전체를 재설정하지 않아도 Ping-Pong acquisition을 만들 수 있다.

---

## 40. Modulo를 ADC buffer에 적용하면

Destination Modulo:

```text
ADC Result
   ↓
buffer[0]
buffer[1]
...
buffer[7]
buffer[0]
...
```

형태의 ring address generation을 만들 수 있다.

그러나 Day 4에서 학습했듯:

```text
Modulo
= address wrap만 수행
```

한다.

```text
buffer가 새 데이터인지
CPU가 읽었는지
overflow인지
```

는 관리하지 않는다.

따라서 moving-average ring buffer를 DMA modulo만으로 만들 경우 producer/consumer synchronization이 추가로 필요하다.

---

## 41. CPU Load 비교

### 현재 Polling

Sample 하나:

```text
CPU trigger
CPU COCO polling
CPU R[0] read
CPU scaling
```

### Software Trigger + DMA

```text
CPU trigger
ADC conversion
DMA R[0]→SRAM
```

CPU result read 제거.

### Hardware Trigger + Interrupt

```text
Hardware trigger
ADC conversion
ADC IRQ
CPU R[0] read
```

Trigger CPU 부담 제거, result read CPU 유지.

### Hardware Trigger + DMA

```text
Hardware trigger
ADC conversion
DMA transfer
```

CPU는 block 완료 때만 개입 가능.

---

## 42. Timing Jitter 비교

### Software Trigger

ADC start 시점:

```text
CPU code flow에 영향
```

### Hardware Trigger

ADC start:

```text
PDB / LPIT timing
```

기반이라 sample scheduling jitter를 줄일 수 있다.

단 DMA data write timing은:

```text
DMA arbitration
Crossbar contention
```

영향을 받을 수 있다.

즉:

```text
ADC sampling instant의 determinism
```

과:

```text
SRAM에 DMA write가 끝나는 정확한 cycle
```

은 별개의 문제다.

---

## 43. DMAMUX Periodic Trigger와 ADC Hardware Trigger 중 어느 것을 쓰는가

ADC sensor sampling에서 일반적으로 더 이해하기 쉬운 구조:

```text
Timer/PDB가 ADC를 주기적으로 Trigger
ADC completion이 DMA Request
DMAMUX는 Normal route
```

즉:

```text
ADC sampling timing
→ ADC trigger network가 담당

ADC result movement
→ ADC DMA request + DMAMUX + eDMA가 담당
```

이다.

DMAMUX periodic trigger는 별도의 DMA request gating 기능이며
이번 기본 ADC acquisition pipeline에 굳이 섞지 않는 것이 좋다.

---

## 44. Compare / Hardware Average와 DMA를 결합할 때의 함정

### Compare ON

Compare False:

```text
COCO 없음
→ DMA request 없음
→ buffer index 증가 안 함
```

따라서 buffer에는 "모든 시간 sample"이 아니라 조건을 통과한 값만 들어갈 수 있다.

### Hardware Average ON

8 Hardware Average:

```text
ADC conversion 8회
→ average result
→ COCO 1회
→ DMA request 1회
```

이 경우 DMA buffer의 element 하나는:

```text
개별 Raw 1개
```

가 아니라:

```text
8개 평균 결과 1개
```

이다.

현재 Software 8-sample moving average 과제와 목적이 다르다.

---

## 45. DMA와 `volatile`

DMA가 SRAM buffer를 수정하는 경우 CPU 관점에서 buffer는 Hardware에 의해 비동기적으로 변경된다.

Bare-metal C 코드에서는 보통:

```c
volatile uint32_t adc_samples[8];
```

처럼 선언하여 Compiler가 Hardware 변경 가능성을 고려하게 하는 방식이 이해하기 쉽다.

하지만 `volatile`은:

```text
DMA/CPU cache coherence 해결
memory ordering 전부 보장
race condition 해결
```

을 의미하지 않는다.

S32K144에서 실제 cache/LMEM 설정과 DMA coherency가 문제되는 확장 시스템에서는 별도 검토가 필요하다.

현재 단순 SRAM buffer 학습에서는:

```text
DMA가 쓴다는 사실을 Compiler/Debugger 관점에서 명확히 함
```

정도로 이해한다.

---

## 46. Debugger에서 확인할 핵심 값

### ADC

```text
SC2.DMAEN
SC1A.COCO
R[0]
```

### DMAMUX

```text
CHCFG[n].SOURCE
CHCFG[n].ENBL
CHCFG[n].TRIG
```

### eDMA

```text
ERQ
HRS
TCD[n].SADDR
TCD[n].DADDR
TCD[n].SOFF
TCD[n].DOFF
TCD[n].NBYTES
TCD[n].CITER
TCD[n].BITER
TCD[n].CSR.DONE
INT
ERR
ES
```

### SRAM

```text
adc_samples[0..7]
buffer_ready
```

---

## 47. 기대되는 CITER 변화

초기:

```text
CITER = 8
```

ADC Sample #1:

```text
R[0] → buffer[0]
CITER 8→7
DADDR +4
```

Sample #2:

```text
R[0] → buffer[1]
CITER 7→6
```

...

Sample #8:

```text
R[0] → buffer[7]
CITER 1→0
```

Major Complete:

```text
DLAST -32
CITER ← BITER
DONE = 1
INTMAJOR이면 DMA Interrupt
DREQ=1이면 ERQ clear
```

---

## 48. Failure Injection — ADC DMA Request가 안 오는 경우

확인 순서:

```text
1. ADC Conversion 자체가 완료되는가?
   - COCO

2. SC2.DMAEN = 1인가?

3. Compare가 DMA request를 막고 있지 않은가?

4. Hardware Average 때문에 COCO 주기가 달라진 것은 아닌가?

5. DMAMUX SOURCE가 ADC0 DMA request로 맞는가?

6. DMAMUX ENBL = 1인가?

7. eDMA ERQ[channel] = 1인가?

8. TCD configuration error가 있는가?

9. ES / ERR에 오류가 있는가?
```

이 순서로 ADC→DMAMUX→eDMA 방향으로 추적한다.

---

## 49. Failure Injection — DMA Request는 있는데 buffer가 안 바뀜

가능한 원인:

```text
SADDR가 ADC Rn 주소가 아님
DADDR 오류
SSIZE/DSIZE/NBYTES 불일치
ERQ disabled
DMA error
Memory protection
alignment 문제
```

Debugger:

```text
HRS
ACTIVE
CITER
ES
ERR
DADDR
```

를 확인한다.

---

## 50. Failure Injection — 첫 값만 들어오고 멈춤

가능한 원인:

```text
ADC가 one-shot인데 다음 trigger가 없음
DREQ가 너무 일찍 hardware request를 disable
COCO가 clear되지 않아 다음 event가 안 만들어짐
Trigger period 문제
DMAMUX route 문제
```

특히:

```text
One-shot ADC
+
Software Trigger 1회
```

이면 DMA가 자동으로 8번 request를 만드는 것이 아니다.

ADC Conversion 자체가 8번 발생해야 한다.

---

## 51. Failure Injection — buffer가 계속 덮어써짐

가능:

```text
DREQ=0
DLAST=-32
ADC continuous / periodic trigger 계속 발생
```

이면 Major가 끝나도 다음 Major가 시작된다.

CPU가 buffer를 처리하기 전에 DMA가 다시 쓰고 있을 수 있다.

처음 학습에서는:

```text
DREQ=1
```

로 8개 뒤 정지시키는 이유다.

---

## 52. Failure Injection — DMA Major Interrupt가 안 옴

확인:

```text
CITER가 실제 0까지 갔는가?
CSR.INTMAJOR=1인가?
DMA INT[channel] 상태는?
NVIC DMA IRQ enable은?
ISR vector는?
```

ADC interrupt와 DMA interrupt를 혼동하지 않는다.

---

## 53. 8-sample moving average와 DMA를 연결한 권장 구조

첫 구현 추천:

```text
[Sampling]
Software 또는 Hardware Trigger
       ↓
ADC raw 1 sample
       ↓
DMA
       ↓
adc_samples[i]

×8
       ↓
DMA Major Complete
       ↓
DREQ=1 → stop
       ↓
DMA ISR
       ↓
buffer_ready=1
       ↓
Main
       ↓
sum(adc_samples[0..7])
       ↓
/8
       ↓
filtered_raw
       ↓
PWM_SetFromADC(filtered_raw)
       ↓
DMA rearm
```

이 구조는:

```text
ADC
DMA
Moving Average
PWM
```

를 명확하게 분리한다.

---

## 54. 추천 구현 단계

한 번에 최종 pipeline을 만들지 않는다.

### Step 1 — Software Trigger + DMA, 1 sample

목표:

```text
SC1A software trigger
→ ADC
→ DMA
→ adc_sample[0]
```

CPU가 R[0]을 직접 읽지 않아도 값이 SRAM에 들어오는지 확인.

### Step 2 — Software Trigger 반복 + DMA 8 samples

CPU가 8번 trigger.

DMA가 buffer indexing 담당.

목표:

```text
Result transfer 자동화
```

만 검증.

### Step 3 — DMA Major Interrupt

8 samples 완료 시 CPU interrupt 1회.

목표:

```text
block completion notification
```

검증.

### Step 4 — Hardware Trigger + DMA

PDB/LPIT으로 ADC start까지 Hardware화.

목표:

```text
sample timing 자동화
```

검증.

### Step 5 — Moving Average + PWM

Buffer 완료 후 평균 계산과 PWM update.

이 순서가 원인 분리에 가장 좋다.

---

## 55. 현재 코드에서 무엇이 사라지는가

DMA 적용 전:

```c
while ((IP_ADC0->SC1[0] &
        ADC_SC1_COCO_MASK) == 0u)
{
}

result = IP_ADC0->R[0];
```

Result transfer DMA화 후에는 일반 data path에서:

```text
CPU COCO polling
CPU R[0] read
```

가 제거될 수 있다.

단 Software Trigger를 유지하는 초기 DMA 실습에서는:

```text
CPU SC1A write
```

는 남는다.

Hardware Trigger까지 적용해야 start에서도 CPU가 빠진다.

---

## 56. 목표 pipeline별 CPU 개입

| 구조 | Start | Complete 확인 | Result 이동 |
|---|---|---|---|
| 현재 | CPU | CPU Polling | CPU |
| SW Trigger + Interrupt | CPU | IRQ | CPU |
| SW Trigger + DMA | CPU | DMA block IRQ 가능 | DMA |
| HW Trigger + Interrupt | HW | IRQ | CPU |
| HW Trigger + DMA | HW | DMA block IRQ 가능 | DMA |

이 표가 Trigger/DMA 학습 전체의 핵심이다.

---

## 57. Source 문서에서 직접 확인되는 사실 / 아직 미확정인 것

### 확인됨

- ADC는 Conversion Complete에서 DMA Request를 낼 수 있다.
- `SC2.DMAEN=1`은 `SC1n.COCO` assert event에 DMA Request를 연결한다.
- DMAMUX는 Peripheral request slot을 16개 eDMA channel에 route한다.
- DMAMUX CHCFG에는 ENBL/TRIG/SOURCE가 있다.
- eDMA ERQ는 Hardware Request enable이다.
- ADC trigger는 PDB 또는 TRGMUX로 구성 가능하다.
- PDB0-ADC0가 pair다.
- ADC Result Register read는 COCO를 clear한다.
- eDMA Peripheral Request 구조에서는 TCD가 실제 data transfer를 수행한다.

### 현재 제공 자료만으로 미확정

- ADC0 DMA Request의 정확한 DMAMUX SOURCE slot number
- 현재 프로젝트에서 사용할 정확한 ADC/eDMA IRQ enumeration name
- ADC Rn에 대한 16-bit partial DMA read의 device-specific 허용 여부

따라서 첫 구현에서는:

```text
32-bit Rn → uint32_t buffer
```

를 권장하고,
slot number는 공식 mapping에서 확정한 뒤 코드에 넣는다.

---

## 58. ADC-DMA 파이프라인 문서 확인 문제

1. ADC DMA가 ADC Conversion 자체를 대신 수행하는가?
2. `SC2.DMAEN=1`만으로 `adc_samples[]`가 채워지는가?
3. DMAMUX SOURCE와 TCD SADDR의 Source는 무엇이 다른가?
4. ADC Result DMA에서 왜 `SADDR=&R[0]`, `SOFF=0`인가?
5. `uint32_t adc_samples[8]` 기준 DOFF는 얼마인가?
6. 같은 조건에서 NBYTES는 얼마인가?
7. 8 samples를 모으려면 CITER/BITER는 얼마인가?
8. `DLAST=-32`는 어떤 의미인가?
9. Source SLAST는 왜 0이어도 되는가?
10. `DREQ=1`은 왜 첫 학습에서 유리한가?
11. `DREQ=0`으로 같은 buffer에 계속 쓰면 어떤 경쟁 문제가 생기는가?
12. `INTMAJOR=1`의 Interrupt는 ADC Interrupt인가 DMA Interrupt인가?
13. ADC AIEN을 끄고도 DMA acquisition이 가능한가?
14. Hardware Average=8이면 DMA request가 개별 conversion 8번 각각 발생하는가?
15. Automatic Compare False면 DMA request가 왜 발생하지 않을 수 있는가?
16. Software moving average를 위해 Hardware Average를 OFF로 두는 이유는?
17. ADC Hardware Trigger와 ADC DMA Request의 차이는?
18. DMAMUX `TRIG` bit는 ADC conversion trigger인가?
19. Software Trigger + DMA에서는 CPU의 어떤 동작이 아직 남아 있는가?
20. Hardware Trigger + DMA에서 CPU는 sample마다 어떤 일을 하지 않아도 되는가?
21. ADC one-shot을 단 한 번 trigger했는데 CITER=8이면 DMA가 자동으로 sample 8개를 만들 수 있는가?
22. 정확한 ADC0 DMAMUX SOURCE 번호를 왜 이 문서에서 임의로 쓰지 않았는가?
23. DADDR가 +4씩 이동하는데 8 samples 후 총 이동량은 얼마인가?
24. DMA Major ISR을 최소화하는 이유는 무엇인가?
25. Double Buffer가 필요한 상황은 언제인가?

---

## 59. Debug 기록 양식

### 59.1 8-sample block

| Event | CITER 예상 | DADDR 예상 | buffer |
|---:|---:|---|---|
| 초기 | 8 | `&buf[0]` | empty |
| sample 1 | 7 | `&buf[1]` | `[raw0,...]` |
| sample 2 | 6 | `&buf[2]` | `[raw0,raw1,...]` |
| ... | ... | ... | ... |
| sample 8 | Major complete | wrap/reload 확인 | 8개 완료 |

### 59.2 Register

| Register/Field | 초기 예상 | 실행 중 | Major 완료 |
|---|---|---|---|
| ADC SC2.DMAEN | 1 | 1 | 1 |
| ADC COCO | event성 | event성 | - |
| DMAMUX ENBL | 1 | 1 | 1 |
| eDMA ERQ | 1 | 1 | DREQ=1이면 0 |
| CITER | 8 | 감소 | reload 상태 확인 |
| DONE | 0 | 0 | 1 |
| INT | 0 | 0 | INTMAJOR면 1 |

---

## 60. 출처 추적

| 내용 | 기준 자료 |
|---|---|
| ADC DMA support | S32K144 RM §35.1.2 |
| DMAEN / COCO event | S32K144 RM §35.4.6 |
| COCO clear by Rn read | S32K144 RM §35.4.1 |
| ADC trigger schemes | S32K144 RM §35.1.5~§35.1.9 |
| PDB0-ADC0 | S32K144 RM chip-specific ADC trigger info |
| PDB pre-trigger / COCO lock | S32K144 RM Ch.37 |
| DMAMUX overview | S32K144 RM Ch.21 |
| DMAMUX CHCFG | S32K144 RM §21.4.1.2 |
| eDMA TCD / peripheral request | S32K144 RM Ch.22 |
| eDMA TCD 기초 | 기존 [eDMA Architecture, TCD and Transfer Flow](../edma/edma-architecture-tcd-and-transfer-flow.md) |
| 현재 ADC/PWM 코드 | [`main.c`](../../../examples/s32k144/adc-pwm-potentiometer-brightness-control/main.c) |

---

## 관련 문서

- [eDMA Architecture, TCD and Transfer Flow](../edma/edma-architecture-tcd-and-transfer-flow.md)
- [DMAMUX and Peripheral DMA Requests](../edma/dmamux-and-peripheral-dma-requests.md)
- [eDMA / DMAMUX Registers](../register-reference/edma-dmamux-registers.md)
- [ADC Control and Calibration Registers](../register-reference/adc-control-calibration-registers.md)
- [ADC/PWM Lab](../../../labs/s32k144/adc-pwm-potentiometer-brightness-control.md)
