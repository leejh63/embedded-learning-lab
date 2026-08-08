---
title: S32K144 eDMA Document Index
document_type: reference
status: draft
target_mcu:
  - S32K144
last_verified: 2026-08-08
---

# S32K144 eDMA Document Index

S32K144 eDMA, TCD, Address Modulo, Scatter-Gather, BWC, DMAMUX와 Software-triggered Memory-to-Memory 학습에 사용한 자료의 역할과 재검증 범위를 관리한다.

공식 PDF 원본은 저장소에 복사하지 않는다.

## 관련 저장소 문서

- [eDMA Architecture, TCD and Transfer Flow](../curriculum/s32k144/edma/edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing, Modulo, Scatter-Gather and BWC](../curriculum/s32k144/edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- [DMAMUX and Peripheral DMA Requests](../curriculum/s32k144/edma/dmamux-and-peripheral-dma-requests.md)
- [S32K144 Register Reference](../curriculum/s32k144/register-reference/README.md)
- [Register Master Index](../curriculum/s32k144/register-reference/register-index.md)
- [Register Reference Open Issues](../curriculum/s32k144/register-reference/open-issues.md)

후속 Stage에서 eDMA/DMAMUX Register Reference, Software-trigger Lab 및 Example을 추가한 뒤 이 Index에 연결한다. 존재하지 않는 문서 링크는 미리 만들지 않는다.

## 1. 현재 원본 학습 자료

현재 Stage 1 분해는 사용자가 제공한 `day04_s32k144_edma_detailed_v2.0.md`를 직접 기준으로 한다.

원본 문서가 명시한 기준 자료:

| 자료 | 식별 정보 | 원본에서 사용한 범위 |
|---|---|---|
| S32K1xx Series Cookbook | AN5413 Rev.5, 2020-12 | §2.4 DMA, Software-triggered DMA 기본 예제 |
| S32K144 Reference Manual | Rev.1 Draft H, 2016-02 | DMAMUX/eDMA 구조, TCD, Register/Field, Error, Linking |
| 현재 프로젝트 RTD Header | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 | `IP_DMA` 계열 symbol 및 Field Macro 사용 맥락 |

원본 문서에는 다음 두 실습이 동작 확인 완료라고 기록되어 있다.

```text
Cookbook 기본 "Hello World" → 단일 byte 전송
uint8_t[16] source → destination 배열 복사
```

이 기록은 원본 자료의 주장으로 보존한다.

## 2. 현재 저장소의 기준 자료 정책

현재 Register Reference는 Register 구조와 동작을 **최신 공식 Reference Manual**, 현재 코드 Symbol/API를 **실제 사용 중인 RTD Header**에서 다시 확인하도록 규정한다.

현재 저장소에 기록된 재검증 기준:

| 자료 | 저장소에서 기록한 식별 정보 | 역할 |
|---|---|---|
| S32K1xx MCU Family Reference Manual | S32K1XXRM Rev.14.2, 2026-02-10 | S32K144 Peripheral Register/동작 최신 재검증 대상 |
| S32K1xx Data Sheet | Rev.15, 2026-03-05 | 전기적 한계가 필요한 경우 |
| S32K1xx Series Cookbook | AN5413 Rev.5 | 학습 예제 흐름과 비교 기준 |
| 현재 RTD/CMSIS Header | R21-11 3.0.0 QLP06 프로젝트 | 실제 `IP_*`, typedef, Field Macro 확인 대상 |

Stage 1에서는 외부 자료를 새로 검증하지 않고 원본 학습 자료를 구조적으로 분해한다.

따라서 구 Draft RM에서 가져온 상세 정의를 최신 검증 완료 상태로 승격하지 않는다.

## 3. 자료 적용 우선순위

후속 검증에서는 다음 순서를 사용한다.

```text
S32K144 eDMA/DMAMUX Register와 device behavior
→ 현재 공식 S32K1xx Reference Manual

현재 프로젝트 Register symbol / typedef / macro
→ 실제 설치된 RTD Header

예제 실행 흐름
→ AN5413 Cookbook

Silicon-specific 예외
→ 실제 Mask Set에 해당하는 Errata

사용자 제공 Day 4 문서
→ 학습 내용과 이미 수행한 실습 기록
```

구 Draft RM 설명과 최신 공식 문서가 충돌하면 자동으로 구 설명을 유지하지 않는다. 충돌을 Register Reference `open-issues.md`에 기록한 뒤 최신 근거로 판정한다.

## 4. 원본 문서에서 Concept로 이관한 내용

Stage 1에서는 원본 80개 본문 절을 다음 세 Concept 책임으로 나눴다.

### eDMA Architecture, TCD and Transfer Flow

주요 이관 범위:

- CPU와 eDMA 역할
- Bus Master와 Crossbar 관점
- DMA Channel
- TCD
- Minor Loop / Major Loop
- CITER / BITER
- START / ACTIVE / DONE
- Software-trigger 실행 흐름
- Polling / Interrupt / DMA 구조 비교

### eDMA Addressing, Modulo, Scatter-Gather and BWC

주요 이관 범위:

- SADDR / DADDR
- SOFF / DOFF
- SSIZE / DSIZE / NBYTES 관계
- SLAST / Destination final adjustment
- SMOD / DMOD
- power-of-two circular addressing
- Scatter-Gather
- Channel Linking과 Scatter-Gather 차이
- BWC
- Crossbar contention

### DMAMUX and Peripheral DMA Requests

주요 이관 범위:

- Software Request와 Peripheral Hardware Request 차이
- DMAMUX 역할
- `SADDR Source`와 `DMAMUX SOURCE` 구분
- SOURCE / ENBL / TRIG 개념
- eDMA Hardware Request Enable과 DMAMUX 분리
- Peripheral Event → DMAMUX → eDMA 전체 흐름
- DMA Major Completion Interrupt
- 후속 ADC/FTM/UART/SPI 연결 구조

## 5. Stage 1에서 의도적으로 이관하지 않은 내용

다음은 역할상 후속 Stage로 남긴다.

### Stage 2 — Register Living Reference

- eDMA Register/Field별 Offset
- Width
- Access Type
- Reset Value
- Field bit 위치
- Encoding
- Error field
- TCD layout의 최신 정의
- DMAMUX Register/Field
- Register Master Index
- Raw Value Catalog
- Glossary
- Open Issues
- CHANGELOG

### Stage 3 — Lab / Example

- 실제 `main.c`
- Software-trigger 문자열 실습 절차
- 배열 복사 절차
- Breakpoint 위치
- CITER 관찰 절차
- 실습 결과 기록 표
- DMA 디버깅 순서

### 후속 검증 후 Results

- 실제 Debugger 캡처값
- Memory View 결과
- Register View 결과
- Error injection 결과
- 성능/시간 측정

## 6. 최신 기준으로 재검증해야 하는 핵심 항목

다음은 원본 문서에 설명이 있으나 최신 기준으로 다시 확인해야 한다.

### eDMA Controller / TCD

- S32K144 eDMA Channel 수
- TCD 1개 크기와 Channel별 layout
- TCD memory spacing
- `SADDR`, `SOFF`, `ATTR`, `NBYTES`, `SLAST`
- `DADDR`, `DOFF`, `CITER`, `DLASTSGA`, `CSR`, `BITER`
- `SSIZE`, `DSIZE`, `SMOD`, `DMOD` Encoding
- Minor Loop completion 시 CITER update semantics
- Major completion 시 CITER reload semantics

### Command Register

- `CDNE`
- `SSRT`
- `CERR`
- `CINT`
- WORZ Access Semantic
- Channel-number command field와 NOP/CADN 계열 조건

### Major Completion / Linking

- `START`, `ACTIVE`, `DONE`
- `DREQ`
- `INTMAJOR`, `INTHALF`
- `MAJORELINK`
- Minor Loop Channel Linking
- Scatter-Gather `ESG`
- `DLASTSGA` dual-purpose semantic

### Modulo / Scatter-Gather

- `SMOD`, `DMOD` exact region-size Encoding
- required base alignment
- next TCD alignment
- Scatter-Gather load timing
- Scatter-Gather Error 조건

### BWC

- 현재 Revision의 exact Encoding
- stall cycle 정의
- Source/Destination size에 따른 예외 조건
- Crossbar 관점 적용 범위

### Error

- `ES` field 구성
- Source/Destination Address Error
- Source/Destination Offset Error
- NBYTES/CITER Configuration Error
- Scatter/Gather Configuration Error
- Bus Error
- Error Channel 표시

### DMAMUX

- CHCFG layout
- `SOURCE`
- `ENBL`
- `TRIG`
- periodic trigger capability
- Channel 제한
- 실제 Peripheral Request Source mapping

### 현재 RTD Header

- 실제 DMA instance symbol
- 실제 DMAMUX instance symbol
- TCD struct member 이름
- `NBYTES`, `CITER`, `BITER` union/struct layout
- `DMA_TCD_*` Field Macro
- Command Register Macro
- DMAMUX Macro

## 7. 현재 확인 한계

Stage 1에서는 다음을 확인하지 않았다.

- 최신 S32K1xx RM 본문 직접 대조
- 현재 설치 RTD Header 원문 직접 대조
- 실제 S32K144 Mask Set
- eDMA 관련 최신 Errata 적용 여부
- Scatter-Gather Target 실행
- BWC 성능 측정
- DMAMUX Peripheral-trigger Target 실행
- DMA Interrupt Target 실행
- Error injection 재현

따라서 이 문서 세트는 **구조화된 학습 Concept**이며 Register 정본 검증 완료본이 아니다.

## 8. Stage 1 완료 기준

Stage 1은 다음 조건을 만족하면 완료로 본다.

- [x] 원본 Day 4 장문 문서를 Concept 책임별로 분리
- [x] eDMA Architecture/TCD 문서 생성
- [x] Addressing/Modulo/Scatter-Gather/BWC 문서 생성
- [x] DMAMUX/Peripheral Request 문서 생성
- [x] 자료 Index 생성
- [x] 존재하지 않는 후속 Lab/Example 링크를 만들지 않음
- [x] 최신 RM/RTD 미검증 상태를 명시
- [x] Stage 2 Register Reference 범위를 분리
- [x] Stage 3 Lab/Example 범위를 분리

## 9. 다음 단계

다음 단계는 Register Living Reference 확장이다.

추가 대상:

```text
curriculum/s32k144/register-reference/
├── edma-dmamux-registers.md
├── README.md
├── register-index.md
├── raw-value-catalog.md
├── glossary.md
├── open-issues.md
└── CHANGELOG.md
```

이 단계에서는 원본 설명을 그대로 확정하는 것이 아니라, 기존 Register Reference의 Coverage/Verification/Tracking 규칙에 맞춰 신규 DMA/DMAMUX 항목을 등록한다.
