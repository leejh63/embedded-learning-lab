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
last_verified: 2026-08-07
---
# S32K144 Register Reference Document Index

Register Reference에서 사용하는 공식 자료의 식별정보, 적용 범위와 확인 한계를 관리한다. 공식 PDF 원본은 저장소에 복사하지 않는다.

## 자료 권한과 적용 순서

단순한 일렬 우선순위보다 **자료의 역할을 먼저 구분**한다.

1. 실제 Part Number / Silicon Mask Set — Errata 적용 대상 결정
2. 최신 Reference Manual — Register 구조, Field, Access, 동작 정의
3. 최신 Data Sheet — 전기적 한계, Clock/Voltage operating condition
4. 해당 Mask Set Errata — Silicon 예외/제약
5. 현재 RTD Header / SVD / Driver 문서 — 현재 프로젝트 Symbol/API 정의
6. EVB Schematic / User Manual — 보드 실제 배선과 부품
7. Cookbook — 예제 흐름과 legacy code
8. 현재 학습 코드/Debugger 관찰 — project evidence

자료가 서로 다른 대상을 설명하면 단순히 최신 날짜 하나만으로 덮어쓰지 않는다.

## 현재 공식 자료 식별정보

| 자료 | 식별정보 | Revision / 날짜 | 적용 범위 | 현재 상태 |
|---|---|---|---|---|
| S32K1xx MCU Family Reference Manual | S32K1XXRM | Rev. 14.2 / 2026-02-10 | Register/Field/Access | 본문 직접 재대조 필요 |
| S32K1xx Data Sheet | S32K1XX | Rev. 15 / 2026-03-05 | 전기/Clock operating limits | 일부 대조 |
| S32K1xx Series Cookbook | AN5413 | Rev. 5 / 2020-12-30 | 학습 예제/legacy code | 사용 중 |
| S32K144EVB-Q100 Schematic | S32K144EVB-SCH-29248-C1 | Rev. C1 | Board 회로 | 기존 GPIO 문서에서 사용 |
| Current RTD Headers | S32K1_S32M24x RTD | R21-11 3.0.0 QLP06 | `IP_*`, type, field macro | exact source 확인 필요 |
| S32K144 Mask-set Errata | 실제 Mask Set에 따라 선택 | 추가 확인 필요 | Silicon-specific exception | MCU Mask Set 확인 전 미선택 |
| Arm CMSIS Core Cortex-M4 | CMSIS Core 6.3.0 | 2026-01-12 release | NVIC/SCB/VTOR architecture 교차검증 | project-bundled CMSIS version은 추가 확인 필요 |

## 현재 중요한 충돌/확인 항목

- `SCG_SOSCCFG[RANGE]` — [OPEN-001](../curriculum/s32k144/register-reference/open-issues.md)
- 현재 RTD `IP_*` exact macro — [OPEN-002](../curriculum/s32k144/register-reference/open-issues.md)
- 실제 MCU Mask Set / Errata — [OPEN-003](../curriculum/s32k144/register-reference/open-issues.md)
- Startup `SIM_CHIPCTL` / retention sequence — [OPEN-004](../curriculum/s32k144/register-reference/open-issues.md)

## 관련 저장소 문서

- [Register Reference](../curriculum/s32k144/register-reference/)
- [GPIO Document Index](s32k144-gpio-document-index.md)
- [Clock and LPIT Document Index](s32k144-clock-lpit-document-index.md)

## 업데이트 규칙

새 공식 Revision을 적용할 때 다음을 기록한다.

1. 이전 Revision과 새 Revision
2. 영향을 받는 Register/Field
3. 기존 설명의 변경 여부
4. 관련 Open Issue 종료/신규 생성 여부
5. 현재 RTD Header와 충돌 여부
6. 실제 코드 변경 필요 여부
