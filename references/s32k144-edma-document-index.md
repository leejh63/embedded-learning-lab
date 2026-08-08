---
title: S32K144 eDMA Document Index
document_type: reference
status: draft
target_mcu:
  - S32K144
last_verified: 2026-08-08
---

# S32K144 eDMA Document Index

S32K144 eDMA, TCD, Address Modulo, Scatter-Gather, BWC, DMAMUX와 Software-triggered Memory-to-Memory 학습에 사용한 자료의 역할과 검증 경계를 관리한다.

공식 PDF 원본은 저장소에 복사하지 않는다.

## 관련 저장소 문서

### Concept

- [eDMA Architecture, TCD and Transfer Flow](../curriculum/s32k144/edma/edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing, Modulo, Scatter-Gather and BWC](../curriculum/s32k144/edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- [DMAMUX and Peripheral DMA Requests](../curriculum/s32k144/edma/dmamux-and-peripheral-dma-requests.md)

### Register Living Reference

- [eDMA / DMAMUX Register Reference](../curriculum/s32k144/register-reference/edma-dmamux-registers.md)
- [S32K144 Register Reference](../curriculum/s32k144/register-reference/README.md)
- [Register Master Index](../curriculum/s32k144/register-reference/register-index.md)
- [Register Reference Open Issues](../curriculum/s32k144/register-reference/open-issues.md)

### Lab / Example

- [eDMA Software-Triggered Memory Copy Lab](../labs/s32k144/edma-software-trigger-memory-copy.md)
- [eDMA Software-Triggered Memory Copy Example](../examples/s32k144/edma-software-trigger-memory-copy/)

## 1. 원본 학습 자료

GitHub 분해의 직접 입력은 다음 자료다.

```text
day04_s32k144_edma_detailed_v2.0.md
```

원본 문서가 명시한 주요 기준:

| 자료 | 식별 정보 | 원본에서 사용한 범위 |
|---|---|---|
| S32K1xx Series Cookbook | AN5413 Rev.5, 2020-12 | §2.4 DMA, Software-triggered DMA 기본 예제 |
| S32K144 Reference Manual | Rev.1 Draft H, 2016-02 | DMAMUX/eDMA 구조, TCD, Register/Field, Error, Linking |
| 현재 프로젝트 RTD Header | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 | `IP_DMA` 계열 symbol 및 Field Macro 사용 맥락 |

원본에는 다음 두 실습이 동작 확인 완료라고 기록되어 있다.

```text
Cookbook "Hello World" → 단일 Destination byte
uint8_t[16] source → destination 배열 복사
```

이 기록은 원본 자료의 Runtime claim으로 보존하며, GitHub 후보본을 다시 실행한 결과와 혼합하지 않는다.

## 2. 현재 저장소 기준과 버전 경계

Register Reference는 Register 구조·Field·Access를 최신 공식 Reference Manual과 실제 사용 중인 RTD Header에서 다시 확인하도록 관리한다.

현재 저장소에 기록된 기준:

| 자료 | 식별 정보 | 역할 |
|---|---|---|
| S32K1xx MCU Family Reference Manual | Rev.14.2, 2026-02-10 | S32K144 Peripheral Register/동작 재검증 |
| S32K1xx Data Sheet | Rev.15, 2026-03-05 | 전기적 한계가 필요한 경우 |
| S32K1xx Series Cookbook | AN5413 Rev.5 | 학습 예제 흐름과 비교 |
| 현재 RTD/CMSIS Header | R21-11 3.0.0 QLP06 프로젝트 | 실제 `IP_*`, typedef, Field Macro 확인 |

따라서 구 Draft RM에서 가져온 상세 Offset/Encoding/Error 조건을 최신 검증 완료 상태로 자동 승격하지 않는다.

관련 추적 Issue:

```text
OPEN-006 — eDMA / DMAMUX current-Revision and RTD verification
```

## 3. 자료 적용 우선순위

```text
S32K144 eDMA/DMAMUX Register와 device behavior
→ 현재 공식 S32K1xx Reference Manual

현재 프로젝트 Register symbol / typedef / macro
→ 실제 설치된 RTD Header

예제 실행 흐름
→ AN5413 Cookbook

Silicon-specific 예외
→ 실제 Mask Set에 해당하는 Errata

Day 4 원본
→ 학습 내용과 이미 수행했다고 기록된 실습 이력
```

구 Draft RM 설명과 최신 공식 문서가 충돌하면 `open-issues.md`에 기록한 뒤 최신 근거로 판정한다.

## 4. 원본에서 Concept로 분리한 범위

### Architecture / TCD / Transfer Flow

- CPU와 eDMA 역할
- Bus Master와 Crossbar 관점
- Channel / TCD
- Minor Loop / Major Loop
- CITER / BITER
- START / ACTIVE / DONE
- Software-trigger 실행 흐름
- Polling / Interrupt / DMA 비교

### Addressing / Modulo / Scatter-Gather / BWC

- SADDR / DADDR
- SOFF / DOFF
- SSIZE / DSIZE / NBYTES
- SLAST / Destination final adjustment
- SMOD / DMOD
- Scatter-Gather
- Channel Linking과 Scatter-Gather 차이
- BWC / Crossbar contention

### DMAMUX / Peripheral Request

- Software Request와 Peripheral Hardware Request
- DMAMUX
- `SADDR Source`와 `DMAMUX SOURCE`
- SOURCE / ENBL / TRIG
- eDMA ERQ와 DMAMUX 분리
- Peripheral Event → DMAMUX → eDMA
- 후속 ADC/UART/SPI/FTM 연결 구조

## 5. Register Living Reference로 분리한 범위

다음 항목은 Day 순서와 독립적으로 추적한다.

```text
eDMA Controller common register
Command register
TCD SADDR ~ BITER
START / ACTIVE / DONE
CITER / BITER
SMOD / DMOD
DLASTSGA / ESG
BWC
ES Error
DMAMUX CHCFG
Raw Value
Glossary
Open Issues
CHANGELOG
```

Tracking origin:

```text
2026-08-08 / Day 4 eDMA source
```

기존 Dictionary 항목과 달리 `baseline-import`로 소급하지 않는다.

## 6. Lab / Example로 분리한 범위

Lab:

- Cookbook 문자열 전송
- 배열 복사
- TCD 설정 비교
- Breakpoint 위치
- CITER 관찰
- Register View / Memory View
- 결과 기록 표
- 변형 실습
- 디버깅 순서

Example:

```text
examples/s32k144/edma-software-trigger-memory-copy/
├── README.md
└── main.c
```

현재 Example은 Software Request를 반복하여 Minor Loop를 진행시키는 구조다.

## 7. 현재 검증 상태

### Source-supplied

```text
Cookbook 문자열 transfer 성공
uint8_t[16] 배열 복사 성공
```

### Pending

```text
Rev.14.2 eDMA/DMAMUX 본문 직접 대조
실제 RTD Header의 DMA/DMAMUX symbol과 typedef/macro
GitHub 후보 코드 compile/run
CITER 중간 관찰
START/ACTIVE/DONE Register View
ES/ERR Register View
Memory View 결과 기록
DMA Interrupt
Peripheral-trigger DMA
Scatter-Gather Target 실행
BWC 실측
Error injection
```

`Detailed` 문서라고 해서 위 항목이 검증 완료되었다는 뜻은 아니다.

## 8. 현재 생성하지 않은 문서

### Results

원본에는 성공 기록이 있지만 결과표의 실제 관찰값, Register 캡처 또는 측정값이 완전한 형태로 제공되지 않았다.

따라서 지금은:

```text
results/s32k144/
```

에 eDMA 결과 문서를 만들지 않는다.

Target 재실행 후 실제 관찰값을 확보하면 별도 결과 문서로 분리한다.

### Debugging

원본에는 디버깅 순서가 있지만 재현 가능한 특정 실패 사례와 Root Cause 기록은 없다.

따라서 지금은:

```text
debugging/s32k144/
```

에 eDMA 디버깅 사례 문서를 만들지 않는다.

실제 오류를 재현하고 원인을 확인했을 때 별도 사례로 추가한다.

## 9. 후속 Peripheral DMA 연결

다음 ADC/UART/SPI/FTM 과제에서 eDMA 기본 개념을 다시 복제하지 않는다.

추가로 확인할 핵심:

```text
Peripheral이 언제 DMA Request를 발생시키는가?
              ↓
Request Source 번호는 무엇인가?
              ↓
DMAMUX SOURCE/ENBL/TRIG는 어떻게 설정하는가?
              ↓
eDMA ERQ는 어떻게 Enable하는가?
              ↓
TCD의 어느 주소가 Peripheral Data Register인가?
              ↓
한 Event에서 NBYTES를 얼마나 이동하는가?
              ↓
몇 Event 후 Major completion이 되는가?
```

새 Peripheral DMA 실습은 기존 Concept와 Register Living Reference를 Related Evidence로 연결하면서 확장한다.
