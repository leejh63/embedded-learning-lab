---
title: S32K144 Register Reference Document Index
document_type: reference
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
# S32K144 Register Reference Document Index

Register Reference에서 사용하는 공식 자료의 식별정보, 적용 범위와 확인 한계를 관리한다.
공식 PDF 원본은 저장소에 복사하지 않는다.

## 자료 권한과 적용 순서

1. 실제 Part Number / Silicon Mask Set
2. 최신 Reference Manual
3. 최신 Data Sheet
4. 해당 Mask Set Errata
5. 현재 RTD Header / SVD / Driver 문서
6. EVB Schematic / User Manual
7. Cookbook
8. 현재 학습 코드/Debugger/Host test evidence

자료가 서로 다른 대상을 설명하면 단순히 최신 날짜 하나만으로 덮어쓰지 않는다.

## 현재 공식 자료 식별정보

| 자료 | 식별정보 | Revision / 날짜 | 적용 범위 | 현재 상태 |
|---|---|---|---|---|
| S32K1xx MCU Family Reference Manual | S32K1XXRM | Rev.14.2 / 2026-02-10 | Register/Field/Access | 본문 직접 재대조 필요 |
| S32K1xx Data Sheet | S32K1XX | Rev.15 / 2026-03-05 | 전기/Clock operating limits | 일부 대조 |
| S32K1xx Series Cookbook | AN5413 | Rev.5 / 2020-12-30 | 학습 예제/legacy code | 참고 |
| S32K144EVB-Q100 Schematic | S32K144EVB-SCH-29248-C1 | Rev.C1 | Board 회로 | UART/GPIO source에 사용 |
| Current RTD Headers | S32K1_S32M24x RTD | R21-11 3.0.0 QLP06 | `IP_*`, type, field macro | exact source 확인 필요 |
| S32K144 Mask-set Errata | 실제 Mask Set에 따라 선택 | 추가 확인 필요 | Silicon-specific exception | 미선택 |
| Arm CMSIS Core Cortex-M4 | CMSIS Core | project-bundled version 추가 확인 필요 | NVIC/SCB architecture | 교차검증 |

## 현재 중요한 충돌/확인 항목

- `SCG_SOSCCFG[RANGE]` — [OPEN-001](../curriculum/s32k144/register-reference/open-issues.md)
- Current RTD exact macro — [OPEN-002](../curriculum/s32k144/register-reference/open-issues.md)
- 실제 MCU Mask Set — [OPEN-003](../curriculum/s32k144/register-reference/open-issues.md)
- Startup retention — [OPEN-004](../curriculum/s32k144/register-reference/open-issues.md)
- LPIT current access semantic — [OPEN-005](../curriculum/s32k144/register-reference/open-issues.md)
- eDMA/DMAMUX current verification — [OPEN-006](../curriculum/s32k144/register-reference/open-issues.md)
- FTM current verification — [OPEN-007](../curriculum/s32k144/register-reference/open-issues.md)
- LPUART current verification / IRQ / DMA — [OPEN-009](../curriculum/s32k144/register-reference/open-issues.md)

## 관련 저장소 문서

- [Register Reference](../curriculum/s32k144/register-reference/)
- [Register Master Index](../curriculum/s32k144/register-reference/register-index.md)
- [GPIO Document Index](s32k144-gpio-document-index.md)
- [Clock and LPIT Document Index](s32k144-clock-lpit-document-index.md)
- [Interrupt Document Index](s32k144-interrupt-document-index.md)
- [eDMA Document Index](s32k144-edma-document-index.md)
- [FTM Document Index](s32k144-ftm-document-index.md)
- [ADC Document Index](s32k144-adc-document-index.md)
- [UART Document Index](s32k144-uart-document-index.md)

## 업데이트 규칙

새 공식 Revision을 적용할 때 다음을 기록한다.

1. 이전 Revision과 새 Revision
2. 영향을 받는 Register/Field
3. 기존 설명의 변경 여부
4. 관련 Open Issue 종료/신규 생성 여부
5. 현재 RTD Header와 충돌 여부
6. 실제 코드 변경 필요 여부
