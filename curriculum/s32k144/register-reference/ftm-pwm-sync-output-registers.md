---
title: S32K144 FTM PWM, Synchronization and Output Registers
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
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-09
---
# FTM PWM / Synchronization / Output Register Reference


이 문서는 FTM의 Write Buffer, Synchronization, Loading Point, Complementary PWM, Deadtime, Output Mask, Software Output Control과 Trigger 경로를 정리한다. Day 5 기본 PWM은 이 Register 대부분을 적극 사용하지 않으므로 설명 Coverage와 Runtime Verification을 분리한다.

현재 검증 경계:

```text
Basic FTM0_CH1 PWM functional run = confirmed through the related lab/example
Advanced synchronization/deadtime/fault-output behavior = not runtime-tested
Rev.14.2 direct field-level comparison = pending
```

관련 문서:

- [FTM Core Registers](ftm-core-registers.md)
- [FTM Fault / Filter / Configuration Registers](ftm-fault-filter-config-registers.md)
- [FTM Counter, Channel and PWM](../ftm/ftm-counter-channel-and-pwm.md)
- [FTM PWM Button Brightness Control Lab](../../../labs/s32k144/ftm-pwm-button-brightness-control.md)
- [Register Reference Open Issues](open-issues.md) — `OPEN-007`
- [FTM Document Index](../../../references/s32k144-ftm-document-index.md)

> 이 문서의 상세 Field 설명은 제공된 학습 자료의 역사적 RM 분석을 포함한다. 최신 Rev.14.2와 실제 RTD Header를 직접 대조하기 전에는 Advanced 기능을 검증 완료로 표시하지 않는다.

## 핵심 질문

Core Register Reference에서는 다음을 봤다.

```text
SC / CNT / MOD / CnSC / CnV / CNTIN
```

즉:

```text
Clock
→ Counter
→ Compare
→ PWM
```

이 문서에서는 다음 질문을 해결한다.

1. `CnV=500`을 실행 중에 750으로 바꾸면 왜 그 순간 바로 파형이 찢어지지 않는가?
2. Write Buffer는 무엇인가?
3. `FTMEN=0`과 `FTMEN=1`은 단순히 Buffer ON/OFF인가?
4. `SWSYNC`는 무엇을 하는가?
5. Software Trigger와 Hardware Trigger의 차이는?
6. Loading Point는 왜 필요한가?
7. `CNTMIN`, `CNTMAX`, `LDOK`, `CHnSEL`, `HCSEL`의 관계는?
8. Half-cycle Reload는 무엇인가?
9. 여러 PWM Channel 값을 동시에 바꿔야 하는 이유는?
10. Complementary PWM은 무엇인가?
11. Deadtime은 왜 필요한가?
12. Output Mask, SWOCTRL, INVCTRL, POL은 서로 어떻게 다른가?
13. 최종 Channel Output은 어떤 순서로 가공되는가?

---

## 1. PWM/Synchronization Reference Register 목록

| Offset | Register | 역할 | Reset |
|---:|---|---|---:|
| `0x58` | `FTM_SYNC` | PWM Synchronization Trigger / Loading Point | `0x00000000` |
| `0x5C` | `FTM_OUTINIT` | Channel Output 초기화 값 | `0x00000000` |
| `0x60` | `FTM_OUTMASK` | Channel Output Mask | `0x00000000` |
| `0x64` | `FTM_COMBINE` | Channel Pair 기능 조합 | `0x00000000` |
| `0x68` | `FTM_DEADTIME` | Deadtime Prescaler / Value | `0x00000000` |
| `0x6C` | `FTM_EXTTRIG` | Channel / Initialization Trigger | `0x00000000` |
| `0x70` | `FTM_POL` | Channel Output Polarity | `0x00000000` |
| `0x8C` | `FTM_SYNCONF` | Enhanced Synchronization 세부 설정 | `0x00000000` |
| `0x90` | `FTM_INVCTRL` | Channel Pair Output Swap/Inverting | `0x00000000` |
| `0x94` | `FTM_SWOCTRL` | Software Forced Output | `0x00000000` |
| `0x98` | `FTM_PWMLOAD` | Half/Full Cycle Reload / Local/Global Load | `0x00000000` |
| `0x9C` | `FTM_HCR` | Half Cycle Match Value | `0x00000000` |

---

## 2. 먼저 알아야 할 핵심 — Write Buffer

FTM의 PWM 관련 Register 중 일부는 CPU Write 값을 곧바로 현재 Hardware Logic에 적용하지 않고 **Write Buffer**에 먼저 저장할 수 있다.

대표:

```text
MOD
HCR
CNTIN
CnV
OUTMASK
INVCTRL
SWOCTRL
```

개념:

```text
CPU Write
   ↓
Write Buffer
   ↓
정해진 Update 조건
   ↓
Active Register
   ↓
실제 PWM Logic
```

왜 이런 구조가 필요한가?

예를 들어 PWM Channel 3개를 동시에 변경한다고 하자.

현재:

```text
CH0 Duty = 20%
CH1 Duty = 40%
CH2 Duty = 60%
```

새 값:

```text
CH0 → 30%
CH1 → 50%
CH2 → 70%
```

CPU는 Register를 동시에 Write할 수 없다.

```text
C0V Write
  ↓ 몇 CPU Cycle
C1V Write
  ↓
C2V Write
```

즉 즉시 적용한다면 잠깐 동안:

```text
CH0 = New
CH1 = Old
CH2 = Old
```

같은 중간 상태가 발생할 수 있다.

PWM 특히 Motor Control에서는 이 짧은 불일치도 문제가 될 수 있다.

그래서:

```text
C0V Buffer ← New
C1V Buffer ← New
C2V Buffer ← New
            ↓
      안전한 시점
            ↓
     동시에 Active Update
```

하는 구조가 필요하다.

---

## 3. `FTMEN=0`은 Buffer Disable이 아니다

Core Register Reference에서 본:

```text
MODE.FTMEN = 0
```

은:

```text
FTM Module OFF
```

가 아니다.

RM 정의:

```text
0 → TPM-compatible free-running / synchronization behavior
1 → FTM enhanced free-running / synchronization behavior
```

중요:

> `FTMEN=1`이 곧 "Double Buffer ON"이라는 뜻은 아니다.

FTM은 여러 Register에 Write Buffer를 갖고 있으며,
`FTMEN`, `SYNCMODE`, `CNTINC`, `LDOK`, Loading Point 등에 따라 **언제 Active Register가 Buffer 값으로 갱신되는지**가 달라진다.

---

## 4. Counter가 멈춰 있을 때는 가장 단순하다

RM의 Register Update 규칙에서 공통적으로 중요한 조건:

```text
CLKS = 00
```

즉 Counter가 Disable된 상태라면:

```text
MOD
CNTIN
CnV
HCR
```

등을 Write했을 때 복잡한 PWM Synchronization을 거치지 않고 초기화하기 쉽다.

그래서 Day 5 초기화는:

```text
Counter Stop
→ MOD/CnV/CNTIN 설정
→ Channel 설정
→ 마지막에 CLKS non-zero
```

로 진행한다.

이 방식은 기초 실습에서 가장 안전하고 이해하기 쉽다.

---

## 5. 실행 중 값 변경 — 왜 Synchronization이 필요한가?

Counter가 이미 동작 중이라고 하자.

```text
CNT:
0 → ... → 200 → ... → 999 → 0
```

현재:

```text
CnV = 250
```

CPU가 `CnV=750`을 Write한다.

만약 즉시 Active Compare 값이 바뀐다면 현재 Period의 중간에서 Compare 기준이 이동해 예상하기 어려운 Pulse가 생길 수 있다.

따라서 Hardware는 설정에 따라:

```text
현재 Period는 기존 값 사용
↓
다음 안전한 Loading Point
↓
새 Buffer 값 반영
```

같은 방식으로 처리한다.

---

## 6. `FTM_SYNC` — Synchronization

Offset:

```text
0x58
```

Reset:

```text
0x00000000
```

역할:

- Software PWM Synchronization Trigger
- Hardware Trigger 0/1/2 Enable
- OUTMASK Synchronization 선택
- Synchronization 시 Counter Reinitialization
- CNTMAX/CNTMIN Loading Point Enable

전체 Field:

```text
31:8 Reserved

7 SWSYNC
6 TRIG2
5 TRIG1
4 TRIG0
3 SYNCHOM
2 REINIT
1 CNTMAX
0 CNTMIN
```

---

## 7. `SWSYNC[7]`

**PWM Synchronization Software Trigger**

```text
0 → Software Trigger not selected
1 Write → Software Trigger Event
```

개념:

```text
CPU
 ↓
SWSYNC = 1
 ↓
Software Synchronization Event
 ↓
SYNCONF 설정에 따라
MOD/CnV/CNTIN/OUTMASK/INVCTRL/SWOCTRL 등을 갱신
```

중요:

`SWSYNC=1` 자체가 모든 Buffer Register를 무조건 갱신한다는 뜻은 아니다.

무엇을 갱신할지는:

```text
SYNCMODE
SWWRBUF
SWOM
SWINVC
SWSOC
SWRSTCNT
...
```

에 따라 달라진다.

---

## 8. `TRIG2[6]`, `TRIG1[5]`, `TRIG0[4]`

Hardware Synchronization Trigger Enable.

각 Bit:

```text
0 → 해당 Hardware Trigger Disabled
1 → 해당 Hardware Trigger Enabled
```

Hardware Trigger Event는 해당 Trigger Input의 Rising Edge에서 발생한다.

개념:

```text
다른 Hardware Event
       ↓
FTM Trigger Input
       ↓
TRIGn Enabled
       ↓
PWM Synchronization Event
```

장점:

CPU Register Write Timing에 의존하지 않고 Hardware끼리 Update 시점을 맞출 수 있다.

---

## 9. Legacy Mode에서 SW + HW Trigger 동시 사용 주의

RM은 `SYNCMODE=0`일 때:

```text
SWSYNC
+
TRIG0/1/2
```

Software Trigger와 Hardware Trigger를 동시에 사용하는 경우 **예측 불가능한 동작 가능성**을 경고한다.

따라서 Legacy Synchronization에서는 Software 또는 Hardware Trigger 중 한 종류를 명확히 선택하는 것이 안전하다.

---

## 10. `SYNCHOM[3]` — Output Mask Synchronization

```text
0 → OUTMASK를 System Clock Rising Edge에서 Buffer 값으로 갱신
1 → OUTMASK를 PWM Synchronization에 의해 갱신
```

`OUTMASK`는 Write Buffer를 갖는다.

따라서:

```text
CPU가 OUTMASK Write
↓
Buffer
↓
SYNCHOM 조건에 따라 Active OUTMASK Update
```

Day 5 단순 PWM에서는 Mask를 사용하지 않으므로 0 유지.

---

## 11. `REINIT[2]`

**FTM Counter Reinitialization By Synchronization**

Legacy Synchronization (`SYNCMODE=0`)에서 Counter를 Synchronization Event로 초기화할지 선택한다.

```text
0 → Counter 정상 계속 Count
1 → Trigger 감지 시 Counter를 Initial Value로 Update
```

즉 Synchronization을 단순 Register Update 용도로 쓸 수도 있고,
Counter Phase까지 다시 맞출 수도 있다.

---

## 12. `CNTMAX[1]`

Maximum Loading Point Enable.

```text
0 → MOD Loading Point Disable
1 → Counter Maximum(MOD) 위치를 Loading Point로 사용
```

---

## 13. `CNTMIN[0]`

Minimum Loading Point Enable.

```text
0 → CNTIN Loading Point Disable
1 → Counter Minimum(CNTIN) 위치를 Loading Point로 사용
```

---

## 14. Loading Point란?

Loading Point는:

> Write Buffer에 저장된 새 값을 Active Register로 옮겨도 PWM 파형이 깨지지 않는 안전한 Counter 위치

이다.

### Up Counting

```text
CNTIN → ... → MOD
               ↓
             CNTIN
```

RM은 Up Counting에서:

```text
MOD → CNTIN
```

Boundary Cycle을 Loading Point로 사용할 수 있도록 한다.

`CNTMIN` 또는 `CNTMAX` 중 하나가 Enable되면 이 Boundary를 Loading Point로 사용할 수 있다.

### Up-Down Counting

```text
CNTIN ↑ ... ↑ MOD ↓ ... ↓ CNTIN
```

두 Boundary:

```text
Up → Down 전환
Down → Up 전환
```

을 `CNTMAX`, `CNTMIN`이 각각 선택한다.

---

## 15. 왜 Loading Point가 "안전한 시점"인가?

예를 들어 PWM 한 Period 중간에 Duty를 바꾸면 현재 Pulse가 비정상적으로 짧아지거나 길어질 수 있다.

하지만 Period 경계에서 바꾸면:

```text
현재 Period → 기존 Duty로 완료
다음 Period → 새 Duty 적용
```

이 가능하다.

```text
Old PWM
████______████______

             ↑ Period Boundary
             New Duty 적용

New PWM
████████__████████__
```

---

## 16. `FTM_OUTINIT`

Offset:

```text
0x5C
```

Reset:

```text
0x00000000
```

Field:

```text
31:8 Reserved

7 CH7OI
6 CH6OI
5 CH5OI
4 CH4OI
3 CH3OI
2 CH2OI
1 CH1OI
0 CH0OI
```

각 Field:

```text
0 → Initialization Value = 0
1 → Initialization Value = 1
```

`MODE.INIT`에 1을 Write하면 Channel Output을 OUTINIT에 정의된 값으로 초기화한다.

---

## 17. `OUTINIT`은 일반 Duty 설정 Register가 아니다

`OUTINIT`은 PWM Compare Duty를 만드는 Register가 아니다.

목적:

```text
특정 초기화 시점에
Channel Output을 어떤 Logic Level에서 시작할 것인가?
```

를 정의한다.

예:

```text
CH1OI=0
MODE.INIT command
→ CH1 Output을 0으로 초기화
```

---

## 18. Initialization과 Channel Pair

RM은 Complementary 또는 Deadtime 사용 시 Channel Pair의 초기화 동작을 별도로 정의한다.

`COMP=0`, `DTEN=0`이면 각 Channel OI 값을 독립적으로 따른다.

그러나 `COMP=1` 또는 `DTEN=1`이면 Channel Pair가 상보 구조로 강제될 수 있다.

또 RM은 **Initialization 기능은 FTM Counter가 Disabled된 상태에서만 사용**하도록 명시한다.

---

## 19. `FTM_OUTMASK`

Offset:

```text
0x60
```

Reset:

```text
0x00000000
```

Field:

```text
31:8 Reserved

7 CH7OM
6 CH6OM
5 CH5OM
4 CH4OM
3 CH3OM
2 CH2OM
1 CH1OM
0 CH0OM
```

각 Field:

```text
0 → Channel Output Unmasked
1 → Channel Output Masked, inactive state로 강제
```

---

## 20. Output Mask의 목적

Channel Logic 자체를 멈추는 기능이 아니다.

```text
Counter
 ↓
PWM Logic
 ↓
Channel Output 계산
 ↓
OUTMASK
 ├─ 0 → 그대로 출력
 └─ 1 → inactive state로 강제
```

즉 내부 Timer/Compare는 계속 동작할 수 있지만 외부 Output은 차단할 수 있다.

RM은 BLDC Electronic Commutation 같은 용도를 예로 든다.

---

## 21. OUTMASK와 Trigger Mode 주의

RM은 Trigger Mode에서 Output Mask Bit를 Set하면 안 된다고 명시한다.

즉:

```text
TRIGMODE
+
OUTMASK
```

조합 사용 시 제약을 확인해야 한다.

---

## 22. OUTMASK는 Write Buffer를 갖는다

CPU가 OUTMASK에 Write하면 바로 Active Mask에 적용되는 것이 아니라 Buffer에 저장한다.

Update 시점:

```text
SYNC.SYNCHOM
SYNCONF.SWOM/HWOM
SYNCMODE
```

등과 연결된다.

---

## 23. `FTM_COMBINE`

Offset:

```text
0x64
```

Reset:

```text
0x00000000
```

FTM Channel을 두 개씩 Pair로 묶어 고급 기능을 설정한다.

Pair:

```text
Pair 0 = CH0 / CH1
Pair 1 = CH2 / CH3
Pair 2 = CH4 / CH5
Pair 3 = CH6 / CH7
```

각 Pair마다 8 Bit.

---

## 24. `COMBINE` 전체 Bit Map

```text
Pair 3 [31:24]
31 MCOMBINE3
30 FAULTEN3
29 SYNCEN3
28 DTEN3
27 DECAP3
26 DECAPEN3
25 COMP3
24 COMBINE3

Pair 2 [23:16]
23 MCOMBINE2
22 FAULTEN2
21 SYNCEN2
20 DTEN2
19 DECAP2
18 DECAPEN2
17 COMP2
16 COMBINE2

Pair 1 [15:8]
15 MCOMBINE1
14 FAULTEN1
13 SYNCEN1
12 DTEN1
11 DECAP1
10 DECAPEN1
 9 COMP1
 8 COMBINE1

Pair 0 [7:0]
 7 MCOMBINE0
 6 FAULTEN0
 5 SYNCEN0
 4 DTEN0
 3 DECAP0
 2 DECAPEN0
 1 COMP0
 0 COMBINE0
```

---

## 25. `MCOMBINEm`

Modified Combine Mode 선택에 사용.

Write Protected.

최종 Channel Mode는 이 Bit 하나만으로 결정되지 않고:

```text
QUADEN
DECAPEN
MCOMBINE
COMBINE
CPWMS
MS/ELS
```

조합으로 결정된다.

따라서 Living Reference에서는:

> `MCOMBINE=1이면 무조건 특정 단일 모드`

처럼 단순화하지 않는다.

Modified Combine PWM에서는 Channel Pair의 두 Compare 값을 이용해 Pulse의 시작/끝을 구성할 수 있다.

RM은 이 Mode에서 `SYNCEN=0`을 요구하며, CnV Synchronization / Half-Full Cycle Reload / Global Load를 사용할 수 없다고 명시한다.

---

## 26. `FAULTENm`

해당 Channel Pair에 Fault Control Enable.

```text
0 → Fault Control Disabled
1 → Fault Control Enabled
```

Write Protected.

실제 Fault 동작은:

```text
MODE.FAULTM
FLTCTRL
FLTPOL
FMS
```

등과 함께 봐야 한다.

Fault/Filter Reference에서 상세 정리.

---

## 27. `SYNCENm`

해당 Pair의:

```text
C(n)V
C(n+1)V
```

PWM Synchronization Enable.

```text
0 → Pair CnV Synchronization Disabled
1 → Pair CnV Synchronization Enabled
```

즉 여러 Pair의 Duty 값을 Update할 때 Synchronization 대상에 포함할지 결정하는 핵심 Bit다.

---

## 28. `DTENm`

Deadtime Insertion Enable.

```text
0 → Deadtime Disabled
1 → Deadtime Enabled
```

Write Protected.

Deadtime 실제 시간은 `FTM_DEADTIME` Register가 결정한다.

---

## 29. `DECAPm`

Dual Edge Capture 동작 Active 제어.

```text
0 → Dual Edge Captures inactive
1 → Dual Edge Captures active
```

`DECAPEN=1`일 때만 의미가 있다.

One-shot Dual Edge Capture에서는 Hardware가 두 번째 Capture 완료 후 DECAP Bit를 자동 Clear할 수 있다.

---

## 30. `DECAPENm`

Dual Edge Capture Mode Enable.

Write Protected.

이 Bit가 Channel Pair를 Dual Edge Capture Mode 구성에 참여시킨다.

최종 Capture Mode는 Channel MS/ELS 등과 함께 설정해야 한다.

---

## 31. `COMPm`

Complementary Mode 관련.

```text
0 → CH(n+1) Output은 CH(n)과 같은 방향
1 → CH(n+1) Output은 CH(n)의 Complement
```

Write Protected.

RM:

```text
QUADEN=0
DECAPEN=0
COMP=1
```

조건에서 Complementary Mode가 선택된다.

Output Compare Mode에서는 Complementary Mode를 사용할 수 없다.

---

## 32. `COMBINEm`

Channel Pair Combine Mode 선택에 사용.

Write Protected.

Combine Mode는 두 Channel의 CnV를 함께 이용해:

```text
Pulse 시작점
Pulse 종료점
```

을 별도로 지정하는 등의 고급 PWM 구성이 가능하다.

최종 Mode는 Channel Mode Table의 다른 Bit 조합과 함께 해석해야 한다.

---

## 33. Day 5의 COMBINE

현재 단순 Independent CH1 PWM:

```text
COMBINE = 0x00000000
```

즉:

- Pair Mode 미사용
- Complementary 미사용
- Deadtime 미사용
- Fault Pair Control 미사용
- Dual Edge Capture 미사용
- Pair Synchronization 미사용

이다.

---

## 34. `FTM_DEADTIME`

Offset:

```text
0x68
```

Reset:

```text
0x00000000
```

전체 Field:

```text
31:20 Reserved
19:16 DTVALEX
15:8  Reserved
7:6   DTPS
5:0   DTVAL
```

---

## 35. `DTVALEX[19:16]`

Extended Deadtime Value.

`DTVAL[5:0]`의 상위 확장 Bit.

```text
{DTVALEX[3:0], DTVAL[5:0]}
```

총 10-bit Deadtime Count 값을 만든다.

최대 Count:

```text
1023
```

Write Protected.

---

## 36. `DTPS[7:6]`

Deadtime Prescaler.

System Clock을 Deadtime Counter용으로 나눈다.

RM Encoding:

| DTPS | System Clock Divide |
|---|---:|
| `0x` | /1 |
| `10` | /4 |
| `11` | /16 |

주의:

`00`과 `01`은 둘 다 /1 계열로 정의된다.

Write Protected.

---

## 37. `DTVAL[5:0]`

Deadtime Value의 하위 6-bit.

`DTVALEX`와 합쳐 Deadtime Counter Count를 정한다.

Deadtime Counter Clock:

```text
System Clock / DTPS Factor
```

Deadtime:

```text
Prescaled Deadtime Clock Period
× {DTVALEX, DTVAL}
```

로 이해한다.

---

## 38. Deadtime이 왜 필요한가?

Complementary Half-Bridge를 생각한다.

이상적인 상보 PWM:

```text
High-side  █████_____█████_____
Low-side   _____█████_____█████
```

두 Switch가 정확히 동시에 바뀌지 않으면 실제 MOSFET의 Turn-off Delay 때문에 순간적으로 둘 다 ON이 될 수 있다.

```text
V+
 |
High MOSFET ON
 |
+----- Load
 |
Low MOSFET ON
 |
GND
```

둘 다 ON이면 V+와 GND가 직접 연결되는 **Shoot-through**가 발생할 수 있다.

Deadtime은:

```text
High OFF
↓
둘 다 OFF 구간
↓
Low ON
```

의 안전 간격을 넣는다.

---

## 39. Deadtime Enable 조건

RM:

```text
DTEN = 1
AND
{DTVALEX, DTVAL} != 0
```

이어야 Deadtime이 실제로 삽입된다.

즉 `DTEN=1`만으로 충분하지 않다.

---

## 40. `FTM_EXTTRIG`

Offset:

```text
0x6C
```

Reset:

```text
0x00000000
```

역할:

- Channel Match 시 Trigger 생성 Enable
- Initialization Trigger Enable
- Trigger 발생 Flag

전체 Bit:

```text
31:10 Reserved

9 CH7TRIG
8 CH6TRIG
7 TRIGF
6 INITTRIGEN
5 CH1TRIG
4 CH0TRIG
3 CH5TRIG
2 CH4TRIG
1 CH3TRIG
0 CH2TRIG
```

주의:

Channel Bit 순서가 숫자 순서대로 연속 배치되지 않았다.

---

## 41. `CHjTRIG`

각 Channel Match:

```text
CNT == CjV
```

에서 External Trigger를 생성할지 결정한다.

```text
0 → Channel Trigger Disabled
1 → Channel Trigger Enabled
```

여러 Channel을 동시에 Enable할 수 있어 하나의 PWM Period 안에 여러 Trigger를 생성할 수 있다.

---

## 42. `TRIGF[7]`

Channel Trigger Flag.

Hardware가 Channel Trigger를 생성하면 Set.

```text
0 → Channel Trigger 없음
1 → Channel Trigger 발생
```

Clear:

```text
1. TRIGF=1인 상태에서 EXTTRIG Read
2. TRIGF에 0 Write
```

Writing 1 has no effect.

즉 TOF/CHF와 유사한 Read→0 Write Clear Sequence다.

---

## 43. `INITTRIGEN[6]`

Initialization Trigger Enable.

```text
0 → Initialization Trigger Disabled
1 → CNT == CNTIN일 때 Initialization Trigger 생성
```

즉 PWM Period 시작점 같은 Counter Initial 위치에서 Hardware Trigger를 외부 모듈로 내보낼 수 있다.

---

## 44. External Trigger의 활용

예:

```text
FTM PWM
   ↓
특정 Duty 위치 Match
   ↓
FTM Trigger
   ↓
TRGMUX / ADC / PDB 등
```

CPU 없이 다른 Peripheral을 정확한 PWM 위치에 맞춰 동작시키는 데 사용할 수 있다.

예를 들어 Motor Control에서는 PWM Noise가 적은 특정 위치에 ADC Sampling Trigger를 배치하는 구조로 확장할 수 있다.

---

## 45. `FTM_POL`

Offset:

```text
0x70
```

Reset:

```text
0x00000000
```

Field:

```text
31:8 Reserved

7 POL7
6 POL6
5 POL5
4 POL4
3 POL3
2 POL2
1 POL1
0 POL0
```

각 Field:

```text
0 → Active High
1 → Active Low
```

Write Protected.

---

## 46. POL의 역할

`CnSC.ELS`가 Channel 기본 동작을 구성한다면 `POL`은 최종 Output Polarity 제어 단계 중 하나다.

RM은 Fault Control이 Channel Output을 Safe State로 강제할 때:

> Safe Value = 해당 POL Bit가 나타내는 Inactive State

라고 설명한다.

즉 POL은 단순히 "LED Active-Low를 맞추는 Bit"로만 보면 부족하다.

Fault Safe Output까지 연결된다.

---

## 47. Day 5의 POL

```text
POL = 0
```

따라서 CH1:

```text
POL1 = 0
→ Active High
```

으로 유지.

현재 Green LED가 Board 자체 Active-Low이므로 FTM Logical Output과 실제 LED ON/OFF는 반대가 된다.

---

## 48. `FTM_SYNCONF`

Offset:

```text
0x8C
```

Reset:

```text
0x00000000
```

역할:

- Legacy / Enhanced PWM Synchronization 선택
- Software Trigger가 어떤 Register Synchronization을 수행할지 선택
- Hardware Trigger가 어떤 Register Synchronization을 수행할지 선택
- SWOCTRL / INVCTRL / CNTIN Update 방식
- Hardware Trigger Bit Clear 방식

전체 Field:

```text
31:21 Reserved

20 HWSOC
19 HWINVC
18 HWOM
17 HWWRBUF
16 HWRSTCNT

15:13 Reserved

12 SWSOC
11 SWINVC
10 SWOM
 9 SWWRBUF
 8 SWRSTCNT

 7 SYNCMODE
 6 Reserved
 5 SWOC
 4 INVC
 3 Reserved
 2 CNTINC
 1 Reserved
 0 HWTRIGMODE
```

---

## 49. Hardware Trigger 계열 Field

### `HWSOC[20]`

```text
0 → HW Trigger가 SWOCTRL Synchronization을 발생시키지 않음
1 → HW Trigger가 SWOCTRL Synchronization을 활성화
```

### `HWINVC[19]`

```text
0 → HW Trigger가 INVCTRL Synchronization 안 함
1 → HW Trigger가 INVCTRL Synchronization 수행
```

### `HWOM[18]`

```text
0 → HW Trigger가 OUTMASK Synchronization 안 함
1 → HW Trigger가 OUTMASK Synchronization 수행
```

### `HWWRBUF[17]`

```text
0 → HW Trigger가 MOD/HCR/CNTIN/CV Synchronization 안 함
1 → HW Trigger가 MOD/HCR/CNTIN/CV Synchronization 수행
```

### `HWRSTCNT[16]`

```text
0 → HW Trigger가 Counter Synchronization 안 함
1 → HW Trigger가 FTM Counter Synchronization 수행
```

---

## 50. Software Trigger 계열 Field

### `SWSOC[12]`

```text
0 → SWSYNC가 SWOCTRL Synchronization 안 함
1 → SWSYNC가 SWOCTRL Synchronization 수행
```

### `SWINVC[11]`

```text
0 → SWSYNC가 INVCTRL Synchronization 안 함
1 → SWSYNC가 INVCTRL Synchronization 수행
```

### `SWOM[10]`

```text
0 → SWSYNC가 OUTMASK Synchronization 안 함
1 → SWSYNC가 OUTMASK Synchronization 수행
```

### `SWWRBUF[9]`

```text
0 → SWSYNC가 MOD/HCR/CNTIN/CV Synchronization 안 함
1 → SWSYNC가 MOD/HCR/CNTIN/CV Synchronization 수행
```

### `SWRSTCNT[8]`

```text
0 → SWSYNC가 Counter Synchronization 안 함
1 → SWSYNC가 Counter Synchronization 수행
```

---

## 51. `SYNCMODE[7]`

PWM Synchronization Mode.

```text
0 → Legacy PWM Synchronization
1 → Enhanced PWM Synchronization
```

이 Field가 `FTMEN=1`과 함께 Advanced Synchronization을 이해하는 핵심이다.

---

## 52. `SWOC[5]`

SWOCTRL Register Update 방식.

```text
0 → SWOCTRL Buffer를 System Clock Rising Edge마다 Active에 반영
1 → PWM Synchronization에 의해 SWOCTRL Update
```

`SYNCMODE=1`과 Software/Hardware Trigger 설정을 통해 정교하게 Update할 수 있다.

---

## 53. `INVC[4]`

INVCTRL Register Update 방식.

```text
0 → System Clock Rising Edge마다 Buffer 반영
1 → PWM Synchronization으로 Update
```

---

## 54. `CNTINC[2]`

CNTIN Register Synchronization.

```text
0 → CNTIN Buffer를 System Clock Rising Edge마다 반영
1 → CNTIN을 PWM Synchronization으로 Update
```

RM Register Update Table에서는:

```text
FTMEN=0
또는
CNTINC=0
```

이면 CNTIN이 다음 System Clock에서 Update되는 단순 경로를 설명한다.

---

## 55. `HWTRIGMODE[0]`

Hardware Trigger Bit 자동 Clear 방식.

```text
0 → Hardware Trigger j 감지 시 FTM이 TRIGj Bit Clear
1 → Hardware Trigger j 감지 시 FTM이 TRIGj Bit를 Clear하지 않음
```

Trigger 재사용 방식/레벨 유지 정책에 영향을 준다.

---

## 56. Legacy vs Enhanced Synchronization

### Legacy (`SYNCMODE=0`)

주로:

```text
MODE.PWMSYNC
SYNC.REINIT
SYNC.SYNCHOM
SYNC.TRIGn/SWSYNC
```

조합에 의해 동작.

제약과 상호작용이 많다.

### Enhanced (`SYNCMODE=1`)

```text
SWWRBUF
HWWRBUF
SWOM/HWOM
SWINVC/HWINVC
SWSOC/HWSOC
SWRSTCNT/HWRSTCNT
```

처럼 **무엇을 Software Trigger로 갱신할지, 무엇을 Hardware Trigger로 갱신할지** 세분화할 수 있다.

---

## 57. Enhanced Synchronization 예시

Goal:

```text
CH0/CH1 Duty Buffer 값 준비
→ Software Trigger 한 번
→ 다음 Loading Point에서 동시에 Update
```

개념 설정:

```text
FTMEN = 1
SYNCMODE = 1

SWWRBUF = 1
SWSYNC Trigger 사용

SYNCEN Pair = 1

CNTMIN/CNTMAX Loading Point 선택
```

실제 정확한 Sequence는 Mode/Reload 설정에 따라 달라지므로 제품 코드에서는 RM Flowchart를 따라야 한다.

중요한 핵심:

> Software가 Register를 여러 번 Write하더라도 실제 PWM Active 값의 반영 시점을 하나로 정렬할 수 있다.

---

## 58. `FTM_INVCTRL`

Offset:

```text
0x90
```

Reset:

```text
0x00000000
```

Field:

```text
31:4 Reserved

3 INV3EN
2 INV2EN
1 INV1EN
0 INV0EN
```

각 Pair:

```text
INV0EN → CH0/CH1
INV1EN → CH2/CH3
INV2EN → CH4/CH5
INV3EN → CH6/CH7
```

Encoding:

```text
0 → Inverting Disabled
1 → Inverting Enabled
```

---

## 59. INVCTRL의 Inverting 의미

RM:

> Channel n Output이 Channel n+1 Output이 되고, Channel n+1 Output이 Channel n Output이 된다.

즉 단순 Logic NOT만 의미하는 것이 아니라 **Pair Output Path를 서로 교환하는 기능**이다.

이 Register는 Write Buffer를 가진다.

Update:

```text
SYNCONF.INVC
+
SWINVC/HWINVC
+
PWM Synchronization
```

과 연결된다.

---

## 60. `FTM_SWOCTRL`

Offset:

```text
0x94
```

Reset:

```text
0x00000000
```

전체 Field:

```text
31:16 Reserved

15 CH7OCV
14 CH6OCV
13 CH5OCV
12 CH4OCV
11 CH3OCV
10 CH2OCV
 9 CH1OCV
 8 CH0OCV

 7 CH7OC
 6 CH6OC
 5 CH5OC
 4 CH4OC
 3 CH3OC
 2 CH2OC
 1 CH1OC
 0 CH0OC
```

---

## 61. `CHnOC`

Software Output Control Enable.

```text
0 → Channel Output은 SWOCTRL의 영향을 받지 않음
1 → Channel Output을 Software Output Control이 강제
```

---

## 62. `CHnOCV`

Software Forced Output Value.

```text
0 → Software Output Control이 0 강제
1 → Software Output Control이 1 강제
```

단 `CHnOC=1`일 때 의미가 있다.

---

## 63. SWOCTRL도 Write Buffer를 갖는다

CPU:

```text
CH1OCV=0
CH1OC=1
```

을 Write했다고 바로 Active Output Path가 바뀌는 것이 아니라 Buffer Update 규칙을 따른다.

```text
SYNCONF.SWOC
SWSOC
HWSOC
SYNCMODE
```

과 연결된다.

---

## 64. Software Output Control 용도

PWM Logic을 완전히 재설정하지 않고 특정 Channel Output을 강제로:

```text
0
또는
1
```

로 만들 수 있다.

예:

- Diagnostic
- 특정 Phase 강제 OFF
- Commutation
- 테스트

하지만 FTM Output Feature Priority를 고려해야 한다.

---

## 65. Complementary Pair에서 SWOCTRL 주의

RM은 Pair Mode에서:

```text
CH(n)OC
CH(n+1)OC
```

를 동일하게 설정할 것을 요구하는 상황을 설명한다.

또 Software Output Control이 Enable된 동안 `COMP`를 변경하지 말아야 한다는 Note가 있다.

---

## 66. `FTM_PWMLOAD`

Offset:

```text
0x98
```

Reset:

```text
0x00000000
```

역할:

- Half / Full Cycle Reload
- Channel Match를 Reload Opportunity로 선택
- LDOK
- Global Load

전체 Field:

```text
31:12 Reserved

11 GLDOK
10 GLEN
 9 LDOK
 8 HCSEL
 7 CH7SEL
 6 CH6SEL
 5 CH5SEL
 4 CH4SEL
 3 CH3SEL
 2 CH2SEL
 1 CH1SEL
 0 CH0SEL
```

---

## 67. `GLDOK[11]`

Global Load OK.

`1` Write 시 한 FTM Clock 폭의 Global Load Output Pulse를 발생시켜
FTM 및 다른 Module의 LDOK를 Set하는 Global Load Mechanism에 사용할 수 있다.

Self-clear.

Read 값은 항상 0.

SoC-specific Global Load 연결에 따라 실제 사용 가능 범위를 확인해야 한다.

---

## 68. `GLEN[10]`

Global Load Enable.

```text
0 → Global Load OK Disabled
1 → Global Load Input Pulse가 LDOK를 Set할 수 있음
```

---

## 69. `LDOK[9]`

Load Enable.

```text
0 → Updated Buffer Values Loading Disabled
1 → MOD/CNTIN/HCR/CV Buffer Loading Enable
```

Half/Full Cycle Reload의 핵심 Gate.

`LDOK=1`만으로 즉시 Update가 아니라,
**Reload Opportunity**에서 Loading이 수행되는 구조로 이해한다.

---

## 70. `HCSEL[8]`

Half Cycle Select.

```text
0 → HCR Match를 Reload Opportunity로 사용하지 않음
1 → CNT == HCR을 Half-cycle Reload Opportunity로 사용
```

---

## 71. `CH7SEL~CH0SEL`

각 Channel Match:

```text
CNT == CnV
```

를 Reload Opportunity로 포함할지 선택한다.

각 Bit:

```text
0 → 해당 Channel Match는 Reload Opportunity 아님
1 → 해당 Channel Match를 Reload Opportunity로 사용
```

---

## 72. Half / Full Cycle Reload

Synchronization Trigger 방식과 별개로 FTM은 PWM Cycle 내부 특정 위치에서 Buffer 값을 Reload할 수 있다.

대표 Reload Opportunity:

```text
Full Cycle Boundary
Half Cycle (HCR)
Selected Channel Match
```

`PWMLOAD`가 어떤 위치를 Reload Opportunity로 인정할지 설정한다.

---

## 73. `FTM_HCR`

Offset:

```text
0x9C
```

Reset:

```text
0x00000000
```

Field:

```text
31:16 Reserved
15:0 HCVAL
```

---

## 74. `HCVAL[15:0]`

Half Cycle Match Value.

Counter가:

```text
CNT == HCR
```

가 되었을 때:

```text
PWMLOAD.HCSEL=1
```

이면 Half-cycle Reload Opportunity가 발생한다.

HCR도 Write Buffer를 가진다.

---

## 75. Half Cycle Reload 예

예:

```text
CNTIN=0
MOD=999
HCR=500
```

Up Counting:

```text
0 -------- 500 -------- 999 → 0
           ↑
       Half-cycle
```

`HCSEL=1`, `LDOK=1` 조건 등에 따라
이 시점을 Buffer Update Opportunity로 사용할 수 있다.

즉 Update를 Period Boundary까지 기다리지 않고 Period 중간의 지정된 안전 위치에서도 수행할 수 있다.

---

## 76. Write Buffer Update 규칙 요약

RM은 Register마다 Update 규칙을 다르게 정의한다.

### Counter Disabled (`CLKS=0`)

```text
MOD/HCR/CNTIN/CnV Write
→ 초기화가 가장 단순
```

### `FTMEN=0`, Counter Running

RM은 MOD/HCR/CnV가 Counter Boundary 조건에 따라 Update되는 TPM-compatible 동작을 정의한다.

예를 들어 Non-CPWM에서 MOD/HCR는 Write 후 Counter가:

```text
MOD → CNTIN
```

으로 넘어갈 때 Update된다.

### `FTMEN=1`

PWM Synchronization 설정에 따라 Update.

### `LDOK=1`

Half/Full Cycle Reload 전략을 사용할 수 있다.

---

## 77. Day 5의 C1V Runtime Update를 다시 해석

현재 검증 코드:

```c
FTM0_C1V_REG = new_c1v;
```

그리고:

```text
FTMEN=0
Counter Running
```

을 유지한다.

따라서 이 Write는 단순 RAM 변수처럼 "그 CPU Cycle에 즉시 Active Compare를 교체한다"고 이해하면 안 된다.

RM의 `CnV register update` 규칙에 따라 TPM-compatible Update Timing을 따른다.

즉 기초 실습에서는 별도 `SWSYNC` 없이 Duty 변경이 가능하지만,
Advanced Multi-channel coherent update에서는 `FTMEN=1 + Synchronization`을 공부해야 한다.

---

## 78. `FTMEN=1`, `SWSYNC`, Loading Point 관계를 한 그림으로

```text
CPU
 │
 ├─ C0V Buffer Write
 ├─ C1V Buffer Write
 ├─ MOD Buffer Write
 │
 ▼
SWSYNC = 1
 │
 ▼
Enhanced Synchronization Logic
 │
 ├─ SWWRBUF?
 ├─ SWRSTCNT?
 ├─ SWOM?
 ├─ SWINVC?
 └─ SWSOC?
 │
 ▼
Selected Loading Point
 │
 ├─ CNTMIN?
 ├─ CNTMAX?
 └─ Other Reload Opportunity?
 │
 ▼
Active Registers Update
 │
 ▼
새 PWM 파형
```

모든 경우가 이 한 경로로만 동작하는 것은 아니지만,
Advanced Synchronization의 큰 구조를 이해하는 데 적합하다.

---

## 79. Output Logic Feature Priority

RM은 Channel Pair Output 생성에서 여러 Feature가 연속적으로 적용되는 Priority를 정의한다.

개념적 순서:

```text
Base Channel Generation
        ↓
Initialization
        ↓
Complementary Mode
        ↓
Inverting
        ↓
Software Output Control
        ↓
Deadtime Insertion
        ↓
Output Mask
        ↓
Fault Control
        ↓
Polarity Control
        ↓
Final Channel Output
```

즉 최종 Physical Output이 이상할 때 CnV만 보면 안 된다.

다음까지 확인해야 한다.

```text
COMBINE / COMP
INVCTRL
SWOCTRL
DEADTIME
OUTMASK
FAULT
POL
MUX
```

---

## 80. Day 5에서는 왜 대부분 0인가?

현재 단순 LED PWM:

```text
OUTINIT = 0
OUTMASK = 0
COMBINE = 0
DEADTIME = 0
EXTTRIG = 0
POL = 0
SYNCONF = 0
INVCTRL = 0
SWOCTRL = 0
PWMLOAD = 0
HCR = 0
```

이다.

이것은 이 Register가 쓸모없다는 뜻이 아니다.

단지:

> 기본 Independent Edge-Aligned PWM은 Advanced Output 기능을 대부분 Reset 상태로 두어도 동작한다.

는 뜻이다.

---

## 81. Debugger에서 PWM/Synchronization Reference Register를 보면

기본 Day 5 검증 코드에서는 기대:

```text
SYNC     ≈ 0x00000000
OUTINIT  ≈ 0x00000000
OUTMASK  ≈ 0x00000000
COMBINE  = 0x00000000
DEADTIME ≈ 0x00000000
EXTTRIG  ≈ 0x00000000
POL      = 0x00000000
SYNCONF  ≈ 0x00000000
INVCTRL  ≈ 0x00000000
SWOCTRL  ≈ 0x00000000
PWMLOAD  ≈ 0x00000000
HCR      ≈ 0x00000000
```

단 Status Bit가 섞인 Register는 실행 상태에 따라 달라질 수 있다.

예: `EXTTRIG.TRIGF`.

---

## 82. Register별 Day 5 연관도

| Register | Day 5 직접 필요 | 이유 |
|---|---|---|
| `SYNC` | 낮음 | FTMEN=0 기본 PWM에서는 SWSYNC 미사용 |
| `OUTINIT` | 낮음 | 초기 Output 강제 미사용 |
| `OUTMASK` | 낮음 | Channel Mask 미사용 |
| `COMBINE` | **중간** | Independent Channel임을 명확히 하기 위해 0 |
| `DEADTIME` | 낮음 | Complementary Power Stage 미사용 |
| `EXTTRIG` | 낮음 | 다른 Peripheral Trigger 미사용 |
| `POL` | **중간** | Output Polarity 확인 |
| `SYNCONF` | 낮음 | Enhanced Sync 미사용 |
| `INVCTRL` | 낮음 | Pair Inverting 미사용 |
| `SWOCTRL` | 낮음 | Software Forced Output 미사용 |
| `PWMLOAD` | 낮음 | Half/Full Reload 미사용 |
| `HCR` | 낮음 | Half-cycle Reload 미사용 |

---

## 83. 잘못 설정했을 때 대표 증상

### OUTMASK CH1=1

```text
CNT 정상
CnV 정상
PWM Logic 정상
하지만 PTD16 Output은 inactive state로 강제
```

### POL1=1

```text
Output Polarity 반전
→ LED 밝기 방향이 예상과 반대가 될 수 있음
```

### COMBINE/COMP 실수

```text
CH0/CH1이 독립 Channel이 아니라 Pair 기능으로 동작
```

### DTEN=1 + Deadtime 값 non-zero

```text
Edge에 Delay 삽입
→ 기대 Duty/Timing과 달라짐
```

### SWOCTRL CH1OC=1

```text
PWM Logic보다 Software Forced Output이 우선
→ LED가 고정될 수 있음
```

### OUTMASK/INVCTRL/SWOCTRL Buffer Update 설정 오류

```text
CPU Write했는데 즉시 반영되지 않거나
예상하지 않은 Trigger에서 반영
```

### SWSYNC/HW Trigger 혼용 오류

Legacy Mode에서 예측 불가능 동작 가능.

---

## 84. Motor Control과 연결되는 이유

LED PWM에서는:

```text
PWM Edge가 조금 달라도 밝기만 약간 달라짐
```

수준일 수 있다.

하지만 Half-Bridge / 3-Phase Motor에서는:

- Complementary PWM
- Deadtime
- 여러 Phase Duty 동시 Update
- Fault Safe State
- ADC Trigger Timing

이 서로 맞물린다.

그래서 FTM의 Advanced Register는 단순 기능 추가가 아니라 **Power Electronics를 안전하게 구동하기 위한 Timing Hardware**라고 보는 것이 맞다.

---

## 85. SWSYNC와 CPU Interrupt는 다른 개념

`SWSYNC`의 Software는:

```text
CPU가 Synchronization Event를 Register Write로 요청
```

한다는 의미다.

Interrupt와는 다른 개념.

```text
Interrupt
→ Hardware Event가 CPU 실행 흐름을 바꿈

SWSYNC
→ CPU가 Hardware Update Timing을 Trigger
```

이다.

---

## 86. Hardware Trigger와 DMA도 다른 개념

Hardware Trigger:

```text
Peripheral Event
→ 다른 Peripheral의 동작/동기화 시점 제어
```

DMA Request:

```text
Peripheral Event
→ eDMA Data Transfer 요청
```

둘 다 CPU 개입을 줄이지만 목적이 다르다.

FTM은:

```text
EXTTRIG
Synchronization Trigger
DMA Request
Interrupt
```

를 각각 다른 목적으로 제공한다.

---

## 87. PWM/Synchronization Reference 핵심 요약

```text
Write Buffer
= 새 Register 값을 잠시 보관
```

```text
Synchronization
= Buffer → Active Register 반영 시점을 맞춤
```

```text
SWSYNC
= CPU가 Synchronization Event를 요청
```

```text
Hardware Trigger
= 다른 Hardware Event가 Synchronization을 요청
```

```text
Loading Point
= PWM Update가 안전한 Counter 위치
```

```text
COMBINE
= 두 Channel을 Pair 기능으로 묶음
```

```text
COMP
= Pair를 Complementary Output으로 사용
```

```text
DEADTIME
= Complementary Switch 동시 ON 방지용 안전 시간
```

```text
OUTMASK
= 내부 PWM은 유지하면서 외부 Channel Output 차단
```

```text
SWOCTRL
= Software가 최종 Output을 0/1로 강제
```

```text
POL
= 최종 Channel Output Polarity
```

```text
PWMLOAD/HCR
= Half/Full Cycle Reload Timing 구성
```

---

## 88. PWM/Synchronization Reference 확인 문제

1. Write Buffer가 필요한 이유를 Multi-channel PWM Update 관점에서 설명하라.
2. `FTMEN=1`이 곧 "Double Buffer Enable"이라고 말하면 왜 부정확한가?
3. `SWSYNC=1`을 Write하면 무조건 모든 PWM Register가 Update되는가?
4. `CNTMIN`, `CNTMAX`가 선택하는 것은 무엇인가?
5. Loading Point가 Period 중간보다 안전한 이유는?
6. `OUTMASK=1`은 FTM Counter를 멈추는가?
7. `COMP=1`의 기본 의미는?
8. Deadtime이 없으면 Half-Bridge에서 어떤 Hardware 위험이 생기는가?
9. `DTPS=10`은 어떤 Clock Division인가?
10. `EXTTRIG.CH1TRIG=1`이면 어떤 사건에서 Trigger가 생성되는가?
11. `POL1=1`은 무엇을 의미하는가?
12. `SYNCMODE=0/1`의 차이는?
13. `SWWRBUF=1`은 Software Trigger가 어떤 Register 그룹을 Synchronize하게 하는가?
14. `INVCTRL`의 Inverting은 단순 Logic NOT과 어떻게 다른가?
15. `SWOCTRL.CH1OC=1`, `CH1OCV=0`이면 어떤 의도인가?
16. `LDOK`의 역할은?
17. `HCSEL=1`과 HCR의 관계는?
18. Day 5 기본 PWM에서 PWM/Synchronization Reference Register 대부분이 0이어도 동작하는 이유는?
19. Final Output Debugging에서 CnV 다음에 확인해야 할 Advanced Register를 나열하라.
20. SWSYNC, Interrupt, DMA Request의 목적 차이를 설명하라.

---

## 89. Source Map

| 내용 | S32K144 RM |
|---|---|
| `FTM_SYNC` | §38.4.11, pp.815~817 |
| `FTM_OUTINIT` | §38.4.12, pp.817~818 |
| `FTM_OUTMASK` | §38.4.13, pp.818~820 |
| `FTM_COMBINE` | §38.4.14, pp.820~824 |
| `FTM_DEADTIME` | §38.4.15, pp.825~826 |
| `FTM_EXTTRIG` | §38.4.16, pp.826~828 |
| `FTM_POL` | §38.4.17, pp.829~830 |
| `FTM_SYNCONF` | §38.4.24, pp.841~843 |
| `FTM_INVCTRL` | §38.4.25, pp.843~844 |
| `FTM_SWOCTRL` | §38.4.26, pp.844~846 |
| `FTM_PWMLOAD` | §38.4.27, pp.847~848 |
| `FTM_HCR` | §38.4.28, pp.848~849 |
| Write Buffer Update | §38.5.12, pp.880~882 |
| PWM Synchronization | §38.5.13, pp.882~898 |
| Half/Full Cycle Reload | §38.5.14, pp.898~900 |
| Inverting | §38.5.15, pp.900~902 |
| Software Output Control | §38.5.16, pp.902~904 |
| Deadtime | §38.5.17, pp.904~907 |
| Output Mask | §38.5.18, p.907 |
| Polarity | §38.5.20, p.911 |
| Initialization | §38.5.21, p.912 |
| Feature Priority | §38.5.22, p.912 |
| External Trigger | §38.5.23, pp.913~914 |
| Global Load | §38.5.31, p.933 |

---

## 90. 현재 문서 제한

기준 Reference Manual은:

```text
Rev.1 Draft H, 02/2016
```

이다.

따라서:

- Register 구조 학습
- Field 의미
- 기능 관계

의 기준으로 사용한다.

최종 제품 코드/RTD Integration 단계에서는:

```text
최신 공식 S32K1xx Reference Manual
Errata
현재 RTD Header/Driver
실제 Part Number
```

와 재대조해야 한다.

---

