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
last_verified: 2026-08-09
---
# S32K144 Raw Register Value Catalog

코드에 등장한 raw literal을 Register/Field 의미로 역조회하기 위한 보조 인덱스다. **정본은 각 Module Register Reference이며 이 Catalog는 정본의 상태를 그대로 상속한다.** `candidate`, `project-observed`, `pending` 상태의 값을 확정값처럼 재사용하지 않는다.

이 문서는 실습 코드의 "Magic Number"를 한 곳에서 찾기 위한 색인이다.

핵심 원칙:

```text
raw value 하나만 외우지 않는다.
반드시 Register + Field layout + Encoding과 함께 본다.
```

---

## 1. `0x00180000u` — SCG_SPLLCFG

```c
IP_SCG->SPLLCFG = 0x00180000u;
```

```text
MULT[20:16]  = 0x18 = 24
PREDIV[10:8] = 0
```

Encoding:

```text
MULT 24 → ×40
PREDIV 0 → /1
```

결과:

```text
8 MHz /1 ×40 = VCO 320 MHz
SPLL_CLK = 320/2 = 160 MHz
```

---

## 2. `0x00000302u` — SCG_SPLLDIV

```c
IP_SCG->SPLLDIV = 0x00000302u;
```

```text
SPLLDIV2[10:8] = 011 → /4
SPLLDIV1[2:0]  = 010 → /2
```

160 MHz 기준:

```text
DIV1 = 80 MHz
DIV2 = 40 MHz
```

---

## 3. `0x00000101u` — SCG_SOSCDIV

```c
IP_SCG->SOSCDIV = 0x00000101u;
```

```text
SOSCDIV2 = 001 → /1
SOSCDIV1 = 001 → /1
```

---

## 4. `0x00000024u` — SCG_SOSCCFG, 현재 Cookbook 코드

```text
0x24 = 0x20 + 0x04
```

```text
RANGE[5:4] = 10b = 2
HGO[3]     = 0
EREFS[2]   = 1
```

현재 Cookbook 의미:

```text
Medium Range
Low-power gain mode
External crystal/resonator path
```

주의: 더 최신 RM에서는 SPLL reference로 사용할 SOSC는 High Range를 요구하므로 conflict issue로 관리한다.

---

## 5. `0x00000034u` — SOSCCFG correction candidate (`OPEN-001`)

```text
0x34 = 0x30 + 0x04
```

```text
RANGE = 11b = 3
HGO   = 0
EREFS = 1
```

Rev.13 SPLL guideline을 적용한 8 MHz crystal + PLL reference 후보.

현재 코드에 자동 적용하지 않음.

---

## 6. `0x00000001u` — Register에 따라 의미가 다름

### LPIT MCR

```text
bit0 M_CEN=1
→ LPIT module timer clock enable
```

### LPIT MIER

```text
bit0 TIE0=1
→ CH0 interrupt generation enable
```

### LPIT TCTRL0

```text
bit0 T_EN=1
→ CH0 counter enable
```

즉 동일한 숫자 `1`이라도 Register가 다르면 완전히 다른 명령이다.

---

## 7. `40000000UL` — LPIT TVAL

```text
LPIT functional clock = 40 MHz
TVAL = 40,000,000
```

약:

```text
1 s
```

100 ms 후보:

```text
4,000,000
```

---

## 8. `0xD928C520u` — WDOG CNT Unlock Command

```text
lower command word = 0xC520
next command word  = 0xD928
```

combined 32-bit command:

```text
0xD928C520
```

Counter 값을 설정하는 숫자가 아니라 Watchdog unlock key sequence다.

---

## 9. `0xB480A602u` — WDOG Refresh Command

현재 코드에는 없지만 Unlock과 함께 반드시 알아야 하는 관련 값.

```text
0xA602 → first refresh key
0xB480 → second refresh key
```

combined:

```text
0xB480A602
```

---

## 10. `0x0000FFFFu` — WDOG_TOVAL

```text
16-bit maximum = 65535
```

현재 학습에서 maximum timeout value로 사용.

---

## 11. `0x00002100u` — WDOG_CS

```text
0x2100 = 0x2000 + 0x0100
```

```text
CMD32EN bit13 = 1
CLK[9:8]      = 01
EN bit7       = 0
```

핵심:

```text
WDOG counter disabled
```

---

## 12. `0x00000100u` — PORT PCR GPIO Output 설정

```text
bit8 = 1
→ MUX[10:8] = 001 = ALT1 = GPIO
```

---

## 13. `0x00000110u` — PORT PCR GPIO Input + PFE

```text
0x100 → MUX=ALT1 GPIO
0x010 → PFE=1
```

---

## 14. `1UL << n` — Bit Mask

예:

```c
#define RED_LED_MASK (1UL << 15)
```

결과:

```text
0x00008000
```

해당 Register의 bit15만 선택한다.

---

## 15. `0xE000E100` — NVIC ISER Base

Cortex-M System Control Space의 Interrupt Set-Enable Register array base.

```text
ISER[0] = base + 0x0
ISER[1] = base + 0x4
```

IRQ48:

```text
ISER[1] bit16
```

---

## 16. `0xE000E280` — NVIC ICPR Base

Interrupt Clear-Pending array base.

IRQ48:

```text
ICPR[1] bit16에 1 write
```

---

## 17. `0xE000E400` — NVIC IPR Base

Priority Register array base.

IRQ48:

```text
IPR[12]
bits7:4 = priority
```

---

## 18. Priority 10 → `0xA0` CMSIS raw byte pattern (조건부)

```text
조건: __NVIC_PRIO_BITS == 4
logical priority 10 = 1010b
CMSIS raw IPR byte = 1010 0000b = 0xA0
```

NXP Cookbook의 legacy `FSL_NVIC->IP[48] = 0x0A` 표현은 wrapper/header abstraction이 다르다. `0x0A`와 raw CMSIS IPR byte `0xA0`을 같은 계층의 값으로 혼동하지 않는다.

---

## 19. `0xE000ED08` — SCB VTOR Register Address

```text
고정: VTOR hardware register address
변동: VTOR 안에 들어 있는 Vector Table base
```

절대 둘을 같은 주소로 취급하지 않는다.

---

## 20. `0x40048004` — SIM_CHIPCTL Address (`project/source-pending`)

Startup assembly:

```asm
.set CHIPCTL, 0x40048004
```

SIM Chip Control Register absolute address.

---

## 21. `0x00300000` — startup `DISRAMRE` Mask (`project-observed`)

```text
bit21 = SRAML_RETEN
bit20 = SRAMU_RETEN
```

두 field를 동시에 선택하는 mask.

Register 주소가 아니라 mask constant다.

---

## 22. `0u` — eDMA에서 Register/Field마다 의미가 다름

현재 Day 4 자료에서 같은 `0u`가 여러 의미로 사용된다.

```text
SSRT channel field = 0
→ Channel 0 Software START

CDNE channel field = 0
→ Channel 0 DONE clear

CERR channel field = 0
→ Channel 0 Error clear

ATTR.SSIZE = 0
ATTR.DSIZE = 0
→ 8-bit transfer

ATTR.SMOD = 0
ATTR.DMOD = 0
→ Address Modulo disabled

CITER/BITER.ELINK = 0
→ Minor Loop Channel Linking disabled

CSR.BWC = 0
→ intentional eDMA stall 없음

DMAMUX.TRIG = 0
→ Normal routing mode (source-supplied)
```

특히 `SSRT=0`은 No Operation이 아니라 **Channel 0 command**다.

정본: [eDMA / DMAMUX Register Reference](edma-dmamux-registers.md)

---

## 23. `11u`, `16u` — eDMA CITER/BITER iteration count

```text
11
→ Cookbook "Hello World"의 문자 11회

16
→ uint8_t source[16] → destination[16]의 Minor Loop 16회
```

Major 완료 후 CITER가 BITER에서 reload될 수 있으므로 완료 시점 Debugger 값만 보고 감소하지 않았다고 판정하지 않는다.

---

## 24. `-11`, `-16` — eDMA final address adjustment

```text
SLAST = -11
→ Cookbook Source가 11 byte 진행한 뒤 시작점 방향으로 adjustment

SLAST = -16
→ 배열 Source가 16 byte 진행한 뒤 adjustment

DLASTSGA = -16, ESG=0
→ 배열 Destination final adjustment
```

이 값은 Hardware가 자동 계산해 주는 값이 아니라 Software가 전송 설계에 맞춰 설정한 값이다.

---

## 25. `0x00000004u` — FTM_MODE reset/current Day 5 value

```text
WPDIS[2] = 1
other MODE fields = 0
```

Day 5 검증 코드는 `FTM_MODE_WPDIS_MASK`를 사용하며 Build/Board Run이 확인되었다. 전체 MODE readback은 아직 Debugger capture로 확인하지 않았다.

정본: [FTM Core Registers](ftm-core-registers.md)

---

## 26. `0x00020003u` / `0x0002001Bu` — FTM_SC Day 5 control values

Counter start 전:

```text
PWMEN1 = 1 → bit17
PS = 3      → /8
CLKS = 0
≈ 0x00020003
```

Counter start 후:

```text
CLKS = 3 → bits4:3 = 0x18
≈ 0x0002001B
```

`TOF`, `RF` 같은 Hardware status가 추가되면 Runtime 전체 Raw Value는 달라질 수 있다.

---

## 27. `0x00000028u` — FTM_C1SC Edge-Aligned PWM configuration

```text
MSB:MSA   = 10
ELSB:ELSA = 10
```

제공된 Rev.13 기반 분석에서는 EPWM high-true 설정으로 해석한다. Cookbook의 polarity 주석과 충돌 기록이 있으므로 `OPEN-007`을 함께 본다.

Day 5 보드의 Green LED는 Active-Low이므로 PWM logical high duty와 LED ON time을 동일한 개념으로 취급하지 않는다.

---

## 28. `0x000003E7u` — FTM_MOD = 999

```text
Counter range = 0 ... 999
Counter ticks per period = 1000
```

Day 5 설정의 계산상 Counter Clock이 1 MHz이면 목표 PWM은 약 1 kHz다. 실제 1.000 kHz 파형은 아직 계측하지 않았다.

---

## 29. FTM_C1V `1000 / 750 / 500 / 250 / 0`

Day 5 5단계 PWM compare 값:

| 단계 | C1V | Hex |
|---:|---:|---:|
| 0 | 1000 | `0x03E8` |
| 1 | 750 | `0x02EE` |
| 2 | 500 | `0x01F4` |
| 3 | 250 | `0x00FA` |
| 4 | 0 | `0x0000` |

현재는 기능 동작만 Board에서 확인되었고 각 Duty의 파형 실측은 Pending이다.

---

## 30. Raw Value Decode 절차

새로운 값이 나오면 다음 순서로 분석한다.

```text
1. 어느 Register인지 확인
2. Register width 확인
3. Field bit range 확인
4. mask 적용
5. shift
6. raw field value 계산
7. Encoding table 확인
8. 실제 hardware 동작으로 변환
9. Reserved bit 확인
10. 설정 가능 시점/Access Type 확인
```

예:

```text
0x00180000
→ SPLLCFG
→ MULT bits20:16
→ raw 24
→ encoding ×40
→ 8 MHz×40
→ VCO 320 MHz
```
