---
title: S32K144 SCG Clock Register Reference
document_type: register-reference
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
scope: device
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-07
---
# S32K144 SCG Clock Register Reference

SCG Register의 Field와 raw encoding을 조회하기 위한 문서다. Clock source의 발진 원리, PLL feedback, Clock Domain의 상세 설명은 [Clock Sources and Oscillators](../clock/clock-sources-and-oscillators.md)와 [SPLL, Clock Tree and Clock Domains](../clock/spll-clock-tree-and-clock-domains.md)를 정본으로 사용한다.

## 1. SCG란

SCG = **System Clock Generator**.

MCU 내부의 주요 Clock Source를 생성/선택/분주하는 하드웨어 모듈이다.

주요 source:

```text
FIRC  → 내부 Fast RC oscillator
SIRC  → 내부 Slow RC oscillator
SOSC  → 외부 Crystal/Clock 기반 System Oscillator
SPLL  → PLL
```

현재 학습 경로:

```text
Y3 8 MHz Crystal
     ↓
SOSC 8 MHz
     ↓ PREDIV /1
PLL Reference 8 MHz
     ↓ MULT ×40
VCO 320 MHz
     ↓ fixed /2
SPLL_CLK 160 MHz
     ├─ RCCR DIVCORE /2 → CORE/SYS 80 MHz
     ├─ RCCR DIVBUS  /2 → BUS 40 MHz
     ├─ RCCR DIVSLOW /3 → FLASH 26.67 MHz
     └─ SPLLDIV2 /4     → 40 MHz → PCC → LPIT
```

---

## 2. `IP_SCG`

현재 RTD Header의 SCG Register Block Symbol.

```c
IP_SCG->SOSCCFG
IP_SCG->SPLLCSR
IP_SCG->SPLLCFG
```

처럼 사용한다.

이 Symbol 자체가 Clock을 계산하는 함수가 아니다.

```text
IP_SCG
→ SCG memory-mapped register block 접근 경로
```

이다.

현재 실제 `S32K144_SCG.h` macro 원문이 제공되지 않았으므로 정확한 `IP_SCG_BASE` define은 향후 Header를 직접 받아 추가한다.

---

## 3. SCG Register 접근 공통 제한

Rev.13 RM 기준 중요한 조건:

- SCG writable register는 supervisor mode에서 write
- writable SCG register는 32-bit write 사용
- 일부 Configuration Register는 해당 Clock Source가 Enable된 상태에서 변경 불가/무시

따라서 Clock Register는 일반 RAM처럼 아무 때나 byte write하면 안 된다.

---

## 4. SOSCDIV — System OSC Divide Register

현재 코드:

```c
IP_SCG->SOSCDIV = 0x00000101u;
```

주요 field:

```text
SOSCDIV1 bits 2:0
SOSCDIV2 bits 10:8
```

Encoding:

| Field | 실제 동작 |
|---:|---|
| `000` | output disabled |
| `001` | /1 |
| `010` | /2 |
| `011` | /4 |
| `100` | /8 |
| `101` | /16 |
| `110` | /32 |
| `111` | /64 |

### `0x00000101` Decode

```text
bits 10:8 = 001 → SOSCDIV2 /1
bits 2:0  = 001 → SOSCDIV1 /1
```

즉 8 MHz SOSC를 두 peripheral output branch에 그대로 제공할 준비를 한다.

---

## 5. SOSCCFG — System Oscillator Configuration Register

현재 코드:

```c
IP_SCG->SOSCCFG = 0x00000024u;
```

주요 field:

| Bit | Field | 역할 |
|---:|---|---|
| 5:4 | `RANGE` | Crystal oscillator frequency range |
| 3 | `HGO` | High Gain Oscillator mode |
| 2 | `EREFS` | External reference selection |

---

## 6. EREFS

```text
EREFS = 1
→ 외부 passive crystal/resonator + MCU 내부 oscillator amplifier 사용

EREFS = 0
→ 외부 active clock signal을 reference로 사용
```

즉 EVB의 Y3 crystal을 사용하는 현재 구성에서는 EREFS=1이다.

`External Reference`라는 이름 때문에 "외부 crystal이면 0"으로 오해하면 안 된다.

---

## 7. HGO

High Gain Oscillator 설정.

```text
HGO = 0 → low-power oscillator operating condition
HGO = 1 → high-gain operating condition
```

High Gain이 항상 좋은 것은 아니다.

Trade-off:

- 발진 여유 증가 가능
- 소비전력 증가
- Crystal drive 증가
- EMI 영향 가능

EVB/Cookbook은 HGO=0을 사용한다.

---

## 8. RANGE

RANGE는 divider가 아니다.

```text
Crystal이 어느 주파수 영역인지 내부 oscillator analog circuit에 알려주는 설정
```

이다.

현재 코드 `0x24`:

```text
0x20 → RANGE = 2 = 10b
0x04 → EREFS = 1
```

즉:

```text
RANGE=2
HGO=0
EREFS=1
```

---

## 9. 중요: RANGE 문서 충돌

Cookbook 예제는 8 MHz EVB에서:

```c
SOSCCFG = 0x24;  /* RANGE=2 */
```

를 사용한다.

최신 자료와 비교하면 이 값은 즉시 수정할 항목이 아니라 **경계 조건을 가진 OPEN issue**다. Data Sheet Rev.15의 oscillator range 표에서는 8 MHz가 `RANGE=2` 범위의 상한이면서 `RANGE=3` 범위의 하한에 걸린다. Rev.13의 SPLL 사용 guideline은 high-range 사용을 지시하는 내용이 있어 `0x34`가 수정 후보가 될 수 있지만, 이것만으로 `0x24`를 오류라고 확정하지 않는다.

같은 HGO=0, EREFS=1에서 후보값은:

```text
RANGE=3 → bits5:4 = 11b = 0x30
EREFS=1 → bit2 = 0x04
candidate = 0x34
```

#### 현재 처리

- Cookbook/현재 실습의 `0x24`를 그대로 기록한다.
- `0x34`는 correction candidate로만 기록한다.
- [Open Issues](open-issues.md)의 `OPEN-001`에서 추적한다.
- Rev.14.2 RM 본문, 현재 RTD Clock 설정, 실제 Mask Set/Errata 확인 후 최종 판정한다.

---

## 10. SOSCCSR — System OSC Control Status Register

현재 코드:

```c
while ((IP_SCG->SOSCCSR & SCG_SOSCCSR_LK_MASK) != 0u) {}
IP_SCG->SOSCCSR = SCG_SOSCCSR_SOSCEN_MASK;
while ((IP_SCG->SOSCCSR & SCG_SOSCCSR_SOSCVLD_MASK) == 0u) {}
```

핵심 field:

| Bit | Field | 종류 | 의미 |
|---:|---|---|---|
| 26 | `SOSCERR` | W1C flag | Clock monitor error |
| 25 | `SOSCSEL` | status | SOSC가 system clock인지 |
| 24 | `SOSCVLD` | status | SOSC output valid |
| 23 | `LK` | lock | Control Status Register write lock |
| 17 | `SOSCCMRE` | control | monitor error 시 reset 여부 |
| 16 | `SOSCCM` | control | clock monitor enable |
| 0 | `SOSCEN` | control | System OSC enable |

일부 low-power 관련 bit는 device revision/variant에 따라 구현 차이가 있으므로 최신 chip-specific section을 우선한다.

---

## 11. SOSCEN과 SOSCVLD의 차이

```text
SOSCEN = 1
→ Software가 oscillator 시작을 요청

SOSCVLD = 1
→ Hardware가 실제 output clock이 유효하다고 판단
```

따라서:

```c
SOSCEN = 1;
```

직후 바로 PLL reference로 사용하지 않고:

```c
while (SOSCVLD == 0) {}
```

로 안정화 완료를 기다린다.

---

## 12. SPLLDIV — System PLL Divide Register

현재 코드:

```c
IP_SCG->SPLLDIV = 0x00000302u;
```

주요 field:

```text
SPLLDIV1 bits 2:0
SPLLDIV2 bits 10:8
```

Encoding:

| raw | divider |
|---:|---:|
| `000` | output disabled |
| `001` | /1 |
| `010` | /2 |
| `011` | /4 |
| `100` | /8 |
| `101` | /16 |
| `110` | /32 |
| `111` | /64 |

### Decode

```text
0x00000302

bits10:8 = 011 → SPLLDIV2 /4
bits2:0  = 010 → SPLLDIV1 /2
```

SPLL_CLK 160 MHz일 때:

```text
SPLLDIV1_CLK = 160 / 2 = 80 MHz
SPLLDIV2_CLK = 160 / 4 = 40 MHz
```

현재 LPIT는 SPLLDIV2 40 MHz를 PCC에서 선택한다.

---

## 13. SPLLCFG — System PLL Configuration Register

현재 코드:

```c
IP_SCG->SPLLCFG = 0x00180000u;
```

핵심 field:

| Bits | Field | 역할 |
|---:|---|---|
| 20:16 | `MULT` | PLL multiplication encoding |
| 10:8 | `PREDIV` | PLL reference pre-divider |

S32K144에서는 나머지 관련 bit는 Reserved로 취급한다.

---

## 14. `0x00180000` Bit Decode

```text
0x00180000
```

MULT mask를 적용:

```text
(0x00180000 & 0x001F0000) >> 16
= 0x18
= 24
```

PREDIV:

```text
(0x00180000 & 0x00000700) >> 8
= 0
```

따라서:

```text
MULT raw   = 24
PREDIV raw = 0
```

---

## 15. PREDIV

Encoding:

```text
0 → /1
1 → /2
2 → /3
...
7 → /8
```

수식:

```text
Reference Divider = PREDIV + 1
```

현재:

```text
8 MHz / (0+1)
= 8 MHz
```

---

## 16. MULT

Encoding:

```text
0  → ×16
1  → ×17
...
24 → ×40
...
31 → ×47
```

수식:

```text
Multiply Factor = MULT + 16
```

현재:

```text
24 + 16 = 40
```

따라서:

```text
8 MHz × 40 = 320 MHz VCO
```

---

## 17. VCO와 SPLL_CLK

PLL 내부 VCO:

```text
VCO_CLK = PLL reference × multiplier
```

현재:

```text
VCO_CLK = 8 MHz × 40 = 320 MHz
```

S32K144 SPLL output은 VCO의 절반:

```text
SPLL_CLK = VCO_CLK / 2
         = 160 MHz
```

따라서 `SPLLCFG=0x00180000` 자체가 160 MHz를 직접 저장하는 것이 아니다.

```text
PREDIV/MULT 설정
→ Analog PLL loop 동작
→ VCO frequency 생성
→ internal /2
→ 160 MHz
```

이다.

---

## 18. 왜 SPLL Enable 중 SPLLCFG를 변경하지 않는가

PLL 동작 중 multiplier/divider를 바꾸면:

- PLL lock 상실
- 순간 clock glitch
- 시스템 clock 주파수 급변
- Flash/Bus timing violation 가능

때문에 Configuration은 SPLL Disable 상태에서 수행한다.

정상 순서:

```text
SPLL disable
   ↓
SPLLDIV 설정
   ↓
SPLLCFG 설정
   ↓
SPLL enable
   ↓
SPLLVLD 대기
```

---

## 19. SPLLCSR — System PLL Control Status Register

현재 코드:

```c
while ((IP_SCG->SPLLCSR & SCG_SPLLCSR_LK_MASK) != 0u) {}
IP_SCG->SPLLCSR = 0x00000000u;
...
IP_SCG->SPLLCSR = SCG_SPLLCSR_SPLLEN_MASK;
while ((IP_SCG->SPLLCSR & SCG_SPLLCSR_SPLLVLD_MASK) == 0u) {}
```

주요 field:

| Bit | Field | 역할 |
|---:|---|---|
| 26 | `SPLLERR` | PLL clock monitor error, W1C |
| 25 | `SPLLSEL` | SPLL이 system source인지 status |
| 24 | `SPLLVLD` | SPLL output valid |
| 23 | `LK` | register lock |
| 17 | `SPLLCMRE` | monitor error reset enable |
| 16 | `SPLLCM` | PLL clock monitor enable |
| 0 | `SPLLEN` | SPLL enable |

variant-specific low-power fields는 최신 chip-specific RM을 우선 확인한다.

---

## 20. SPLLEN과 SPLLVLD

```text
SPLLEN=1
→ PLL을 켜라는 command/control

SPLLVLD=1
→ PLL output이 실제 사용 가능한 상태라는 hardware status
```

Enable과 Valid는 다르다.

이 패턴은 embedded peripheral에서 매우 흔하다.

```text
Enable request
   ↓ hardware startup
Busy/Lock/Calibration
   ↓
Valid/Ready flag
```

---

## 21. RCCR — Run Clock Control Register

현재 코드:

```c
IP_SCG->RCCR =
    SCG_RCCR_SCS(6u)      |
    SCG_RCCR_DIVCORE(1u) |
    SCG_RCCR_DIVBUS(1u)  |
    SCG_RCCR_DIVSLOW(2u);
```

주요 field:

| Bits | Field | 역할 |
|---:|---|---|
| 27:24 | `SCS` | RUN system clock source |
| 19:16 | `DIVCORE` | Core/System divider |
| 7:4 | `DIVBUS` | Bus divider |
| 3:0 | `DIVSLOW` | Slow/Flash divider |

SCS 주요 Encoding:

```text
1 → SOSC
2 → SIRC
3 → FIRC
6 → SPLL
```

Divider:

```text
raw 0 → /1
raw 1 → /2
raw 2 → /3
...
```

---

## 22. 현재 RCCR 계산

```text
SCS=6 → SPLL_CLK = 160 MHz
```

#### DIVCORE=1

```text
160 / (1+1) = 80 MHz
CORE_CLK = 80 MHz
SYS_CLK  = 80 MHz
```

#### DIVBUS=1

```text
80 / (1+1) = 40 MHz
BUS_CLK = 40 MHz
```

#### DIVSLOW=2

```text
80 / (2+1)
≈ 26.67 MHz
FLASH_CLK ≈ 26.67 MHz
```

---

## 23. CSR — Clock Status Register

RCCR는 "요청 설정"이고 CSR은 "현재 실제 상태" 확인에 사용한다.

```text
RCCR = Control
CSR  = Status
```

현재 코드:

```c
while (((IP_SCG->CSR & SCG_CSR_SCS_MASK)
        >> SCG_CSR_SCS_SHIFT) != 6u)
{
}
```

의미:

```text
RCCR에 SPLL 선택을 쓴 것만 믿지 않고
실제로 system clock source가 SPLL로 전환될 때까지 확인
```

이다.

---

## 24. Clock Source / Divider / Gate 구분

```text
Clock Source
→ FIRC, SIRC, SOSC, SPLL 같은 원천

Divider
→ 원천 frequency를 나눔

Selector/MUX
→ 여러 source 중 하나 선택

Gate
→ clock 전달 자체를 ON/OFF
```

예:

```text
SPLLDIV2
→ divider

PCC[PCS]
→ selector

PCC[CGC]
→ gate
```

---

## 25. Debugger 확인 순서

```text
1. SOSCCFG
2. SOSCCSR[SOSCEN]
3. SOSCCSR[SOSCVLD]
4. SPLLCFG
5. SPLLCSR[SPLLEN]
6. SPLLCSR[SPLLVLD]
7. SPLLDIV
8. RCCR
9. CSR[SCS/DIVxxx]
10. PCC LPIT PCS/CGC
```

문제가 있으면 clock path를 source부터 destination 순서로 추적한다.
