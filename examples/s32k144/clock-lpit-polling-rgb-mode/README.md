---
title: S32K144 Clock and LPIT Polling RGB Mode Example
document_type: example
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
last_verified: 2026-08-06
---

# S32K144 Clock and LPIT Polling RGB Mode Example

S32K144 Register Definition Header를 사용하여 다음 기능을 구현하는 학습용
Bare-metal 예제다.

- SOSC 8 MHz와 SPLL 160 MHz 구성
- CORE/SYS 80 MHz, BUS 40 MHz, FLASH 약 26.67 MHz 구성
- SPLLDIV2 40 MHz를 LPIT Functional Clock으로 선택
- LPIT CH0으로 RGB LED 점멸 주기 생성
- LPIT CH1의 1 ms Tick으로 SW2 Software Debounce
- 버튼을 누를 때 `1000 ms → 500 ms → 100 ms` Mode 순환
- Mode별 Blue → Green → Red LED 선택

## 관련 문서

- [실습 문서](../../../labs/s32k144/clock-lpit-polling-rgb-mode.md)
- [Clock Source와 Oscillator](../../../curriculum/s32k144/clock/clock-sources-and-oscillators.md)
- [SPLL과 Clock Tree](../../../curriculum/s32k144/clock/spll-clock-tree-and-clock-domains.md)
- [LPIT Architecture와 Register](../../../curriculum/s32k144/lpit/lpit-architecture-registers-and-modes.md)
- [Polling과 Debounce](../../../curriculum/s32k144/lpit/polling-super-loop-and-debounce.md)
- [Troubleshooting](../../../debugging/s32k144/clock-lpit-polling-troubleshooting.md)

## Pin과 동작

| 기능 | Pin | 전기적 특성 |
|---|---|---|
| SW2 | PTC12 | 외부 Pull-down, 해제 0 / 누름 1 |
| Blue LED | PTD0 | Active-Low |
| Red LED | PTD15 | Active-Low |
| Green LED | PTD16 | Active-Low |
| SOSC Crystal | PTB6/XTAL, PTB7/EXTAL | EVB의 Y3 8 MHz 회로 사용 |

## Mode

| Mode | LED | CH0 `TVAL` | Toggle 간격 |
|---:|---|---:|---:|
| 0 | Blue | 40,000,000 | 1000 ms |
| 1 | Green | 20,000,000 | 500 ms |
| 2 | Red | 4,000,000 | 100 ms |

LPIT CH1은 `TVAL=40,000`으로 1 ms Tick을 만들고, 같은 버튼 상태가 20회
연속 관찰된 경우에만 상태 변화를 확정한다.

## 적용 전 확인

1. 사용 중인 Header의 LPIT PCC Index 이름이 `PCC_LPIT_INDEX` 또는
   `PCC_LPIT0_INDEX`인지 확인한다.
2. `IP_WDOG`, `IP_SCG`, `IP_PCC`, `IP_LPIT0`, `IP_PORTC`, `IP_PTC`, `IP_PTD`
   Symbol이 실제 RTD Header에 존재하는지 확인한다.
3. Startup Code, Config Tool 또는 RTD 초기화 코드가 Clock과 Watchdog을 이미
   설정하는지 확인한다.
4. Clock Register를 직접 설정하는 코드와 `Clock_Ip_Init()` 또는
   `Mcu_InitClock()`을 중복 실행하지 않는다.
5. 현재 코드는 원문에서 분리한 상태이며 Build·실행 증거가 없으므로
   `code_tested: false`다.

## 정상 판정 기준

- Reset 후 Blue LED가 1000 ms 간격으로 Toggle된다.
- SW2를 한 번 누를 때 Mode가 정확히 한 단계만 이동한다.
- 버튼을 길게 눌러도 추가 Mode 전환이 발생하지 않는다.
- `SCG->CSR`의 Clock Source는 버튼 입력으로 변하지 않는다.
- Mode 변경 시 LPIT CH0 `TVAL`만 40,000,000 / 20,000,000 / 4,000,000으로
  변경된다.

## 파일

- [`main.c`](main.c)
