---
title: S32K144 DMAMUX and Peripheral DMA Requests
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

# S32K144 DMAMUX and Peripheral DMA Requests

Software-trigger eDMA에서 한 단계 확장하여, ADC/UART/SPI/FTM 같은 Peripheral Event가 어떻게 DMA Channel의 실행 조건으로 연결되는지 정리한다.

현재 Day 4에서 실제로 확인한 범위는 Software-triggered Memory-to-Memory transfer다. Peripheral-trigger DMA는 **후속 학습 연결을 위한 개념 범위**이며 아직 이 문서에서 실제 Peripheral별 Request Source 번호나 동작 결과를 검증하지 않았다.

## 1. 가장 먼저 구분할 두 종류의 Source

`Source`라는 단어가 서로 다른 계층에서 사용된다.

### eDMA SADDR의 Source

```text
어디에서 데이터를 읽을 것인가?
```

즉 데이터 주소다.

### DMAMUX SOURCE의 Source

```text
어느 Peripheral DMA Request Source를
이 DMA Channel에 연결할 것인가?
```

즉 Request routing 선택값이다.

따라서:

```text
DMA Source Address
≠
DMAMUX Request Source
```

다.

## 2. 현재 Software-trigger 방식

현재 Day 4 실습은 CPU가 직접 DMA Request를 만든다.

```text
CPU
 │
 │ Software Request
 ▼
eDMA Channel
 │
 ▼
TCD
 │
 ▼
SRAM → SRAM
```

Peripheral Request를 Routing할 필요가 없기 때문에 이 실행 경로 자체에는 DMAMUX가 필요하지 않다.

이 구조의 학습 목적은 DMAMUX 이전에 eDMA 자체의:

```text
TCD
Minor Loop
Major Loop
Address update
CITER/BITER
START/ACTIVE/DONE
```

을 먼저 이해하는 것이다.

## 3. Peripheral-trigger DMA

Peripheral Event가 DMA 실행 원인이 되면 구조가 달라진다.

```text
Peripheral
    │
    │ DMA Request
    ▼
  DMAMUX
    │
    │ 특정 eDMA Channel로 route
    ▼
eDMA Channel
    │
    ▼
   TCD
    │
    ▼
Data Transfer
```

핵심:

```text
DMAMUX
= Request를 연결

eDMA
= 실제 데이터를 이동
```

DMAMUX가 Source data를 읽어 Destination에 쓰는 것이 아니다.

## 4. Peripheral은 어떤 역할을 하는가

Peripheral DMA에서는 먼저 Peripheral 내부에서 DMA Request를 발생시키는 Event가 있어야 한다.

예를 들어 일반적인 구조는:

```text
ADC conversion complete
UART receive data ready
SPI transmit/receive service condition
Timer/FTM event
```

등이 될 수 있다.

하지만 실제 S32K144에서 어떤 Peripheral Event가 어떤 DMA Request Source 번호에 대응하는지는 최신 Device mapping 자료를 직접 확인해야 한다.

이 문서에서는 번호를 추측하지 않는다.

## 5. DMAMUX Channel Configuration의 개념

원본 학습 노트는 DMAMUX의 Channel configuration을 다음 세 기능으로 구분한다.

```text
SOURCE
TRIG
ENBL
```

### SOURCE

어느 Peripheral DMA Request Source를 해당 DMAMUX Channel에 연결할지 선택한다.

### ENBL

선택한 Request Source를 해당 Channel routing에 실제로 사용할지 enable한다.

### TRIG

Normal request routing과 periodic trigger 계열 기능을 구분하는 제어로 설명된다.

정확한 bit 위치, Encoding, periodic trigger를 지원하는 Channel 범위는 Stage 2에서 최신 RM 기준으로 재검증한다.

## 6. DMAMUX ENBL과 eDMA ERQ는 다르다

두 Enable은 서로 다른 하드웨어 계층에 있다.

```text
DMAMUX ENBL
= Request Source를 Channel input까지 연결할 것인가?

eDMA ERQ
= 해당 Channel이 Hardware Request를 받아들일 것인가?
```

개념 흐름:

```text
Peripheral DMA Request
        ↓
DMAMUX route enabled?
        ↓
eDMA Channel input
        ↓
eDMA Hardware Request enabled?
        ↓
Channel service 가능
```

따라서 DMAMUX만 Enable해도 충분하다고 생각하면 안 된다.

## 7. Software Request와 ERQ

현재 Day 4 Software-trigger는 CPU가 eDMA에 직접 Request를 만든다.

따라서:

```text
Software Request
```

와:

```text
Peripheral Hardware Request Enable
```

은 별개의 경로다.

원본 학습 노트에서는 Software START가 ERQ 없이도 사용할 수 있는 구조로 설명된다.

정확한 현재 Register semantic은 Stage 2에서 재검증한다.

## 8. Peripheral-trigger DMA 초기화의 개념 순서

구체 Register name보다 계층을 이해하는 것이 먼저다.

```text
[CPU/SW]

1. TCD 구성
   ├─ 데이터 주소
   ├─ transfer width
   ├─ offset
   ├─ NBYTES
   └─ iteration

2. DMAMUX routing 비활성 상태에서 Source 선택 준비

3. Peripheral DMA Request Source를 DMAMUX Channel에 연결

4. 필요한 Trigger mode 설정

5. DMAMUX routing enable

6. eDMA Hardware Request 수신 enable

7. Peripheral 내부 DMA Request generation enable
```

정확한 설정 순서는 각 Peripheral의 초기화 제약과 최신 RM을 확인해야 한다.

## 9. 실행 중 Hardware 흐름

설정이 완료된 뒤에는 다음처럼 CPU 개입 없이 Minor Loop가 시작될 수 있다.

```text
[Peripheral/HW]
특정 Event 발생
      ↓
DMA Request assertion
      ↓
[DMAMUX/HW]
Request Source → eDMA Channel
      ↓
[eDMA/HW]
Hardware Request enable 조건 확인
      ↓
Channel Arbitration
      ↓
TCD 실행
      ↓
NBYTES transfer
      ↓
CITER 감소
      ↓
Minor Loop 완료
```

다음 Peripheral Event가 다시 발생하면 다음 Minor Loop가 진행될 수 있다.

## 10. Event와 CITER의 연결

예를 들어 Major Iteration Count가 16이고 각 Peripheral Request가 Minor Loop 하나를 발생시키는 구성이라면:

```text
Event #1  → CITER 16 → 15
Event #2  → CITER 15 → 14
...
Event #16 → Major completion
```

이 구조가 DMA의 중요한 장점이다.

CPU가 매 Event마다 데이터 한 개를 직접 옮기지 않아도 된다.

## 11. Major 완료 뒤 일어날 수 있는 일

Major Loop가 끝나면 구성에 따라 다음 기능들이 연결될 수 있다.

```text
final source adjustment
final destination adjustment
또는 Scatter-Gather
optional completion interrupt
optional channel link
iteration reload
DONE 상태
Hardware Request disable 조건
```

각 항목의 정확한 Register/Field 정의는 Stage 2 Register Reference에서 관리한다.

## 12. DREQ의 위치

원본 학습 노트에서 `DREQ`는 Major Loop 완료 시 Hardware Request enable 상태를 정리하는 기능으로 설명된다.

이 기능은 현재 Software-trigger 실습보다 Peripheral-trigger DMA에서 중요하다.

개념적으로:

```text
Peripheral이 계속 Request를 발생
        ↓
Major Loop 완료
        ↓
DREQ 정책에 따라 Hardware Request 수신 상태 정리
```

정확한 동작 조건은 최신 RM에서 다시 확인한다.

## 13. DMA Completion Interrupt

Peripheral-trigger DMA의 전형적인 활용 구조:

```text
Peripheral Event × N
        ↓
DMA Minor Loop × N
        ↓
Major Loop 완료
        ↓
DMA Interrupt 1회
        ↓
CPU
"Buffer 하나 처리 완료"
```

CPU가 Event마다 Interrupt를 처리하는 것과 비교하면 데이터 이동 부분을 Hardware에 맡길 수 있다.

## 14. INTMAJOR가 Request를 만들어 주는 것은 아니다

완료 Interrupt enable은:

```text
DMA 전송이 끝난 뒤 CPU에 알려주는 기능
```

이다.

그 자체가 다음 Minor Loop의 DMA Request를 자동 생성하는 기능은 아니다.

따라서 현재 Software-trigger 실습에서 완료 Interrupt를 켠다고 해서 16개의 Software Request가 자동으로 발생한다고 생각하면 안 된다.

Request Source는 별도로 존재해야 한다.

## 15. Polling / Interrupt / DMA 비교

### Polling

```text
CPU가 Peripheral flag 반복 확인
→ CPU가 직접 데이터 이동
```

### Peripheral Interrupt

```text
Peripheral Event
→ CPU ISR
→ CPU가 데이터 처리
```

### Peripheral DMA

```text
Peripheral Event
→ DMA Request
→ DMAMUX
→ eDMA
→ Hardware Data Transfer
```

### Peripheral DMA + Major Interrupt

```text
Peripheral Event × N
→ Hardware Data Transfer × N
→ Major 완료
→ CPU Interrupt 1회
```

## 16. Debugging은 계층을 분리해서 한다

Peripheral DMA가 동작하지 않을 때 "DMA가 안 된다" 하나로 묶으면 원인을 찾기 어렵다.

권장 분리:

```text
1. Peripheral Event가 실제 발생하는가?

2. Peripheral DMA Request generation이 enable되어 있는가?

3. 올바른 DMA Request Source를 선택했는가?

4. DMAMUX routing이 enable되어 있는가?

5. eDMA Hardware Request가 enable되어 있는가?

6. Channel TCD가 올바르게 구성되어 있는가?

7. Request는 들어오는데 eDMA Error가 발생하는가?

8. Minor Loop가 실행되고 CITER가 감소하는가?

9. Major 완료 뒤 DONE/Interrupt가 기대대로 동작하는가?
```

이 순서로 보면 Peripheral, DMAMUX, eDMA, CPU Interrupt 문제를 분리할 수 있다.

## 17. 후속 ADC/FTM/UART/SPI DMA 학습 연결

Day 4에서 이미 학습한 eDMA 구조 뒤에 Peripheral별로 다음 질문을 추가하면 된다.

```text
Peripheral이 언제 DMA Request를 발생시키는가?
              ↓
그 Request Source identifier는 무엇인가?
              ↓
DMAMUX에서 어느 Channel로 연결하는가?
              ↓
eDMA Hardware Request는 어떻게 enable하는가?
              ↓
TCD의 SADDR/DADDR 중 어느 쪽이 Peripheral Data Register인가?
              ↓
한 Event에서 NBYTES를 얼마나 옮기는가?
              ↓
몇 Event 후 Major 완료가 되는가?
```

이 구조는 이후 ADC/UART/SPI/FTM DMA 학습을 연결하기 위한 공통 틀로 사용한다.

## 18. 현재 미검증 항목

이 Concept 문서에서는 다음을 확정하지 않는다.

- 실제 S32K144 Peripheral별 DMAMUX Request Source 번호
- `TRIG`가 지원되는 정확한 Channel 범위
- 현재 RTD Header의 정확한 DMAMUX instance symbol
- 현재 RTD Header의 ERQ/DMAMUX Field Macro
- Peripheral별 DMA Request enable Register
- 최신 RM 기준의 정확한 설정 순서와 제한

이 항목들은 실제 해당 Peripheral DMA 실습에서 자료를 확보한 뒤 추가한다.

## 19. 관련 문서

- [eDMA Architecture, TCD and Transfer Flow](edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing, Modulo, Scatter-Gather and BWC](edma-addressing-modulo-scatter-gather-and-bwc.md)
- [S32K144 Register Reference](../register-reference/README.md)
- [S32K144 eDMA Document Index](../../../references/s32k144-edma-document-index.md)

## 20. 참고 자료

- NXP S32K1xx Series Cookbook, AN5413 Rev.5
- 원본 학습 노트가 사용한 S32K144 Reference Manual Rev.1 Draft H, DMAMUX/eDMA chapters
- 현재 저장소 기준 재검증 대상: S32K1xx MCU Family Reference Manual Rev.14.2
- 현재 프로젝트 기준 재검증 대상: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 Header

현재 문서는 Peripheral DMA를 실제 구현했다고 주장하지 않는다. Software-trigger eDMA 학습에서 확보한 개념을 후속 Peripheral-trigger 구조로 연결하는 역할을 한다.
