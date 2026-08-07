---
title: S32K144 Register Access Fundamentals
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
# S32K144 Register Access Fundamentals

이 문서는 S32K144 코드를 읽기 위한 MMIO와 C Register 접근 문법의 기준 설명이다. 특정 Peripheral 동작 설명보다 `IP_SCG->SPLLCFG`, mask/shift, Access Type, RMW를 정확히 해석하는 데 초점을 둔다.

> `0x2000_xxxx`, `0x400x_xxxx`, `0xE000_xxxx`와 같은 주소 예시는 대표적인 Cortex-M/S32K144 학습 예시다. 정확한 주소는 S32K144 Memory Map과 해당 Register Block 정의를 확인한다.

### 1. 레지스터는 무엇인가

MCU의 Peripheral은 CPU와 분리된 하드웨어 블록이다.

예를 들어 SCG는 Clock을 만들고, LPIT는 Counter를 감소시키며, GPIO는 Pin 출력 상태를 보관한다.

CPU가 이 하드웨어에게 명령을 전달하거나 상태를 읽기 위해 **Register**를 사용한다.

```text
CPU
 │
 │ Address/Data Bus
 ▼
Peripheral Register
 │
 ▼
Hardware Logic
```

Register는 일반 SRAM 변수처럼 보일 수 있지만 본질적으로 다르다.

```c
normal_variable = 1u;
IP_LPIT0->MCR = 1u;
```

두 문장 모두 C에서는 대입이지만:

- `normal_variable` → RAM의 저장 공간에 값 저장
- `IP_LPIT0->MCR` → Peripheral Bus를 통해 LPIT 하드웨어 Register에 write

이다.

---

## 2. Memory-Mapped I/O

S32K144는 Peripheral Register를 CPU의 Memory Address Space 안에 배치한다.

CPU 입장에서는 다음 둘 모두 "주소"다.

```text
SRAM address
Peripheral register address
```

그러나 해당 주소를 해석하는 하드웨어가 다르다.

```text
0x2000_xxxx 계열 → SRAM 영역
0x400x_xxxx 계열 → NXP peripheral 영역
0xE000_xxxx 계열 → Cortex-M processor-local PPB/SCS 영역
```

따라서 CPU가 특정 Peripheral 주소에 Store 명령을 실행하면 실제로는 주변장치 Register가 변경된다.

---

## 3. Base Address + Offset

Peripheral Module은 보통 하나의 연속된 Register Block을 가진다.

개념:

```text
SCG Base
  + 0x000 → VERID
  + 0x004 → PARAM
  + 0x010 → CSR
  + 0x014 → RCCR
  ...
  + 0x600 → SPLLCSR
  + 0x604 → SPLLDIV
  + 0x608 → SPLLCFG
```

Register 주소는 다음처럼 만들어진다.

```text
Register Address = Module Base Address + Register Offset
```

따라서 `SPLLCFG`라는 이름은 단순 변수명이 아니라 **SCG Register Block 안에서 특정 Offset을 가진 하드웨어 Register**를 표현한다.

---

## 4. `IP_SCG->SPLLCFG`를 C 문법으로 분해

```c
IP_SCG->SPLLCFG
```

### 4.1 `IP_SCG`

현재 RTD Header가 제공하는 **SCG Peripheral Register Block 접근 Symbol**이다.

일반적인 NXP Header는 다음 형태를 사용한다.

```c
#define IP_XXX_BASE   (...)
#define IP_XXX        ((XXX_Type *)IP_XXX_BASE)
```

실제 현재 프로젝트의 `S32K144_SCG.h` Macro 원문은 아직 이 문서 입력 자료에 포함되지 않았으므로 정확한 typedef/base macro 정의는 추측하지 않는다.

확정 가능한 것은 현재 코드에서:

```c
IP_SCG->SPLLCFG
```

가 RTD Header가 정의한 SCG Register Block을 직접 접근한다는 점이다.

### 4.2 `->`

C의 구조체 포인터 멤버 접근 연산자다.

```c
pointer->member
```

는 개념적으로:

```c
(*pointer).member
```

와 같다.

따라서:

```c
IP_SCG->SPLLCFG
```

는:

```text
IP_SCG가 가리키는 SCG Register 구조체에서
SPLLCFG member 위치에 접근
```

이라는 의미다.

### 4.3 `SPLLCFG`

System PLL Configuration Register.

SCG 내부의 System PLL 배율과 입력 분주 조건을 설정하는 Register다.

---

## 5. `IP_SCG->SPLLCFG = 0x00180000u;` 전체 의미

```c
IP_SCG->SPLLCFG = 0x00180000u;
```

한 줄을 계층별로 분해하면:

```text
[C Language]
IP_SCG pointer의 SPLLCFG member에 unsigned value 대입

        ↓

[Compiler]
Memory-mapped peripheral address에 32-bit Store 생성

        ↓

[Bus]
CPU/System bus → Peripheral bridge → SCG register access

        ↓

[Register]
SPLLCFG = 0x00180000

        ↓

[Fields]
MULT   = 24
PREDIV = 0

        ↓

[Hardware meaning]
PLL reference /1
PLL multiplier ×40

        ↓

[Clock]
8 MHz /1 ×40 = VCO 320 MHz
SPLL_CLK = VCO /2 = 160 MHz
```

---

## 6. 숫자 Literal: `0x00180000u`

### 6.1 `0x`

Hexadecimal, 즉 16진수 표기다.

```text
0x0  = 0
0x9  = 9
0xA  = 10
0xF  = 15
0x10 = 16
```

32-bit Register는 16진수 8자리로 표현하면 Bit 위치를 보기 쉽다.

```text
0x00180000
```

### 6.2 `u`

C integer literal suffix의 `unsigned` 의미다.

```c
0x00180000u
```

는 부호 없는 정수 상수로 취급하도록 명시한다.

Bit 연산에서는 signed 정수의 부호 확장/shift 문제를 줄이기 위해 unsigned를 명확히 하는 것이 일반적이다.

### 6.3 `UL`

```c
1UL << 15
```

- `U`: unsigned
- `L`: long

현재 ARM 32-bit 환경에서는 bit mask를 만들 때 자주 사용한다.

---

## 7. Bit, Field, Mask, Shift

### 7.1 Bit

Register의 가장 작은 0/1 단위.

```text
bit 0
bit 1
...
bit 31
```

### 7.2 Field

여러 Bit가 하나의 값을 표현하면 Field라고 한다.

예:

```text
SPLLCFG[MULT] = bits 20:16
```

즉 5-bit field다.

### 7.3 Mask

특정 Bit/Field만 선택하는 값.

예:

```text
bits 20:16 mask = 0x001F0000
```

사용:

```c
mult_raw = (reg & 0x001F0000u) >> 16;
```

### 7.4 Shift

Field를 LSB 쪽으로 이동해 사람이 사용하는 숫자로 변환한다.

```text
0x00180000 >> 16 = 0x18 = 24
```

---

## 8. Field Value와 실제 의미가 항상 같은 것은 아니다 — Encoding

`MULT=24`가 "24배"라는 뜻은 아니다.

SPLLCFG의 MULT Encoding은:

```text
Field 0  → ×16
Field 1  → ×17
...
Field 24 → ×40
...
Field 31 → ×47
```

즉:

```text
실제 배율 = MULT field + 16
```

하드웨어 Register에는 제한된 Bit 수로 여러 실제 동작을 표현해야 하므로 이런 Encoding이 매우 흔하다.

다른 예:

```text
PREDIV field 0 → /1
PREDIV field 1 → /2
...
```

따라서 Register를 볼 때는:

```text
Field raw value ≠ 반드시 실제 물리 값
```

임을 항상 기억한다.

---

## 9. Access Type — Register를 일반 변수처럼 쓰면 안 되는 이유

### 9.1 `RW`

Read/Write.

일반적으로 값을 읽고 쓸 수 있다.

하지만 RW라고 해서 아무 때나 아무 값이나 써도 된다는 뜻은 아니다.

예:

- Enable 중 변경 금지
- 32-bit access만 허용
- 특정 Clock이 켜져 있어야 함
- Reserved bit 보존 필요

같은 조건이 따로 존재할 수 있다.

### 9.2 `RO`

Read Only.

하드웨어가 상태를 제공하며 Software는 읽기만 한다.

예:

```text
LPIT CVAL
PCC INUSE
```

### 9.3 `WO`

Write Only.

Software가 명령을 보내는 데 사용하며 read 결과는 의미 없거나 정의가 별도로 존재한다.

### 9.4 `WORZ`

NXP 문서에서 볼 수 있는 **Write Only, Reads Zero** 형태.

대표적으로 GPIO:

```text
PSOR
PCOR
PTOR
```

이 Register들은 PDOR의 상태를 직접 저장하는 별도 출력 latch라기보다 **set/clear/toggle command interface**로 이해하는 것이 좋다.

```c
IP_PTD->PTOR = BLUE_LED_MASK;
```

은 "PTOR의 bit를 1로 저장"하는 의미보다:

```text
해당 bit 위치의 PDOR 상태를 Toggle하라는 command
```

에 가깝다.

### 9.5 `W1C`

Write One to Clear.

```text
0 write → 변화 없음
1 write → 해당 flag clear
```

예:

```text
LPIT MSR[TIF0]
```

따라서:

```c
IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;
```

처럼 지울 대상만 1로 써야 한다.

### 9.6 `W0C`

Write Zero to Clear.

Generic register semantic이다.

```text
0 write → clear
1 write → 변화 없음
```

S32K144의 모든 Register가 이 형식을 쓰는 것은 아니다. 실제 Register Manual에 `W0C`가 명시된 경우에만 적용한다.

### 9.7 `W1S`

Write One to Set.

```text
1 write → set
0 write → 변화 없음
```

NVIC ISER, GPIO PSOR 같은 command Register는 개념적으로 이 패턴과 유사하다. 단 실제 문서의 Access Type 표기를 우선한다.

### 9.8 `W1T`

Write One to Toggle.

```text
1 write → 상태 반전
0 write → 변화 없음
```

GPIO PTOR의 동작을 이해할 때 유용한 일반 개념이다.

### 9.9 RC / Read-to-Clear

읽는 순간 Flag가 Clear되는 형태.

이런 Register는 Debugger Watch가 계속 읽기만 해도 상태를 바꿀 수 있으므로 특히 위험하다.

실제 S32K144 Register가 RC인지 여부는 해당 Field 설명을 반드시 확인한다.

---

## 10. Read-Modify-Write(RMW)

다음 코드는 한 번의 write가 아니다.

```c
REG |= MASK;
```

실제 의미:

```text
1. REG read
2. 읽은 값 OR MASK
3. 결과를 REG write
```

즉 **Read-Modify-Write**다.

```c
REG &= ~MASK;
```

도 동일하다.

### 10.1 왜 문제가 되는가

#### W1C에서 문제

```text
현재 MSR = TIF1=1, TIF0=1
```

```c
MSR |= TIF0_MASK;
```

하면 read 값에 이미 TIF1=1이 포함되고, 다시 1로 write되므로 TIF1까지 clear될 수 있다.

#### 동시성에서 문제

CPU가 read한 후 write하기 전에 ISR/DMA/다른 core가 같은 Register를 변경하면 그 변경을 덮어쓸 수 있다.

### 10.2 RMW가 적절한 경우

일반 RW configuration Register에서 다른 Field 값을 보존하면서 한 Field만 바꿀 때 사용할 수 있다.

단:

- W1C 혼합 field가 있는가?
- Reserved bit가 있는가?
- Hardware가 동시에 값을 바꾸는가?
- Register가 command 방식인가?

를 확인해야 한다.

---

## 11. `volatile`

Peripheral Register pointer와 ISR 공유 변수에 자주 사용한다.

```c
volatile uint32_t g_lpitCh0IrqCount;
```

핵심 의미:

> Compiler가 "이 값은 외부 요인으로 바뀔 수 있다"고 보고 실제 memory access를 함부로 제거/캐시하지 않도록 한다.

그러나 `volatile`은 다음을 보장하지 않는다.

- atomic operation
- interrupt exclusion
- race condition 방지
- CPU memory barrier
- thread safety

즉:

```text
volatile ≠ lock
volatile ≠ atomic
volatile ≠ memory barrier
```

이다.

---

## 12. Reserved Bit

Reserved는 "현재 사용 안 하니 아무 값이나 써도 되는 bit"가 아니다.

보통 다음 원칙을 따른다.

```text
Reserved bit → 문서가 요구하는 reset/default value 유지
```

왜냐하면:

- 다른 silicon revision에서 기능이 존재할 수 있음
- 내부 테스트 기능일 수 있음
- 잘못 쓰면 transfer error/undefined behavior 가능
- 향후 호환성을 깨뜨릴 수 있음

따라서 raw hex 값을 사용할 때는 Reserved Bit가 의도치 않게 1이 되지 않는지 반드시 확인한다.

---

## 13. Reset Value

Reset 직후 Hardware가 Register에 제공하는 초기값.

예:

```text
LPIT MCR reset = 0x00000000
```

Reset Value가 중요한 이유:

- raw write에서 생략한 field가 실제로 어떤 상태가 되는지 판단
- 초기화 코드가 필요한지 판단
- debugger에서 startup 전/후 값 비교

단, 모든 reset 종류가 같은 field를 초기화하는 것은 아니다.

```text
POR only reset
Functional reset
Software reset
Peripheral reset
```

처럼 범위가 다를 수 있다.

---

## 14. Control / Status / Flag / Command Register 구분

### Control Register

Hardware 동작 방식을 설정.

예:

```text
SCG_RCC​R
LPIT_MCR
LPIT_TCTRL
```

### Status Register

현재 Hardware 상태를 보고.

예:

```text
SCG_CSR
LPIT_CVAL
```

### Flag Register

특정 Event가 발생했음을 기록.

예:

```text
LPIT_MSR[TIF0]
```

Flag는 Event가 지나간 뒤에도 Software가 처리할 때까지 남는 **sticky 상태**인 경우가 많다.

### Command Register

특정 행동을 요청.

예:

```text
GPIO PSOR/PCOR/PTOR
NVIC ISER/ICPR
LPIT SETTEN/CLRTEN
```

이런 Register는 일반 RAM 변수처럼 readback 값을 해석하면 안 된다.

---

## 15. 같은 숫자라도 Register가 다르면 의미가 완전히 다르다

```c
IP_LPIT0->MCR = 0x00000001u;
IP_LPIT0->MIER = 0x00000001u;
IP_LPIT0->TMR[0].TCTRL = 0x00000001u;
```

세 줄 모두 `1`을 쓰지만:

```text
MCR bit0   → M_CEN: LPIT module clock enable
MIER bit0  → TIE0: CH0 interrupt generation enable
TCTRL bit0 → T_EN: CH0 counter enable
```

이다.

따라서 raw value를 외우면 안 되고 **Register layout과 함께** 봐야 한다.

---

## 16. Array 형태 Register

### 16.1 `PCCn[index]`

```c
IP_PCC->PCCn[PCC_PORTD_INDEX]
```

PCC가 많은 Peripheral의 동일 형식 Register를 배열로 제공하기 때문에 Header가 배열 형태로 표현한다.

`PCC_PORTD_INDEX`는:

```text
PORTD가 PCC 배열에서 몇 번째 slot인지 나타내는 Header 상수
```

이다.

Pin 번호나 IRQ 번호와는 아무 관련이 없다.

### 16.2 `TMR[0]`

```c
IP_LPIT0->TMR[0].TVAL
```

LPIT Channel별 Register group을 배열/구조체로 표현한 것이다.

```text
TMR[0] → Channel 0
TMR[1] → Channel 1
...
```

---

## 17. Interface Clock과 Functional Clock

Peripheral에는 두 종류의 Clock이 존재할 수 있다.

```text
Interface Clock
= CPU가 Peripheral Register에 접근하기 위한 clock

Functional Clock
= Peripheral 내부 기능 자체가 동작하는 clock
```

LPIT 예:

```text
BUS/SYS 영역
    ↓ PCC CGC
LPIT Register Interface

SPLLDIV2 40 MHz
    ↓ PCC PCS
LPIT Counter Functional Clock
```

이 둘을 구분하지 않으면 "Register는 읽히는데 Timer가 안 돈다" 같은 문제를 이해하기 어렵다.

---

## 18. Read-after-Write

Peripheral write는 CPU pipeline/write buffer 때문에 실제 Peripheral까지 완전히 반영되기 전에 다음 명령으로 진행될 수 있다.

S32K1xx RM은 ISR 종료, mode 변경, function configuration 같은 경우:

```text
1. Peripheral register write
2. 같은 register read
3. 다음 동작
```

순서를 사용하여 serialization을 보장하라고 설명한다.

현재 ISR:

```c
IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;
(void)IP_LPIT0->MSR;
```

두 번째 줄은 읽은 값을 사용할 목적이 아니라 **실제 read transaction 자체**가 목적이다.

---

## 19. Debugger에서 Register를 볼 때의 원칙

Debugger Register View의 숫자를 볼 때 다음 순서로 해석한다.

```text
1. 어느 Module인가?
2. 어느 Register인가?
3. Access Type은 무엇인가?
4. Reset Value는 무엇인가?
5. Field 위치는 어디인가?
6. 현재 raw value를 Field별로 decode
7. Control 값인가 Status 값인가?
8. Debugger read 자체가 상태에 영향을 주는 Register인가?
```

특히 W1C, RC, FIFO Data Register는 Debugger의 자동 read가 영향을 줄 수 있으므로 주의한다.
