---
title: S32K144 Clock and LPIT Document Index
document_type: reference
status: draft
target_mcu:
  - S32K144
last_verified: 2026-08-06
---

# S32K144 Clock and LPIT Document Index

Clock Source, SPLL, SCG, PCC, LPIT, EVB Crystal 회로와 Polling 실습에 사용한
자료의 식별 정보와 적용 범위를 관리한다. 공식 PDF 원본은 저장소에 복사하지
않는다.

## 관련 저장소 문서

- [Clock Source와 Oscillator](../curriculum/s32k144/clock/clock-sources-and-oscillators.md)
- [SPLL, Clock Tree와 Clock Domain](../curriculum/s32k144/clock/spll-clock-tree-and-clock-domains.md)
- [LPIT Architecture와 Register](../curriculum/s32k144/lpit/lpit-architecture-registers-and-modes.md)
- [Polling Super Loop와 Debounce](../curriculum/s32k144/lpit/polling-super-loop-and-debounce.md)
- [Clock·LPIT Polling 실습](../labs/s32k144/clock-lpit-polling-rgb-mode.md)
- [실행 코드](../examples/s32k144/clock-lpit-polling-rgb-mode/)

## 공식 자료

| 자료 | 문서 번호 | Revision / 날짜 | 사용 범위 |
|---|---|---|---|
| S32K1xx MCU Family Data Sheet | S32K1XX | Rev. 15, 2026-03-05 | Clock 한계, Oscillator 전기 조건 |
| S32K1xx MCU Family Reference Manual | S32K1XXRM | 현재 공식본 Rev. 14.2, 2026-02-10 | SCG, PCC, LPIT, Clock/Trigger 구조 재검증 대상 |
| S32K1xx Series Cookbook | AN5413 | Rev. 5, 2020-12 | Hello World + Clocks 예제와 실습 원형 |
| S32K144EVB-Q100 Schematic | S32K144EVB-SCH-29248-C1 | Rev. C1, 2021-10-28 | Y3, PTB6/XTAL, PTB7/EXTAL, SW2, RGB LED 회로 |
| 사용 중인 RTD Header | 설치 Package | R21-11 3.0.0 QLP06 | `IP_` Register Block Symbol과 Field Macro |

## 자료 적용 우선순위

1. 실제 Board 회로와 부품 값: S32K144EVB-Q100 Schematic
2. Register 구조와 동작: 현재 공식 S32K1xx Reference Manual
3. 전기적 한계와 Clock Specification: 최신 Data Sheet
4. 현재 프로젝트 Symbol과 Macro: 설치된 RTD Header
5. 실습 원형: Cookbook
6. 예외와 제한: Part Number와 Mask Set에 해당하는 Errata

## 원문과 저장소 반영본의 관계

원문은 다음 내용을 명시했다.

- 초기 원문에는 구 Draft 문서의 설명과 Page 참조가 포함되어 있었다.
- 최신 자료와 충돌하면 최신 공식 자료를 우선해야 한다.
- Cookbook 주석과 현재 RTD Header가 다를 수 있다.
- 현재 프로젝트가 Clock Driver로 이미 초기화됐다면 Register 직접 설정을
  중복 적용하면 안 된다.

공개 저장소 반영본에서는 구 Draft의 문구와 Page를 근거로 사용하지 않는다.
동일 요구를 최신 공식 Reference Manual에서 확인한 뒤 Section 기준으로 기록하며,
확인 전에는 `추가 확인 필요`로 유지한다.

## 재검증이 필요한 핵심 항목

- `SCG_SOSCCFG`의 `RANGE`, `HGO`, `EREFS` Field와 Reset/Write 조건
- `SCG_SPLLCFG`의 `PREDIV`, `MULT` Encoding과 VCO/SPLL 공식
- `SCG_RCCR`의 `SCS`, `DIVCORE`, `DIVBUS`, `DIVSLOW` Encoding
- `SCG_SPLLDIV`의 실제 Divider Encoding
- PCC LPIT의 `PCS=6` Source Mapping과 CGC 변경 조건
- `MCR[M_CEN]=1` 후 최소 4 Peripheral Clock 대기 요구의 최신 문서 위치
- LPIT `TCTRL` Mode, Trigger, Chaining과 Output Trigger 동작
- `MSR[TIF]`의 W1C Access Type
- 현재 RTD Header의 LPIT Instance·Index·Field Macro 이름
- S32K144 Part Number와 Mask Set에 적용되는 Errata

## 확인 한계

- FIRC의 정확한 Transistor·Current Source·Capacitor 구조
- SOSC RANGE/HGO별 내부 Bias의 구체적 변화
- MULT 최소 배율을 ×16으로 설계한 회로적 이유
- 모든 Trigger MUX 연결 번호

이 항목은 일반적인 회로 원리와 공식 Register 동작을 구분해 설명한다.
