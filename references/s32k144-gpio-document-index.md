---
title: S32K144 GPIO Document Index
document_type: reference
status: draft
target_mcu:
  - S32K144
last_verified: 2026-08-05
---

# S32K144 GPIO Document Index

GPIO 입력·출력 실습과 레지스터 분석에 사용한 공식 자료의 식별 정보와 적용
범위를 관리한다. 공식 PDF 원본은 저장소에 복사하지 않는다.

## 공식 자료

| 자료 | 문서 번호 | Revision / 날짜 | 사용 범위 |
|---|---|---|---|
| S32K1xx Series Cookbook | AN5413 | Rev. 5, 2020-12 | Hello World 흐름, RGB LED 핀 사용 예 |
| S32K1xx MCU Family Reference Manual | S32K1XXRM | Rev. 14.2, 2026-02-10 | Signal Multiplexing, PORT, PCC, GPIO |
| S32K1xx MCU Family Data Sheet | S32K1XX | Rev. 15, 2026-03-05 | I/O 전압 범위, 입력 임계값, Pull 저항, Drive 조건 |
| S32K144EVB Evaluation Board Schematics | S32K144EVB-SCH-29248-C1 | Rev. C1, NXP 공개 등록 2021-11-25 | Sheet 6의 USER BUTTONS와 RGB LED |
| 사용 중인 RTD Header | 설치 Package | R21-11 3.0.0 QLP06 | `IP_` Register Block Symbol과 Field 정의 |

## 공식 확인 위치

- [NXP S32K1 제품 문서 페이지](https://www.nxp.com/products/S32K1)
- [NXP S32K144EVB-Q100 보드 페이지](https://www.nxp.com/design/design-center/development-boards-and-designs/automotive-development-platforms/s32k-mcu-platforms/s32k144-q100-evaluation-board-for-automotive-general-purpose:S32K144EVB)

## 원문에서 변경한 기준

초기 학습 문서는 프로젝트에 포함된 `S32K144 Reference Manual Rev. 1 Draft H,
02/2016`을 사용했다. 저장소 반영본에서는 현재 NXP가 공개한
`S32K1xx MCU Family Reference Manual Rev. 14.2`를 기준 문서로 지정한다.

다만 다음 내용은 최신 Manual과 RTD Header를 항목별로 다시 대조해야 한다.

- PCC Register Offset와 Reset 값
- `PORT_PCRn`의 Field와 지원 여부
- GPIO Register Offset와 접근 특성
- Passive Filter와 Digital Filter의 정확한 동작 조건
- Pin별 High-drive 지원 여부
- 사용 중인 S32K144 Part Number와 Mask Set에 해당하는 Errata

## 회로도 날짜 기록

초기 문서에는 Rev. C1 도면 내부 날짜를 `2021-10-28`로 기록했다. NXP 보드
페이지에는 Rev. C1 파일의 공개 등록일이 `2021-11-25`로 표시된다. 두 날짜는
의미가 다르므로 다음처럼 구분한다.

- 도면 내부 작성 또는 변경 날짜: 2021-10-28
- NXP 웹사이트 공개 등록일: 2021-11-25

## 자료 적용 우선순위

1. 회로 연결과 부품 값: S32K144EVB Rev. C1 Schematic
2. Register 구조와 동작: S32K1xx Reference Manual Rev. 14.2
3. 전기적 수치: S32K1xx Data Sheet Rev. 15
4. 실습 원형: AN5413 Cookbook
5. 실제 Symbol과 Macro: 설치된 RTD 3.0.0 QLP06 Header
6. 예외와 제한: 해당 Part Number와 Mask Set의 Errata

## 미검증 항목

- 실제 보드의 VDD 선택 상태
- 보드 PCB Revision 표기
- Compiler 종류와 Version
- Debug Probe 종류
- 현재 MCU의 전체 Part Number
- Mask Set과 적용 Errata
- RTD Header의 공식 `PORT_PCR` Field Macro 이름
- 계측기 기반 입력·출력 파형
