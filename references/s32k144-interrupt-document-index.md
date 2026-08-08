---
title: S32K144 Interrupt Document Index
document_type: reference
status: draft
target_mcu:
  - S32K144
last_verified: 2026-08-07
---

# S32K144 Interrupt Document Index

S32K144 LPIT Interrupt, Cortex-M4 NVIC/SCB, Vector Table, VTOR와 현재 프로젝트 startup 분석에 사용한 자료의 역할과 충돌을 기록한다. 공식 PDF 원본을 저장소에 복사하지 않는다.

## 관련 저장소 문서

- [Interrupt Routing, NVIC and Vector Table](../curriculum/s32k144/interrupts/interrupt-routing-nvic-and-vector-table.md)
- [LPIT Interrupt Lab](../labs/s32k144/lpit-interrupt.md)
- [LPIT Interrupt Example](../examples/s32k144/lpit-interrupt/)
- [LPIT Interrupt Vector Table Debugging](../debugging/s32k144/lpit-interrupt-vector-table.md)
- [LPIT Register Reference](../curriculum/s32k144/register-reference/lpit-registers.md)
- [NVIC/SCB Register Reference](../curriculum/s32k144/register-reference/nvic-scb-vector-table.md)
- [Register Reference Open Issues](../curriculum/s32k144/register-reference/open-issues.md)

## 1. 공식 자료

| 자료 | Revision / 날짜 | 사용 범위 |
|---|---|---|
| NXP S32K1xx MCU Family Reference Manual, S32K1XXRM | Rev.14.2, 2026-02-10 | LPIT, SCG/PCC, interrupt/device 구조 최신 재검증 |
| NXP S32K1xx MCU Family Data Sheet, S32K1XX | Rev.15, 2026-03-05 | Clock/oscillator 전기적 조건 |
| NXP S32K1xx Series Cookbook, AN5413 | Rev.5, 2020-12 | Hello World + Clocks + Interrupts 원형, startup 예제 |
| Arm CMSIS-Core Cortex-M | 현재 공개 CMSIS 문서 | NVIC, priority API, Vector Table API, device header configuration |
| 현재 RTD/CMSIS Device Header | R21-11 3.0.0 QLP06 프로젝트 | `IP_*`, IRQ/device-specific priority definition 확인 대상 |

## 2. 자료 적용 우선순위

```text
Core architecture / CMSIS API
→ Arm CMSIS/Core 자료

S32K144 Peripheral Register와 device behavior
→ 현재 NXP Reference Manual + Errata

전기/Clock limit
→ 최신 Data Sheet

현재 프로젝트 symbol / typedef / macro
→ 실제 설치된 RTD/CMSIS Header

학습 예제 흐름
→ AN5413 Cookbook

현재 Vector root cause
→ 해당 프로젝트 startup/linker/map/ELF/disassembly 증거
```

Cookbook code와 최신 RM/Header가 충돌하면 Cookbook을 최종 Register 정의로 사용하지 않는다.

## 3. SOURCE-CONFLICT-001 — LPIT 40 MHz와 TVAL 80,000,000

AN5413의 Hello World + Clocks 설명은 LPIT0 Channel 0이 `SPLL_DIV2_CLK = 40 MHz` functional clock을 사용하고 1초 timeout을 만든다고 설명한다.

또한 application note의 example summary는 LPIT가 `40M clocks`를 count해 1초 timeout을 만든다고 기술한다.

반면 Interrupt example source에는 다음 값이 존재한다.

```c
LPIT0->TVAL0 = 80000000;
```

이를 같은 40 MHz functional clock에 그대로 적용하면 산술상:

```text
80,000,000 / 40,000,000 Hz = 2 s
```

이므로 1초 설명과 일치하지 않는다.

### 현재 처리

```text
Cookbook raw TVAL을 그대로 복사하지 않는다.
현재 실제 LPIT functional clock을 먼저 계산한다.
TVAL = clock_hz × target_seconds 로 산출한다.
```

현재 실습은 40 MHz에서:

```text
1 s → 40,000,000
100 ms → 4,000,000
```

을 사용한다.

이 충돌은 예제의 개념 자체를 폐기하는 이유가 아니라, Cookbook을 현재 project raw 설정값의 절대 정본으로 사용하지 말아야 하는 사례다.

## 4. NVIC Priority 자료 주의

`__NVIC_PRIO_BITS`는 device-specific configuration이다. Arm CMSIS는 logical priority를 implemented priority bits에 맞게 인코딩하는 API를 제공한다.

따라서 다음을 구분한다.

```text
logical priority
current device header definition
raw IPR representation
legacy vendor header source literal
```

현재 S32K144 학습 코드는 4 implemented priority bits를 전제로 한 direct raw setting을 사용하지만, 현재 RTD Device Header의 exact `__NVIC_PRIO_BITS`는 `OPEN-002`로 확인한다.

## 5. Vector Table 자료 주의

Arm CMSIS는 runtime Vector 변경 API를 제공하지만, 해당 API 사용에는 Vector Table이 RAM에 재배치되는 등의 전제가 필요하다.

따라서:

```text
runtime vector patch 가능
```

과:

```text
S32K144에서 runtime patch가 항상 필요
```

를 동일하게 취급하지 않는다.

현재 LPIT IRQ 프로젝트의 RAM Vector 문제는 `PROJECT-001`이다.

## 6. LPIT Access Semantic 재검증

다음 항목은 최신 RM 직접 대조가 완료될 때까지 Register Reference `OPEN-005`에 남긴다.

- `MCR[M_CEN]` 이후 synchronization wait 정확 조건
- `MSR[TIF]` W1C access semantic 최신 표
- ISR flag clear 뒤 read-after-write의 정확한 적용 조건

기존 학습 자료의 설명을 임의 삭제하지 않지만 최종 검증 완료로 표시하지 않는다.

## 7. 프로젝트 증거의 취급

다음은 official architecture fact가 아니라 분석 대상 project evidence다.

- 특정 build의 VTOR runtime value
- 초기 Vector[64] target
- RAM Vector runtime install 사용
- startup의 interrupt mask/unmask sequence

구체적인 관찰값과 주소는 [Vector Table Debugging](../debugging/s32k144/lpit-interrupt-vector-table.md)에서 관리하며 Concept 문서의 보편 사실로 승격하지 않는다.

## 8. 재검증 체크리스트

- [ ] Rev.14.2 LPIT initialization/access section 직접 대조
- [ ] 현재 RTD `S32K144_LPIT.h` / `S32K144_NVIC.h` exact field 확인
- [ ] 현재 Device Header `__NVIC_PRIO_BITS` 확인
- [ ] 실제 MCU Mask Set 확인 후 Errata 선택
- [ ] Target에서 VTOR/Vector64 runtime capture
- [ ] ISR breakpoint / IRQ count 확인
- [ ] LED period 실측
