---
title: S32K144 eDMA Architecture, TCD and Transfer Flow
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
last_verified: 2026-08-08
---

# S32K144 eDMA Architecture, TCD and Transfer Flow

S32K144 eDMA를 단순한 `memcpy()` 대체 기능이 아니라 **CPU와 별도로 Bus transaction을 발생시킬 수 있는 하드웨어 엔진**으로 이해하기 위한 개념 문서다.

이 문서는 eDMA의 전체 실행 구조를 다룬다. 주소 Wrap, Scatter-Gather, BWC의 세부 동작은 [eDMA Addressing, Modulo, Scatter-Gather and BWC](edma-addressing-modulo-scatter-gather-and-bwc.md), Peripheral DMA Request 연결은 [DMAMUX and Peripheral DMA Requests](dmamux-and-peripheral-dma-requests.md)에서 분리해 설명한다.

> 원본 학습 노트에는 Cookbook 기본 문자열 전송과 `uint8_t[16]` 배열 복사가 동작 확인 완료로 기록되어 있다. 이 GitHub 후보본은 해당 기록을 보존하지만, 현재 저장소 기준의 최신 Reference Manual 및 현재 RTD Header 대조와 Target 재검증은 아직 완료하지 않았다.

## 1. 학습 목적

이 문서를 읽은 뒤 다음 질문에 답할 수 있어야 한다.

- CPU와 eDMA는 실제로 무엇이 다른가?
- eDMA Channel과 TCD는 무엇이 다른가?
- 한 번의 DMA Service Request는 무엇을 수행하는가?
- Minor Loop와 Major Loop는 CPU의 `for`문인가?
- `SADDR`, `DADDR`에는 데이터가 들어가는가, 주소가 들어가는가?
- `CITER`는 누가 언제 감소시키는가?
- `BITER`는 왜 실행 중 감소하지 않는가?
- `START`, `ACTIVE`, `DONE`은 각각 어느 상태를 의미하는가?
- Software-trigger와 Peripheral-trigger의 차이는 무엇인가?

## 2. 주체를 먼저 구분한다

eDMA를 이해할 때 가장 중요한 것은 "누가 값을 쓰고, 누가 실제 작업을 수행하는가"를 분리하는 것이다.

| 주체 | 역할 |
|---|---|
| `[CPU/SW]` | TCD와 제어 조건을 설정하고 Software Request를 발생시킴 |
| `[eDMA/HW]` | 실제 Source Read, Destination Write, 주소 갱신, Iteration 관리 수행 |
| `[DMAMUX/HW]` | Peripheral DMA Request를 특정 eDMA Channel로 Routing |
| `[Peripheral/HW]` | ADC, UART, SPI, FTM 등에서 DMA Request의 원인이 되는 Event 생성 |
| `[Crossbar/HW]` | CPU/eDMA 등의 Bus Master와 SRAM/Flash/Peripheral Slave 사이 접근 중재 |
| `[NVIC/HW]` | DMA Interrupt를 CPU Exception 처리 경로로 전달 |

핵심은 다음 한 줄이다.

```text
Software는 전송 규칙을 작성하고 요청한다.
실제 데이터 이동과 실행 중 상태 변화는 eDMA Hardware가 수행한다.
```

## 3. eDMA는 MCU 내부의 별도 Bus Master다

개념 구조:

```text
                     S32K144

 Cortex-M4F CPU                       eDMA
      │                                │
      │                                ├─ Control
      │                                ├─ Channel Arbitration
      │                                ├─ Address Path
      │                                ├─ Data Path
      │                                └─ TCD Local Memory
      │                                          │
      └──────────────┐              ┌────────────┘
                     ▼              ▼
                 Crossbar Switch
                     │
       ┌─────────────┼──────────────┐
       ▼             ▼              ▼
      SRAM          Flash        Peripheral
```

DMA를 사용한다고 CPU가 자동으로 정지하는 것은 아니다. CPU와 eDMA는 서로 다른 작업을 진행할 수 있으며, 같은 SRAM이나 Peripheral 같은 Bus Resource를 동시에 요구하면 Crossbar Arbitration이 필요하다.

따라서 eDMA의 장점은 단순히 "CPU보다 빠르다"가 아니라 다음에 있다.

```text
CPU가 데이터 하나하나를 Load/Store하지 않아도
별도의 Hardware Engine이 반복적인 전송을 수행할 수 있다.
```

## 4. Channel과 TCD

S32K144 eDMA는 여러 Channel을 제공하고, 각 Channel은 자신의 DMA 작업 Context를 가진다.

```text
Channel 0 → TCD0
Channel 1 → TCD1
...
```

구분:

```text
Channel 번호
= 어느 DMA 작업 Context를 사용할 것인가

TCD 내용
= 무엇을 어디에서 어디로 어떻게 옮길 것인가
```

따라서 Channel 번호가 전송 방식 자체를 정의하는 것은 아니다. 같은 형태의 TCD 설정을 다른 Channel에 적용하면 유사한 전송을 구성할 수 있다. Peripheral Request를 사용할 때는 Channel 번호에 맞춰 DMAMUX와 Hardware Request Enable 조건까지 함께 봐야 한다.

## 5. TCD — Transfer Control Descriptor

TCD는 해당 Channel이 수행할 데이터 이동의 작업 지시서다.

원본 학습 자료에서 사용한 주요 구성은 다음과 같다.

```text
Source
├─ SADDR
├─ SOFF
├─ SSIZE
├─ SMOD
└─ SLAST

Minor Loop
└─ NBYTES

Destination
├─ DADDR
├─ DOFF
├─ DSIZE
├─ DMOD
└─ DLASTSGA

Iteration
├─ CITER
└─ BITER

Control / Status
└─ CSR
   ├─ START
   ├─ INTMAJOR
   ├─ INTHALF
   ├─ DREQ
   ├─ ESG
   ├─ MAJORELINK
   ├─ ACTIVE
   ├─ DONE
   ├─ MAJORLINKCH
   └─ BWC
```

각 Register/Field의 정확한 Offset, Access Type, Encoding은 별도 Register Reference에서 관리한다. 이 문서에서는 전송 흐름을 이해하는 데 필요한 역할만 설명한다.

## 6. Minor Loop

Minor Loop는 한 번의 DMA Service Request가 처리하는 데이터 이동 단위다.

현재 8-bit 배열 복사 학습에서는:

```text
NBYTES = 1 byte
```

이므로 한 번의 Request에서 개념적으로:

```text
Source 1 byte Read
      ↓
Destination 1 byte Write
      ↓
Minor Loop 완료
```

가 수행된다.

Minor Loop는 CPU가 실행하는 C 반복문이 아니다. eDMA 내부 하드웨어의 전송 단위다.

## 7. Major Loop

Major Loop는 여러 Minor Loop의 반복 전체다.

예:

```text
BITER = 16
CITER = 16
```

이면 16회의 Minor Loop가 하나의 Major Loop를 구성한다.

```text
Minor #1
Minor #2
...
Minor #16
─────────
Major Loop 1회
```

## 8. CITER와 BITER

두 값의 역할은 다르다.

```text
BITER = Beginning Iteration Count
CITER = Current Iteration Count
```

예:

```text
BITER  CITER
16     16
16     15
16     14
...
16      1
```

### CITER

Minor Loop가 완료될 때마다 `[eDMA/HW]`가 감소시킨다.

```text
Request 수신
→ NBYTES 전송
→ Minor Loop 완료
→ CITER 감소
```

Software가 실행 중 `CITER--`를 수행하는 구조가 아니다.

### BITER

Major Loop의 초기 반복 횟수를 보존하는 기준값이다. Minor Loop마다 감소하지 않는다.

Major Loop가 끝난 뒤 eDMA는 다음 Major Loop를 위한 상태 구성에서 BITER를 CITER reload source로 사용한다.

따라서 Debugger에서 Major 완료 뒤:

```text
DONE = 1
CITER = 16
BITER = 16
```

처럼 다시 보일 수 있으며, 이 자체만으로 오류라고 판단하면 안 된다.

## 9. 현재 Software-trigger 학습 구조

현재 실습은 Peripheral Request가 아니라 CPU가 `SSRT` command를 사용해 DMA Service Request를 발생시키는 구조다.

```text
[CPU/SW]
TCD 초기값 작성
 │
 ▼
[CPU/SW]
SSRT에 Channel 번호 Write
 │
 ▼
[eDMA/HW]
START Request 반영
 │
 ▼
Channel Arbitration
 │
 ▼
TCD 실행
 │
 ├─ Source Read
 ├─ Destination Write
 ├─ Address 갱신
 └─ CITER 감소
```

현재 학습의 중요한 포인트는:

```c
SSRT = 0;
```

에서 `0`이 "아무것도 하지 않는다"가 아니라 **Channel 0을 지정하는 값**이라는 점이다.

`SSRT` 같은 Command Register의 세부 Access Semantic은 Register Reference에서 별도로 관리한다.

## 10. START, ACTIVE, DONE

이 세 상태는 서로 다른 시점을 나타낸다.

### START

Software initiated service request가 존재하는 상태다.

개념:

```text
CPU가 SSRT command
→ 해당 Channel START request
```

Channel이 실제 실행 단계로 들어가면 Hardware가 START 상태를 정리한다.

### ACTIVE

해당 DMA Channel이 현재 실제 실행 중임을 나타내는 Hardware status다.

```text
START request
   ↓
Arbitration
   ↓
ACTIVE = 1
   ↓
Minor Loop transfer
   ↓
ACTIVE = 0
```

짧은 전송은 ACTIVE가 매우 짧게 유지될 수 있어 Debugger Polling으로 관찰하기 어려울 수 있다.

### DONE

Minor Loop 한 번이 아니라 **Major Loop 전체가 완료되었음**을 의미한다.

```text
CITER가 Major 완료 조건에 도달
→ Major completion 처리
→ DONE
```

`DONE`과 CPU Interrupt Request는 같은 개념이 아니다. Interrupt 관련 제어가 꺼져 있어도 Major 완료 상태는 별도로 존재할 수 있다.

## 11. 한 번의 Minor Loop를 세분화한 흐름

원본 학습 노트의 실행 흐름을 Concept 관점으로 정리하면 다음과 같다.

```text
1. [CPU/SW]
   Software Request 발생

2. [eDMA/HW]
   Channel Request 등록

3. [eDMA/HW]
   Channel Arbitration

4. [eDMA/HW]
   해당 Channel TCD 정보 사용

5. [eDMA/HW]
   SADDR 기준 Source Read

6. [eDMA/HW]
   Read Data를 내부 Data Path로 전달

7. [eDMA/HW]
   DADDR 기준 Destination Write

8. [eDMA/HW]
   SOFF/DOFF에 따른 다음 주소 상태 계산

9. [eDMA/HW]
   NBYTES만큼 모두 처리되면 Minor Loop 완료

10. [eDMA/HW]
    현재 Source/Destination address state 갱신

11. [eDMA/HW]
    CITER 감소

12. CITER가 남아 있으면
    다음 Service Request 대기

13. Major 완료 조건이면
    final address adjustment,
    optional interrupt/link/scatter-gather,
    iteration reload,
    DONE 처리
```

final address adjustment와 Scatter-Gather는 별도 Concept 문서에서 설명한다.

## 12. 현재 두 학습 예제의 구조적 차이

### Cookbook 형태

```text
"Hello World"
      ↓
eDMA
      ↓
단일 Destination byte
```

핵심:

```text
Source address는 문자마다 이동
Destination address는 고정
```

따라서 최종적으로 마지막 문자인 `'d'`가 Destination에 남는다.

### 배열 복사 변형

```text
source[16]
    ↓
eDMA
    ↓
destination[16]
```

핵심:

```text
Source address도 이동
Destination address도 이동
```

따라서 각 byte가 순서대로 대응하는 Destination element에 기록된다.

구체적인 `SOFF`, `DOFF`, `SLAST`, `DLASTSGA` 동작은 Addressing 문서에서 설명한다.

## 13. Polling, Interrupt, DMA를 분리해서 본다

### CPU Polling Peripheral

```text
CPU가 Peripheral 상태를 반복 확인
→ 준비되면 CPU가 직접 데이터 이동
```

### Peripheral Interrupt

```text
Peripheral Event
→ CPU ISR
→ CPU가 필요한 데이터 처리
```

### Peripheral + DMA

```text
Peripheral Event
→ DMA Request
→ eDMA
→ Hardware Data Transfer
```

### DMA Completion Interrupt

```text
Peripheral Event × N
→ DMA Minor Loop × N
→ Major 완료
→ DMA Interrupt
→ CPU는 Buffer 완료 시점만 처리
```

현재 Software-trigger 배열 복사는 이 전체 구조 중 eDMA 자체의 동작을 먼저 분리해서 학습하기 위한 단계다.

## 14. Debugger에서 구조를 확인하는 관점

Concept 이해를 위해 다음 변화를 연결해서 본다.

```text
Software Request
→ START
→ ACTIVE
→ Source/Destination address 변화
→ CITER 감소
→ Major 완료
→ DONE
```

배열 복사에서 확인할 핵심은 최종 결과뿐 아니라:

- Source/Destination address가 의도대로 진행했는지
- CITER가 Minor Loop마다 감소했는지
- Major 완료 뒤 DONE이 설정되는지
- Error status가 발생하지 않았는지

이다.

실제 Register 이름과 점검 순서는 후속 Lab 및 Register Reference에서 관리한다.

## 15. 현재 검증 경계

원본 학습 노트에는 다음이 동작 확인 완료로 기록되어 있다.

- Cookbook 기본 문자열 전송
- `uint8_t[16]` 배열 복사

그러나 이 Concept 문서의 `verification.code_tested`는 아직 `false`다.

이유:

```text
원본 자료의 실행 기록
≠
현재 GitHub 반영본을 기준 환경에서 다시 재현한 검증
```

최신 Reference Manual, 현재 RTD Header, Target Debugger 재확인이 완료되면 관련 Lab/Reference의 Verification 상태를 별도로 올린다.

## 16. 관련 문서

- [eDMA Addressing, Modulo, Scatter-Gather and BWC](edma-addressing-modulo-scatter-gather-and-bwc.md)
- [DMAMUX and Peripheral DMA Requests](dmamux-and-peripheral-dma-requests.md)
- [S32K144 Register Reference](../register-reference/README.md)
- [S32K144 eDMA Document Index](../../../references/s32k144-edma-document-index.md)

## 17. 참고 자료

현재 이 문서의 내용 분해는 다음 원본 학습 자료를 기준으로 한다.

- NXP S32K1xx Series Cookbook, AN5413 Rev.5, §2.4 DMA
- 원본 학습 노트에서 사용한 S32K144 Reference Manual Rev.1 Draft H, Chapter 21/22
- 현재 저장소 기준 재검증 대상: S32K1xx MCU Family Reference Manual Rev.14.2
- 현재 프로젝트 기준 재검증 대상: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 Header

구 Draft RM의 세부 Page/Field 정의는 최신 기준 문서에서 재확인하기 전까지 확정 근거로 승격하지 않는다.
