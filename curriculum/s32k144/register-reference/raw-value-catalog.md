---
title: S32K144 Raw Register Value Catalog
document_type: register-reference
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
# S32K144 Raw Register Value Catalog

코드에 등장한 raw literal을 Register/Field 의미로 역조회하기 위한 보조 인덱스다.
**정본은 각 Module Register Reference이며 이 Catalog는 정본의 상태를 그대로 상속한다.**
`candidate`, `project-observed`, `pending` 상태의 값을 확정값처럼 재사용하지 않는다.

핵심 원칙:

```text
raw value 하나만 외우지 않는다.
반드시 Register + Field layout + Encoding과 함께 본다.
```

---

## 1. `0x00180000u` — SCG_SPLLCFG

```text
MULT[20:16]  = 24 → ×40
PREDIV[10:8] = 0  → /1
8 MHz /1 ×40 = VCO 320 MHz
SPLL_CLK = 160 MHz
```

---

## 2. `0x00000302u` — SCG_SPLLDIV

```text
SPLLDIV2 = 3 → /4
SPLLDIV1 = 2 → /2
```

160 MHz 기준 DIV1 80 MHz, DIV2 40 MHz.

---

## 3. `0x00000101u` — SCG_SOSCDIV

```text
SOSCDIV2 = 1 → /1
SOSCDIV1 = 1 → /1
```

---

## 4. `0x00000024u` — SCG_SOSCCFG, Cookbook 사용값

```text
RANGE = 2
HGO   = 0
EREFS = 1
```

현재 SPLL/RANGE revision conflict는 `OPEN-001`에서 관리한다.

---

## 5. `0x00000034u` — SOSCCFG correction candidate

```text
RANGE = 3
HGO   = 0
EREFS = 1
```

현재 코드에 자동 적용하지 않는다.

---

## 6. `0x00000001u` — Register에 따라 의미가 다름

```text
LPIT MCR   → M_CEN=1
LPIT MIER  → TIE0=1
LPIT TCTRL → T_EN=1
```

동일 raw value라도 Register가 다르면 의미가 다르다.

---

## 7. `40000000UL` — LPIT TVAL

40 MHz LPIT functional clock에서 약 1초 timeout candidate.

---

## 8. `0xD928C520u` — WDOG CNT Unlock Command

32-bit unlock key sequence.

---

## 9. `0xB480A602u` — WDOG Refresh Command

32-bit refresh key sequence.

---

## 10. `0x0000FFFFu` — WDOG_TOVAL

16-bit maximum timeout value 65535.

---

## 11. `0x00002100u` — WDOG_CS

기존 baseline decode에서 watchdog disable configuration으로 사용.

---

## 12. `0x00000100u` — PORT PCR GPIO

`MUX=ALT1=GPIO`.

---

## 13. `0x00000110u` — PORT PCR GPIO + PFE

`MUX=ALT1`, `PFE=1`.

---

## 14. `1UL << n` — Bit Mask

원하는 Register bit만 선택하기 위한 mask.

---

## 15. `0xE000E100` — NVIC ISER Base

Cortex-M NVIC Set-Enable Register array base.

---

## 16. `0xE000E280` — NVIC ICPR Base

Cortex-M NVIC Clear-Pending Register array base.

---

## 17. `0xE000E400` — NVIC IPR Base

Cortex-M interrupt priority byte array base.

---

## 18. Priority 10 → `0xA0` CMSIS raw pattern

`__NVIC_PRIO_BITS == 4` 조건에서 logical priority 10의 raw IPR byte pattern.

---

## 19. `0xE000ED08` — SCB VTOR Register Address

고정 Hardware Register address와 VTOR 내부 Vector Table base value를 구분한다.

---

## 20. `0x40048004` — SIM_CHIPCTL Address

Project/source-pending startup observation.

---

## 21. `0x00300000` — startup `DISRAMRE` Mask

`SRAML_RETEN/SRAMU_RETEN` 관련 project-observed mask.

---

## 22. `0u` — eDMA에서 Register별 의미가 다름

예:

```text
SSRT channel 0
CDNE channel 0
CERR channel 0
ATTR size 8-bit
Modulo disabled
ELINK disabled
BWC no intentional stall
DMAMUX TRIG normal routing
```

---

## 23. `11u`, `16u` — eDMA CITER/BITER

각각 Cookbook 문자열 11회, `uint8_t[16]` 배열 16회 iteration 예.

---

## 24. `-11`, `-16` — eDMA final address adjustment

`SLAST` / `DLASTSGA` 등의 전송 후 주소 보정 예.

---

## 25. `0x00000004u` — FTM_MODE

Day 5 baseline에서 `WPDIS=1` 관련 값.

---

## 26. `0x00020003u` / `0x0002001Bu` — FTM_SC

Day 5 PWM counter start 전/후 control value의 계산 예.

---

## 27. `0x00000028u` — FTM_C1SC

Day 5 Edge-Aligned PWM configuration.
Polarity/source conflict는 `OPEN-007` 참조.

---

## 28. `0x000003E7u` — FTM_MOD = 999

Counter range 0..999, 1000 ticks/period.

---

## 29. FTM_C1V `1000 / 750 / 500 / 250 / 0`

Day 5 5단계 PWM compare 값.

| 단계 | C1V | Hex |
|---:|---:|---:|
| 0 | 1000 | `0x03E8` |
| 1 | 750 | `0x02EE` |
| 2 | 500 | `0x01F4` |
| 3 | 250 | `0x00FA` |
| 4 | 0 | `0x0000` |

---

## 30. Raw Value Decode 절차

```text
Register 확인
→ width
→ field range
→ mask/shift
→ raw field value
→ encoding
→ hardware 의미
→ reserved/access/programming rule 확인
```

---

## 31. `0x0F000034u` — Cookbook LPUART BAUD

입력 Day 7/Cookbook trace에서 사용한 historical raw value.

```text
OSR field  = 15 → actual 16x
SBR        = 52
SBNS       = 0 → 1 stop
BOTHEDGE   = 0
RESYNCDIS  = 0
TDMAE      = 0
RDMAE      = 0
```

현재 verified Example은 이 raw literal을 직접 쓰지 않고
OSR/SBR field macro를 사용한다.

정본: [LPUART BAUD / CTRL Registers](lpuart-baud-control-registers.md)

---

## 32. `0x000C0000u` — Cookbook LPUART CTRL

입력 Day 7/Cookbook trace의 historical raw value.

```text
TE = 1
RE = 1
나머지 baseline configuration = 0
```

현재 verified Example은 `TE/RE` mask를 사용한다.

정본: [LPUART BAUD / CTRL Registers](lpuart-baud-control-registers.md)

---

## 33. `0x00C00000u` — LPUART STAT reset source value

입력 Day 7 source package에서 보존한 reset value.

```text
TDRE/TC reset-active 상태와 연결
```

전체 current-Revision field decode는 `OPEN-009`.

정본: [LPUART STAT / DATA / FIFO / WATER Registers](lpuart-status-data-fifo-registers.md)

---

## 34. `0x00C00011u` — LPUART FIFO reset source value

입력 Day 7 source package에서 보존한 값.

```text
FIFO capability/empty 상태
+
TXFE/RXFE off baseline
```

의 source-derived decode이며 latest RM/Header 재확인이 필요하다.

정본: [LPUART STAT / DATA / FIFO / WATER Registers](lpuart-status-data-fifo-registers.md)

---

## 35. `0x000033FFu` — LPUART RIDMAE EOP synthetic DATA response

입력 Stage 12D의 Draft-source trace에서 RIDMAE End-of-Packet response로 기록된 값.

```text
Application payload delimiter
```

로 취급하지 않는다.

eDMA의 `CITER/DONE/ERQ/DADDR`와 정확히 어떻게 상호작용하는지는
`OPEN-009`에서 추가 확인한다.
