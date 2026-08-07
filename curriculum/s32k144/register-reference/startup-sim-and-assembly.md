---
title: S32K144 Startup, SIM, and Assembly Reference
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
last_verified: 2026-08-07
---
# S32K144 Startup, SIM, and Assembly Reference

이 문서는 **architecture fact와 current-project startup 관찰을 혼합하지 않도록 주의해서 읽어야 한다.** `.thumb`, `.globl`, VTOR 같은 Cortex-M/assembly 개념과 `SIM_CHIPCTL`, `DISRAMRE`, 현재 `startup_cm4.s`에서 관찰한 sequence는 검증 범위가 다르다. 실제 startup source와 현재 RTD Header가 확보되기 전에는 `SIM_CHIPCTL` 절대주소와 retention sequence를 project/source-pending으로 추적한다.

## 1. 현재 startup에서 확인된 코드

```asm
.set VTOR_REG, 0xE000ED08
.set CHIPCTL,  0x40048004
.set DISRAMRE, 0x00300000

.thumb
.thumb_func
.globl Reset_Handler
.globl _start

_start:
Reset_Handler:
```

이 코드는 C peripheral code와 다른 "startup assembly" 계층이지만, MCU Register를 직접 다룬다는 점은 같다.

---

## 2. `.set`

Assembler symbol에 값을 부여한다.

```asm
.set VTOR_REG, 0xE000ED08
```

은 개념적으로:

```text
Assembler symbol VTOR_REG = constant 0xE000ED08
```

이다.

이 자체가 Register write를 수행하는 명령은 아니다.

즉:

```text
.set → 이름과 숫자를 연결
ldr/str 등 → 실제 CPU memory access
```

를 구분한다.

---

## 3. `VTOR_REG`

```asm
.set VTOR_REG, 0xE000ED08
```

여기서 값은:

```text
Vector Table Base가 아니라
SCB VTOR Register의 address
```

이다.

실제 startup 뒤쪽:

```asm
ldr r0, =VTOR_REG
ldr r1, =__RAM_INTERRUPT_START
str r1, [r0]
```

에서 실제 write가 발생한다.

---

## 4. `CHIPCTL = 0x40048004`

`0x40048004`는 현재 startup이 사용하는 **SIM_CHIPCTL absolute register address**다.

Reference Manual의 SIM_CHIPCTL은 SIM Register Block offset `0x04`에 존재한다.

따라서 startup은 C Header를 사용하지 않고 absolute address symbol을 직접 정의한 것이다.

C 코드 식으로 개념 변환하면:

```c
*(volatile uint32_t *)0x40048004u
```

와 같은 대상이다.

---

## 5. SIM은 무엇인가

SIM = System Integration Module.

MCU 전체에서 여러 Module을 통합하기 위한 chip-specific configuration/status 기능을 가진다.

SCG가 "Clock Generator 자체"라면 SIM은 보다 넓은 chip integration option을 가진다.

`SIM_CHIPCTL`에는 예를 들어:

- SRAM retention control
- ADC internal supply monitoring selection
- PDB back-to-back selection
- Trace clock select
- CLKOUT select/divider/enable
- ADC interleave

등이 들어간다.

---

## 6. `DISRAMRE = 0x00300000`

```text
0x00300000
= bit21 + bit20
```

SIM_CHIPCTL:

```text
bit21 → SRAML_RETEN
bit20 → SRAMU_RETEN
```

따라서 `DISRAMRE`는 이 두 field를 한꺼번에 다루기 위한 mask다.

중요:

```text
DISRAMRE 자체는 Register가 아니다.
```

Assembler에서 정의한 **bit mask constant**다.

---

## 7. SRAML_RETEN / SRAMU_RETEN 이름이 헷갈리는 이유

Field 이름만 보면:

```text
RETEN=1 → retention enable
```

처럼 생각하기 쉽다.

그러나 S32K1xx RM의 실제 encoding은:

```text
0 → SRAM contents retained across resets
1 → no SRAM retention
```

이다.

즉 이 field는 이름만 보고 논리를 추측하면 안 되는 좋은 예다.

반드시 Field description의 0/1 encoding을 읽어야 한다.

---

## 8. 왜 startup에서 SRAM retention bit를 만지는가

Functional reset을 넘어 SRAM 내용을 보존하는 기능이 존재하기 때문이다.

Rev.13 설명은 reset 전 retention을 사용할 때 bit를 0으로 하고, reset 후 다시 정상 SRAM access를 허용하기 위해 bit를 1로 복원하는 sequence를 설명한다.

따라서 startup에서 `0x00300000` mask를 사용하는 목적은 일반 부팅에서 SRAM retention 상태를 해제/정상 접근 상태로 돌리는 흐름과 연결될 수 있다.

단, 사용자가 제공한 snippet에는 실제 `CHIPCTL`에 대해 `ORR/BIC/STR`하는 후속 명령이 없으므로 **정확히 어떤 instruction으로 mask를 적용하는지는 전체 startup source에서 확인해야 한다.**

---

## 9. `.thumb`

Assembler에게 이후 code가 Thumb instruction set을 사용한다고 알린다.

Cortex-M4는 Thumb/Thumb-2 instruction을 사용한다.

---

## 10. `.thumb_func`

다음 symbol이 Thumb function entry라는 정보를 assembler/linker에 제공한다.

Handler/function address의 bit0 Thumb state와 연결되는 배경 개념이다.

---

## 11. `.globl`

Symbol을 다른 object file/linker에서도 볼 수 있도록 global symbol로 내보낸다.

```asm
.globl Reset_Handler
.globl _start
```

따라서 linker가 entry/startup symbol로 참조할 수 있다.

---

## 12. `_start`와 `Reset_Handler`

```asm
_start:
Reset_Handler:
```

두 label이 같은 위치에 연속으로 붙어 있으면 같은 entry address를 두 이름으로 가리키는 alias 형태가 된다.

개념:

```text
_start address
= Reset_Handler address
```

이후 실제 startup sequence가 시작된다.

---

## 13. C Register 접근과 Assembly Register 접근 비교

C:

```c
SCB_VTOR_REG = vector_base;
```

Assembly:

```asm
ldr r0, =VTOR_REG
ldr r1, =__RAM_INTERRUPT_START
str r1, [r0]
```

하드웨어 관점에서는 결국 같은 종류의 memory-mapped write다.

```text
Language syntax는 다름
Hardware bus transaction은 동일한 Register access
```

이다.

---

## 14. Startup을 학습해야 하는 이유

`main()` 이전에 이미 다음이 바뀔 수 있다.

- Stack Pointer
- Vector Table 위치
- SRAM retention/access state
- `.data` 복사
- `.bss` zeroing
- FPU/MPU/Cache 설정
- interrupt global mask
- watchdog

따라서 "내 main에서 설정하지 않았는데 Register가 왜 이 값이지?"라는 질문은 startup을 봐야 풀리는 경우가 많다.
