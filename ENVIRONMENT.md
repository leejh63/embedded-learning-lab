# Development Environment

## 1. Primary Target

| 항목 | 내용 |
|---|---|
| MCU | NXP S32K144 |
| Development Board | S32K144EVB-Q100 |
| Board Revision | 추가 확인 필요 |
| 사용 Schematic | S32K144EVB Evaluation Board Schematics Rev. C1 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| Compiler | 추가 확인 필요 |
| Debug Probe | 추가 확인 필요 |
| VDD 설정 | 추가 확인 필요 |

Schematic Revision과 실제 PCB Revision은 같은 의미로 취급하지 않습니다.
보드 실물의 Revision 표기를 확인하기 전까지 `Board Revision`은 미확인으로
유지합니다.

## 2. Secondary Target

| 항목 | 내용 |
|---|---|
| MCU | NXP S32K344 |
| Development Board | 추가 확인 필요 |
| Board Revision | 추가 확인 필요 |
| IDE | 추가 확인 필요 |
| RTD | S32K3용 개발 환경 추가 확인 필요 |
| Compiler | 추가 확인 필요 |
| Debug Probe | 추가 확인 필요 |

S32K344는 S32K3 계열이므로 S32K144용 S32K1 RTD 설정과 API를 그대로
적용하지 않습니다.

## 3. Measurement Equipment

| 장비 | 모델 | 상태 |
|---|---|---|
| Multimeter | 추가 확인 필요 | 미보유 또는 미확인 |
| Oscilloscope | 추가 확인 필요 | 미보유 또는 미확인 |
| Logic Analyzer | 추가 확인 필요 | 미보유 또는 미확인 |
| CAN Analyzer | 추가 확인 필요 | 미보유 또는 미확인 |
| Power Supply | 추가 확인 필요 | 미보유 또는 미확인 |

## 4. Version Handling

Cookbook, 기존 SDK 예제 또는 다른 버전의 코드를 분석할 때는 현재 RTD
환경과 다음 항목이 다를 수 있음을 고려합니다.

- API 이름과 함수 원형
- 구조체와 Enumeration
- Clock 설정 방식
- Pin 설정 방식
- Interrupt 등록 방식
- Driver 초기화 구조
- Header 파일 경로
- 코드 생성 방식

확인되지 않은 환경 정보는 추측하지 않고 `추가 확인 필요`로 표시합니다.

## 5. Document Baseline

| 문서 | 현재 기준 |
|---|---|
| S32K1xx Reference Manual | Rev. 14.2, 2026-02-10 |
| S32K1xx Data Sheet | Rev. 15, 2026-03-05 |
| S32K144EVB Schematic | Rev. C1 |
| S32K1xx Cookbook | AN5413 Rev. 5, 2020-12 |

세부 자료와 미검증 항목은
[`references/s32k144-gpio-document-index.md`](references/s32k144-gpio-document-index.md)
에서 관리합니다.
