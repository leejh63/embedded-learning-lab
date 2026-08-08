---
title: Embedded Register and MCU Glossary
document_type: register-reference
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
scope: generic
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-08
---
# Embedded Register and MCU Glossary

Register Reference 전반에서 사용하는 용어를 짧게 정의한다. 특정 S32K144 Register의 세부 동작은 해당 Module 문서에서 확인하고, 이 파일의 Generic Access Semantic을 개별 Register에 자동 적용하지 않는다.

이 문서는 특정 Register가 아니라 여러 Peripheral에서 반복해서 등장하는 개념을 정리한다.

---

### Active-Low

Signal이 Low일 때 기능이 활성인 구조.

예:

```text
LED pin 0 → ON
LED pin 1 → OFF
```

Signal 이름에 `_b`, `_n`, `#` 등이 붙어 active-low를 나타내기도 한다.

---

### Asserted / Deasserted

"활성 상태/비활성 상태"를 전압 1/0과 분리해서 표현하는 용어.

```text
active-high signal: 1 = asserted
active-low signal:  0 = asserted
```

---

### Atomic Operation

중간 상태 없이 하나의 단위로 처리되는 연산.

`volatile`과 다르다.

GPIO PSOR/PCOR/PTOR 같은 set/clear/toggle command register는 PDOR의 소프트웨어 RMW보다 single register write로 특정 bit를 조작할 수 있어 동시성에 유리하다.

---

### Base Address

Peripheral Register Block이 시작하는 주소.

```text
Register Address = Base + Offset
```

---

### Bit

0 또는 1 하나를 저장/표현하는 최소 단위.

---

### Bit Field

여러 Bit를 묶어 하나의 설정값을 표현하는 영역.

예:

```text
SPLLCFG[MULT] = bits20:16
```

---

### Bit Mask

원하는 Bit만 선택/조작하기 위한 값.

```c
1UL << 15
```

---

### Bus Master

Bus transaction을 스스로 시작할 수 있는 Hardware 주체.

S32K144 학습에서는 Cortex-M4F CPU와 eDMA를 서로 다른 Bus Master 관점으로 구분한다.

---

### Bus Transfer Error

CPU/DMA가 유효하지 않거나 접근 조건을 만족하지 않은 Peripheral address/register를 접근했을 때 bus transaction이 error로 종료되는 현상.

원인 예:

- clock gated peripheral 접근
- reserved address 접근
- RO register write
- 잘못된 access width

---

### Capture

특정 Event 시점의 Counter 값을 저장하는 Timer 기능.

```text
Edge 발생
→ 그 순간 counter value 저장
```

---

### Chain / Chaining

Timer Channel을 연결하여 이전 Channel event를 다음 Channel의 count source로 사용하는 구조.

---

### Channel Linking

DMA Channel의 Minor 또는 Major 완료 조건을 이용해 다른 DMA Channel의 service를 연결하는 기능.

같은 Channel의 TCD를 교체하는 Scatter-Gather와 구분한다.

---

### Clock Domain

같은 Clock을 기준으로 동작하는 하드웨어 영역.

서로 다른 Clock Domain 사이에서는 synchronizer가 필요할 수 있다.

---

### Clock Gate

Clock 신호의 전달을 막거나 허용하는 하드웨어.

```text
Gate off → switching 감소 → 전력 감소
```

Reset과 다르다. Gate를 끈다고 항상 Register 값이 Reset되는 것은 아니다.

---

### Clock Source

Clock의 원천.

예:

- FIRC
- SIRC
- SOSC
- SPLL
- external clock

---

### Compare

Counter가 특정 기준에 도달했을 때 Event를 만드는 Timer 기능.

LPIT periodic mode에서는 timeout이 compare/event 역할을 한다.

---

### Control Register

Software가 Hardware 동작을 설정하는 Register.

---

### Divider / Prescaler

입력 Clock을 나눠 더 낮은 frequency를 만드는 회로.

```text
40 MHz / 4 = 10 MHz
```

Prescaler도 divider의 한 종류로 볼 수 있다.

---

### DMA / eDMA

CPU가 데이터 하나하나를 직접 load/store하지 않아도 Hardware가 memory/peripheral 사이의 Bus transfer를 수행할 수 있게 하는 기능.

eDMA는 NXP MCU에서 사용하는 enhanced DMA controller 명칭이다.

---

### DMAMUX

Peripheral DMA Request Source를 특정 eDMA Channel input으로 route하는 Multiplexer.

데이터 자체를 이동하는 Hardware는 eDMA다.

---

### DSB — Data Synchronization Barrier

이전 memory access가 필요한 수준까지 완료된 뒤 이후 명령이 진행되도록 동기화하는 Cortex-M barrier instruction. Barrier가 필요한 정확한 위치는 architecture/API 요구사항을 확인해야 하며, RAM Vector Table entry write 직후 DSB가 모든 Cortex-M4 구현에서 필수라는 뜻은 아니다.

---

### Encoding

Register raw value와 실제 기능을 대응시키는 표.

예:

```text
MULT raw 24 → 실제 ×40
```

---

### Exception

Cortex-M CPU가 정상 명령 흐름을 중단하고 특별 처리 경로로 들어가는 사건의 총칭.

Interrupt도 Exception의 한 종류다.

---

### Flag

Hardware Event가 발생했음을 기록하는 bit.

많은 Flag는 Software가 clear할 때까지 유지되는 sticky 형태다.

---

### Functional Clock

Peripheral 내부 기능 자체를 구동하는 Clock.

예:

```text
LPIT counter clock
UART baud generator clock
ADC conversion clock
```

---

### High-Z / High Impedance

Output Driver가 사실상 회로에서 분리된 상태.

Pin이 강제로 High/Low를 구동하지 않는다.

---

### Interface Clock

CPU가 Peripheral Register interface를 접근하기 위한 Clock.

Functional Clock과 다를 수 있다.

---

### IRQ

Interrupt Request.

Peripheral이 NVIC에 보내는 interrupt source 번호와 요청.

```text
LPIT0 CH0 → IRQ48
```

---

### ISR

Interrupt Service Routine.

Interrupt가 선택되었을 때 CPU가 실행하는 Handler code.

---

### ISB — Instruction Synchronization Barrier

이후 instruction fetch가 현재 변경된 processor state를 기준으로 진행되도록 pipeline을 동기화한다. 특정 Register write 뒤 ISB가 필요한지는 해당 architecture/API 규칙을 따르며, 단순 vector entry write와 자동으로 같은 의미가 아니다.

---

### Lock Bit

특정 Register를 이후 write 불가능하게 잠그는 field.

일부 Lock은 reset 전까지 해제할 수 없다.

---

### Major Loop

TCD의 iteration count에 따라 여러 Minor Loop가 반복되어 하나의 DMA 작업 단위를 이루는 구조.

---

### Mask Set

같은 MCU Part Number 안에서도 Silicon Revision을 구분하는 식별 정보.

Errata 적용 여부를 판단할 때 중요하다.

---

### Memory Map

MCU의 Flash, SRAM, Peripheral, Core Register 등이 어느 주소에 배치되어 있는지 정의한 지도.

---

### Memory-Mapped I/O

Peripheral Register를 CPU memory address space에 배치하여 load/store 명령으로 접근하는 방식.

---

### Minor Loop

DMA Service Request 한 번에 `NBYTES`만큼 처리하는 Hardware transfer 단위.

CPU의 C `for` loop가 아니다.

---

### Module / Peripheral

MCU 내부에서 특정 기능을 수행하는 하드웨어 블록.

예:

```text
SCG, PCC, LPIT, GPIO, ADC, UART, CAN
```

---

### MUX / Multiplexer

여러 입력 중 하나를 선택하는 Digital selector.

예:

```text
PCC PCS → 어떤 functional clock을 peripheral에 연결할지 선택
PORT MUX → Pad를 GPIO/UART/SPI 등 어느 기능에 연결할지 선택
```

---

### Offset

Module Base에서 해당 Register까지 떨어진 byte 거리.

---

### Pending

IRQ가 발생했지만 아직 CPU가 처리하지 않았거나 처리 조건을 기다리는 NVIC 상태.

---

### Active

현재 해당 IRQ Handler가 실제 실행 중인 NVIC 상태.

---

### Polling

CPU가 반복적으로 Status/Flag Register를 읽어 Event 발생 여부를 확인하는 방식.

---

### Preemption

더 높은 urgency의 Interrupt가 현재 실행 중인 낮은 urgency ISR을 중간에 중단하고 먼저 실행하는 것.

---

### Priority

여러 Interrupt가 동시에 처리 후보가 되었을 때 순서를 정하는 값.

Cortex-M에서는 일반적으로 숫자가 작을수록 높은 urgency다.

---

### Read-after-Write

Peripheral write 뒤에 해당 Register를 read하여 write가 실제 bus/peripheral까지 반영되도록 serialization하는 패턴.

---

### Read-Modify-Write (RMW)

```c
REG |= MASK;
```

처럼:

```text
read → modify → write
```

3단계로 이루어진 접근.

W1C/Register concurrency에서 위험할 수 있다.

---

### Register

Software와 Hardware 사이의 설정/상태 인터페이스.

일반 SRAM 변수와 달리 read/write 자체가 Hardware Event를 만들 수 있다.

---

### Reserved

Software가 임의로 변경하면 안 되는 register/field/address.

Default/reset value를 유지한다.

---

### Reset Value

해당 Reset이 발생한 뒤 Register가 갖는 초기값.

POR only field인지 functional reset field인지 구분해야 한다.

---

### RO — Read Only

Software read만 허용.

---

### RW — Read/Write

Software read/write 가능.

단 configuration timing/clock/lock 제약은 별도로 확인해야 한다.

---

### WO — Write Only

Software write용. Read 의미는 구현별로 다르다.

---

### WORZ — Write Only, Reads Zero

NXP Register map에서 사용되는 표현.

Write command를 보내고 read하면 0으로 보이는 유형.

GPIO PSOR/PCOR/PTOR, LPIT CLRTEN, eDMA command register 이해에 중요하다.

---

### W1C — Write One to Clear

```text
write 1 → clear
write 0 → no effect
```

대표:

```text
LPIT MSR[TIF]
```

---

### W0C — Write Zero to Clear

Generic MCU register semantic.

```text
write 0 → clear
write 1 → no effect
```

실제 Register 문서에 명시된 경우에만 적용한다.

---

### W1S — Write One to Set

Generic semantic.

```text
write 1 → set
write 0 → no effect
```

NVIC ISER나 GPIO PSOR 같은 command 동작을 이해하는 데 유사한 개념이다.

---

### W0S — Write Zero to Set

Generic semantic.

```text
write 0 → set
write 1 → no effect
```

---

### W1T — Write One to Toggle

Generic semantic.

```text
write 1 → toggle
write 0 → no effect
```

GPIO PTOR가 대표적으로 이 동작과 유사하다.

---

### W0T — Write Zero to Toggle

Generic semantic.

```text
write 0 → toggle
write 1 → no effect
```

---

### Read-to-Clear (RC)

Read 자체가 Flag를 clear하는 Register/Field 유형.

Debugger auto-read가 상태를 바꿀 수 있어 주의한다.

---

### Scatter-Gather

현재 DMA Channel의 Major Loop 완료 뒤 SRAM에 준비된 다음 TCD를 가져와 **같은 Channel의 작업 descriptor를 교체**하는 기능.

다른 Channel을 시작하는 Channel Linking과 구분한다.

---

### Self-Clearing Bit

Software가 1을 써 command를 시작한 뒤 Hardware가 자동으로 0으로 되돌리는 bit.

Reset/Start command에서 흔하다.

---

### Service Request

DMA Channel이 한 번의 Minor Loop를 수행하도록 만드는 실행 요청.

Software command 또는 Peripheral Hardware Request가 원인이 될 수 있다.

---

### Sticky Flag

Event가 잠깐 사라져도 Software가 clear할 때까지 1로 남는 Flag.

---

### Status Register

Hardware의 현재 상태를 Software에 제공.

---

### TCD — Transfer Control Descriptor

DMA Channel의 Source/Destination address, offset, transfer size, byte count, iteration count와 control/status를 묶은 작업 descriptor.

---

### Trigger

Hardware Module 사이에서 Event를 직접 전달하는 signal/pulse.

CPU가 중간에 Register를 쓰지 않아도 Peripheral-to-Peripheral 동작을 연결할 수 있다.

---

### `volatile`

Compiler 최적화 관점에서 외부 변화 가능성이 있는 memory access를 실제로 수행하도록 하는 C qualifier.

Atomicity나 thread safety를 제공하지 않는다.

---

### `uintptr_t`

Pointer 값을 손실 없이 담을 수 있도록 정의된 unsigned integer type.

Pointer ↔ integer address 변환이 필요할 때 사용한다.

---

### Vector Table

Exception/IRQ별 Handler entry address를 저장한 table.

---

### Vector Index

Vector Table 안에서 몇 번째 entry인지 나타내는 번호.

External IRQ n은 일반적으로:

```text
vector index = 16 + n
```

---

### VTOR

Vector Table Offset Register.

현재 Vector Table base address를 CPU에 알려주는 SCB Register.

---

### VCO

Voltage Controlled Oscillator.

PLL 내부에서 feedback loop에 의해 목표 frequency로 조정되는 oscillator.

---

### PLL Lock / Valid

PLL을 Enable했다고 바로 안정된 Clock인 것은 아니다.

Lock/Valid 상태는 feedback loop가 목표 조건에 도달했음을 나타낸다.

---

### Weak / Strong Symbol

Linker symbol 우선순위 개념.

Weak default handler와 application strong handler가 같은 symbol 이름으로 연결될 때 strong 정의가 선택될 수 있다.

단 Vector Table이 그 symbol을 실제로 참조해야 의미가 있다.

---

### Write Buffer

CPU가 Store 명령을 수행할 때 Peripheral이 완전히 완료될 때까지 항상 pipeline 전체를 멈추지 않고 write를 buffering할 수 있는 구조.

ISR exit 직전 Flag clear 등에 read-after-write가 필요한 이유 중 하나다.

---

### Write-Once

Reset 후 한 번만 변경 가능한 field.

WDOG safety configuration처럼 우발적 재설정을 방지할 때 사용한다.

---

### Address Modulo

DMA Address Generator가 power-of-two 크기의 주소 영역 안에서 Source 또는 Destination address를 자동 wrap하도록 지원하는 addressing 기능.

Queue의 head/tail/full/empty 정책까지 관리하는 기능은 아니다.

---

### Bandwidth Control (BWC)

eDMA가 Bus transaction 사이에 intentional stall을 넣어 Bus request pressure를 조절하는 기능.

정확한 stall cycle Encoding은 해당 MCU Reference Manual에서 확인한다.

---

## Access Semantic 주의

`W0C`, `W1S`, `W1T` 등은 embedded 분야의 일반 개념을 이해하기 위해 포함했다.

**S32K144의 모든 Register가 이 모든 Access Type을 구현한다는 뜻은 아니다.**

실제 코드를 작성할 때는 항상 해당 MCU Reference Manual의 Register diagram과 Field description을 우선한다.
