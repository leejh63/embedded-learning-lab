---
title: S32K144 eDMA Addressing, Modulo, Scatter-Gather and BWC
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

# S32K144 eDMA Addressing, Modulo, Scatter-Gather and BWC

eDMA가 Source/Destination 주소를 어떻게 생성하고 반복 전송을 구성하는지, 그리고 Modulo, Scatter-Gather, Channel Linking, BWC가 각각 무엇을 자동화하는지 정리한다.

eDMA 전체 구조와 TCD/Minor/Major Loop는 [eDMA Architecture, TCD and Transfer Flow](edma-architecture-tcd-and-transfer-flow.md)를 먼저 참고한다.

> 이 문서는 원본 Day 4 학습 노트의 주소 생성·심화 기능 설명을 분리한 것이다. 최신 Reference Manual 및 현재 RTD Header 직접 대조는 아직 완료하지 않았다.

## 1. SADDR와 DADDR에는 데이터가 아니라 주소가 들어간다

예:

```text
SRAM
주소          데이터
0x20001000    0x10
0x20001001    0x11
0x20001002    0x12
```

TCD의 Source 설정이:

```text
SADDR = 0x20001000
```

이라면 eDMA는 그 값을 실제 데이터 `0x10`으로 해석하는 것이 아니라 **Source Bus Read를 시작할 주소**로 사용한다.

Destination도 같은 원리다.

```text
DADDR
= Destination data가 기록될 address
```

## 2. SOFF와 DOFF

두 Offset은 Software가 값을 설정하지만 실행 중 실제 적용은 eDMA Hardware가 수행한다.

### SOFF

Source Read 뒤 다음 Source address를 계산할 때 사용한다.

```text
next SADDR = current SADDR + SOFF
```

8-bit 연속 배열:

```text
SOFF = +1
```

이면:

```text
0x20001000
→ 0x20001001
→ 0x20001002
→ ...
```

### DOFF

Destination Write 뒤 다음 Destination address를 계산할 때 사용한다.

```text
next DADDR = current DADDR + DOFF
```

Cookbook 형태의 단일 Destination:

```text
DOFF = 0
```

배열 복사:

```text
DOFF = +1
```

이 차이 때문에 같은 Source sequence가:

```text
단일 변수 덮어쓰기
```

또는:

```text
Destination 배열 순차 기록
```

으로 달라진다.

Offset은 signed 값이므로 필요에 따라 0, 양수, 음수 이동을 표현할 수 있다.

## 3. SSIZE/DSIZE와 NBYTES를 구분한다

이 세 값은 비슷해 보이지만 역할이 다르다.

```text
SSIZE
= Source Bus access 한 번의 width

DSIZE
= Destination Bus access 한 번의 width

NBYTES
= Minor Loop 한 번에서 총 몇 byte를 이동할 것인가
```

현재 8-bit 배열 학습에서는 모두 1 byte 수준이라 차이가 눈에 잘 드러나지 않는다.

```text
SSIZE  = 1 byte
DSIZE  = 1 byte
NBYTES = 1 byte
```

하지만 개념적으로 NBYTES가 더 큰 전송에서는 하나의 Minor Loop 안에서 여러 Bus transaction이 필요할 수 있다.

따라서:

```text
Access Width
≠
Minor Loop 총 전송량
```

으로 기억한다.

## 4. 16-bit 배열로 바꾸면 무엇이 달라지는가

예:

```c
uint16_t source16[8];
uint16_t destination16[8];
```

각 element는 2 byte다.

원본 학습 노트 기준 기본 구성:

```text
Source/Destination transfer size = 16-bit
SOFF = 2
DOFF = 2
NBYTES = 2
CITER = 8
BITER = 8
```

전체 데이터 크기는:

```text
2 bytes × 8 = 16 bytes
```

로 8-bit 배열 16개와 같을 수 있지만:

```text
Bus access width
Address offset
Minor Loop 횟수
```

는 달라진다.

## 5. SLAST — Major 완료 후 Source final adjustment

SLAST 값은 Hardware가 자동 계산해 주는 값이 아니다.

예:

```text
SOFF = +1
Minor Loop 16회
```

이면 Source address가 전체 Major Loop 동안 총 +16 byte 진행할 수 있다.

처음 주소로 돌아가려면 Software가 의도에 맞춰:

```text
SLAST = -16
```

을 설정한다.

구분:

```text
SLAST 값 계산/설정
= Software

Major 완료 시 SADDR에 SLAST 적용
= eDMA Hardware
```

### SLAST=0도 정상일 수 있다

SLAST가 반드시 "원복 Register"인 것은 아니다.

```text
SLAST = -16
→ 처음으로 되돌림

SLAST = 0
→ 현재 진행된 주소를 그대로 유지

SLAST = +N
→ Major 완료 뒤 더 앞쪽으로 이동
```

연속된 데이터 블록을 차례로 처리하는 구조라면 `SLAST=0`이 의도일 수 있다.

반대로 실제 Source 배열이 끝났는데 같은 TCD를 다시 실행하면 배열 밖 데이터를 읽을 위험이 있다.

## 6. DLASTSGA — 두 역할을 구분한다

원본 학습 노트에서 `DLASTSGA`는 TCD control 상태에 따라 두 가지 의미로 설명된다.

### Scatter-Gather를 사용하지 않을 때

Destination final adjustment 역할을 한다.

배열 복사에서:

```text
DOFF = +1
16회
→ 총 +16 byte

DLASTSGA = -16
→ Major 완료 뒤 Destination 시작 주소로 조정
```

### Scatter-Gather를 사용할 때

같은 storage가 다음 TCD가 있는 memory location을 가리키는 용도로 사용된다.

이 때문에 `DLASTSGA`를 항상 "Destination 원복값"이라고 외우면 안 된다.

정확한 Field semantic과 조건은 Stage 2 Register Reference에서 최신 RM 기준으로 재검증한다.

## 7. Address Modulo

Modulo는 eDMA Address Generator가 일정한 power-of-two 크기의 주소 영역에서 Wrap하도록 지원하는 기능이다.

예:

```text
0x1000
0x1004
0x1008
0x100C
```

일반 증가라면 다음 주소는:

```text
0x1010
```

이다.

16-byte Circular Region을 사용한다면 개념적으로:

```text
0x1000
0x1004
0x1008
0x100C
0x1000
...
```

처럼 반복할 수 있다.

## 8. Modulo는 완전한 Queue Manager가 아니다

Hardware가 해주는 핵심:

```text
Address Wrap
```

Hardware가 자동으로 관리하지 않는 것:

```text
head
tail
empty/full
overwrite policy
producer/consumer synchronization
```

따라서 Modulo는:

```text
Circular Buffer를 구현하기 위한 Hardware Addressing 지원
```

으로 이해해야 한다.

완전한 원형 큐 자료구조를 eDMA가 대신 관리하는 것이 아니다.

## 9. Power of Two와 MOD 값

원본 학습 노트에서는 개념적으로:

```text
Modulo region size = 2^MOD bytes
```

관계를 사용한다.

예:

```text
MOD = 3 → 8 bytes
MOD = 4 → 16 bytes
MOD = 5 → 32 bytes
MOD = 6 → 64 bytes
```

따라서 `MOD=4`는 4 byte를 의미하는 것이 아니라 16-byte address region을 의미하는 것으로 설명한다.

이 Encoding의 정확한 최신 정의는 Register Reference에서 최신 RM과 대조한다.

## 10. SMOD와 DMOD

두 기능은 Wrap을 적용하는 쪽이 다르다.

```text
SMOD
= Source Address Modulo

DMOD
= Destination Address Modulo
```

### SMOD 예

반복적으로 같은 Source table을 읽는 구조:

```text
wave_table[0]
wave_table[1]
wave_table[2]
wave_table[3]
      ↓
wave_table[0]
```

### DMOD 예

Peripheral에서 들어오는 데이터를 Circular Buffer에 저장하는 구조:

```text
Peripheral
   ↓
eDMA
   ↓
buffer[0]
buffer[1]
...
buffer[7]
buffer[0]
...
```

## 11. Modulo와 Alignment

원본 학습 노트에서는 Modulo region을 사용할 때 Buffer base가 해당 power-of-two boundary와 맞도록 구성하는 것을 중요하게 다룬다.

예를 들어 16-byte 영역이라면:

```text
0x20001000
0x20001010
0x20001020
```

같은 16-byte boundary를 기준으로 생각하기 쉽다.

최신 RM에서 요구되는 정확한 alignment 조건은 Stage 2 재검증 대상이다.

## 12. Modulo와 SLAST/DLAST의 차이

두 기능은 적용 시점이 다르다.

```text
Modulo
= 주소가 진행되는 동안 계속해서 지정 영역 안에서 Wrap

SLAST / Destination final adjustment
= Major Loop가 끝났을 때 한 번 적용
```

따라서 Circular streaming에는 Modulo가 자연스럽고, Major 단위로 주소를 원복하거나 다음 block으로 이동시키려면 final adjustment가 적합할 수 있다.

## 13. Channel Linking과 Scatter-Gather는 다르다

이 둘은 비슷한 "연결" 기능처럼 보이지만 대상이 다르다.

### Channel Linking

```text
Channel A의 특정 완료 조건
      ↓
Channel B START
```

즉 **다른 DMA Channel을 시작**한다.

### Scatter-Gather

```text
Channel 0
TCD_A 실행
   ↓
Major 완료
   ↓
TCD_B를 같은 Channel 0에 Load
```

즉 **같은 Channel의 작업 지시서를 교체**한다.

## 14. Scatter-Gather의 핵심

원본 학습 노트의 핵심 정의:

> 현재 DMA Channel의 Major Loop가 끝난 뒤, SRAM에 미리 만들어 둔 다음 TCD를 eDMA가 읽어 같은 Channel의 TCD를 교체하는 기능.

Scatter-Gather가 없으면 작업 A가 끝난 뒤 전혀 다른 작업 B를 수행하기 위해 CPU가 TCD를 다시 작성해야 할 수 있다.

```text
TCD_A
SADDR = source_A
DADDR = destination_A

A 완료

CPU가 다시 TCD 수정
SADDR = source_B
DADDR = destination_B
...
```

Scatter-Gather에서는 다음 TCD를 SRAM에 미리 준비할 수 있다.

```text
SRAM

TCD_B
├─ SADDR
├─ SOFF
├─ ATTR
├─ NBYTES
├─ SLAST
├─ DADDR
├─ DOFF
├─ CITER
├─ DLASTSGA
├─ CSR
└─ BITER
```

현재 TCD가 다음 TCD의 memory location을 가리키고 Scatter-Gather가 enable된 상태라면 Major 완료 시 eDMA가 다음 TCD를 가져와 같은 Channel의 작업 문맥을 갱신할 수 있다.

## 15. Scatter-Gather에서 TCD를 Load하는 것과 데이터 전송은 구분한다

다음 TCD를 읽어오는 것 자체와 그 TCD에 정의된 실제 Source/Destination 데이터 전송은 같은 사건이 아니다.

개념적으로:

```text
TCD_A Major 완료
→ TCD_B Fetch
→ Channel의 TCD context가 B로 변경
→ 이후 service 조건에 따라 TCD_B의 실제 transfer 실행
```

Peripheral Request가 계속 발생하는 시스템에서는 이 구조를 사용해 CPU가 매번 새로운 TCD를 다시 작성하는 부담을 줄일 수 있다.

## 16. Scatter-Gather Chain

다음 TCD도 또 다른 TCD를 가리키도록 구성하면:

```text
Channel 0

TCD_A
 ↓
TCD_B
 ↓
TCD_C
 ↓
...
```

형태의 연속 Descriptor 처리가 가능하다.

중요한 점은:

```text
Channel 0 → Channel 1 → Channel 2
```

가 아니라:

```text
하나의 Channel
TCD_A → TCD_B → TCD_C
```

라는 것이다.

## 17. Scatter-Gather TCD Alignment

원본 학습 노트는 다음 TCD memory location이 32-byte boundary에 있어야 한다고 설명한다.

이 설명은 TCD 하나가 32 byte인 구조와 연결된다.

예:

```text
0x20002000  O
0x20002020  O
0x20002040  O
```

정확한 최신 alignment/error 조건은 최신 RM에서 재대조한 뒤 Register Reference에 확정한다.

## 18. BWC — Bandwidth Control

BWC는 Scatter-Gather나 Channel Linking이 아니다.

원본 학습 노트에서 BWC는:

```text
eDMA가 Bus Read/Write를 지나치게 연속으로 발생시키지 않도록
의도적인 stall을 넣어 Bus request pressure를 줄이는 기능
```

으로 설명된다.

핵심 Trade-off:

```text
DMA 최대 Throughput 감소
           ↕
다른 Bus Master가 접근할 여유 증가
```

## 19. 왜 BWC가 필요한가

CPU와 eDMA가 모두 Bus Master로 같은 SRAM을 요구한다고 가정한다.

```text
CPU ─────┐
         ├── Crossbar ──→ SRAM
DMA ─────┘
```

동시에 같은 Slave를 사용할 수 없다면 Crossbar Arbitration이 필요하다.

DMA가 매우 연속적으로 Bus transaction을 발생시키면 CPU를 포함한 다른 Master의 접근 latency가 커질 수 있다.

BWC는 eDMA 자체가 transaction 밀도를 제한하는 방향의 throttling 기능으로 이해할 수 있다.

## 20. BWC는 점유율 예약 기능이 아니다

BWC는:

```text
CPU 50%
DMA 50%
```

처럼 정확한 Bus Share를 설정하는 QoS 비율 기능이 아니다.

원본 학습 노트는 BWC Encoding별 stall cycle을 별도로 설명하지만, 그 정확한 값과 예외 조건은 최신 RM 재검증 전까지 Register Reference에서 확정하지 않는다.

## 21. 현재 1-byte Software DMA에서 체감이 작은 이유

현재 Day 4 배열 복사는:

```text
SSIZE = 1 byte
DSIZE = 1 byte
NBYTES = 1 byte
```

수준의 매우 짧은 Minor Loop를 사용한다.

따라서 BWC, Bus contention, Scatter-Gather 같은 심화 기능의 실질적인 효과를 이 실습 하나만으로 충분히 측정하기 어렵다.

이 기능들은 후속 Peripheral DMA 또는 보다 큰 Memory-to-Memory transfer에서 별도 검증하는 것이 적절하다.

## 22. Error 관점

주소 생성 기능을 잘못 설정하면 다음 유형의 문제가 발생할 수 있다.

- Address alignment 불일치
- Transfer size와 Offset 불일치
- NBYTES와 Access Width 불일치
- 잘못된 Scatter-Gather descriptor address
- Buffer 범위를 넘어가는 Source/Destination 접근

어떤 조건이 eDMA Configuration Error로 검출되고 어떤 조건이 실제 Bus Error로 이어지는지는 최신 RM의 Error Status 정의와 함께 Stage 2에서 추적한다.

## 23. 관련 문서

- [eDMA Architecture, TCD and Transfer Flow](edma-architecture-tcd-and-transfer-flow.md)
- [DMAMUX and Peripheral DMA Requests](dmamux-and-peripheral-dma-requests.md)
- [S32K144 Register Reference](../register-reference/README.md)
- [S32K144 eDMA Document Index](../../../references/s32k144-edma-document-index.md)

## 24. 참고 자료

현재 내용은 다음 원본 학습 범위를 구조화한 것이다.

- NXP S32K1xx Series Cookbook, AN5413 Rev.5
- 원본 학습 노트가 인용한 S32K144 Reference Manual Rev.1 Draft H, eDMA/DMAMUX chapters
- 현재 저장소 기준 재검증 대상: S32K1xx MCU Family Reference Manual Rev.14.2
- 현재 프로젝트 RTD Header: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06

구 Draft RM의 정확한 Encoding과 세부 Error 조건은 최신 기준 문서에서 재확인하기 전까지 확정값으로 사용하지 않는다.
