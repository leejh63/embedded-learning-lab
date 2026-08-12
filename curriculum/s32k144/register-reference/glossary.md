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
last_verified: 2026-08-12
---
# Embedded Register and MCU Glossary

Register Reference 전반에서 반복해서 사용하는 일반 용어를 정의한다.
특정 S32K144 Register의 exact bit/field 동작은 해당 Module Reference를 우선한다.

## 기존 공통 용어

### Active-Low
Signal이 Low일 때 기능이 활성인 구조.

### Asserted / Deasserted
활성/비활성 상태를 단순 전압 1/0과 분리해 표현하는 용어.

### Atomic Operation
중간 상태 없이 하나의 단위로 처리되는 연산. `volatile`과 다르다.

### Base Address
Peripheral Register Block이 시작하는 주소.

### Bit / Bit Field / Bit Mask
Register의 단일 bit, 여러 bit의 의미 단위, 선택/조작 mask.

### Bus Master
Bus transaction을 스스로 시작할 수 있는 Hardware 주체. Cortex-M4F CPU와 eDMA가 예다.

### Bus Transfer Error
유효하지 않거나 접근 조건을 만족하지 않은 bus access가 error로 종료되는 현상.

### Capture
특정 Event 시점의 Counter 값을 저장하는 Timer 기능.

### Chain / Channel Linking
Timer 또는 DMA Channel 사이 event/service 연결. Scatter-Gather와 구분한다.

### Clock Domain
같은 Clock을 기준으로 동작하는 Hardware 영역.

### Clock Gate
Clock 전달을 막거나 허용하는 Hardware.

### Clock Source
FIRC/SIRC/SOSC/SPLL/external clock 같은 Clock 원천.

### Compare
Counter가 특정 기준에 도달했을 때 Event를 만드는 기능.

### Control Register
Software가 Hardware 동작을 설정하는 Register.

### Divider / Prescaler
입력 Clock을 나누는 Hardware.

### DMA / eDMA
CPU가 byte/word별 load/store를 직접 수행하지 않아도 Hardware가 transfer를 수행하는 구조.

### DMAMUX
Peripheral DMA Request Source를 eDMA Channel input에 route하는 Multiplexer.

### DSB / ISB
Cortex-M synchronization barrier. 필요한 정확한 위치는 architecture/API 규칙을 따른다.

### Encoding
Register raw field value와 실제 의미의 대응 규칙.

### Exception / IRQ / ISR
CPU exception, Interrupt Request, Interrupt Service Routine.

### Flag / Sticky Flag
Hardware Event/State를 나타내는 bit. Sticky flag는 Software clear 전까지 유지될 수 있다.

### Functional Clock
Peripheral 내부 기능을 구동하는 Clock.

### High-Z / High Impedance
Output driver가 사실상 회로에서 분리된 상태.

### Interface Clock
CPU가 Peripheral Register interface를 접근하는 데 관련된 Clock.

### Lock Bit / Write-Once
설정 변경을 제한하는 field semantic.

### Major Loop / Minor Loop
eDMA의 전체 iteration 단위와 한 Service Request의 transfer 단위.

### Mask Set
같은 Part Number 내부 Silicon Revision 식별정보.

### Memory Map / Memory-Mapped I/O
주소 공간 배치와 Peripheral Register를 CPU address space에서 접근하는 방식.

### Module / Peripheral
MCU 내부 기능 Hardware block.

### MUX / Multiplexer
여러 입력/기능 중 하나를 선택하는 Hardware.

### Offset
Module Base에서 Register까지의 byte 거리.

### Pending / Active / Preemption / Priority
NVIC interrupt state와 scheduling 관련 개념.

### Polling
CPU가 반복적으로 Status/Flag를 읽어 Event를 확인하는 방식.

### Read-after-Write
Peripheral write 이후 read를 이용해 bus/peripheral 반영을 serialization하는 패턴.

### Read-Modify-Write (RMW)
`read → modify → write` 접근. W1C 및 동시성에서 주의한다.

### Register
Software와 Hardware 사이의 설정/상태 interface.

### Reserved
Software가 근거 없이 변경하지 않는 field/address.

### Reset Value
해당 Reset 이후 Register 초기값.

### RO / RW / WO / WORZ
Read Only, Read/Write, Write Only, Write Only Reads Zero.

### W1C / W0C / W1S / W0S / W1T / W0T
Write 값에 따라 clear/set/toggle되는 command/access semantic.
실제 Register가 해당 semantic을 명시한 경우에만 적용한다.

### Read-to-Clear (RC)
Read 자체가 Flag를 clear하는 semantic.

### Scatter-Gather
Major 완료 뒤 같은 DMA Channel의 다음 TCD를 load하는 기능.

### Self-Clearing Bit
Software command 이후 Hardware가 자동으로 0으로 되돌리는 bit.

### Service Request
DMA Channel이 한 Minor Loop를 수행하게 만드는 Software/Hardware request.

### Status Register
Hardware 상태를 Software에 제공하는 Register.

### TCD — Transfer Control Descriptor
DMA Source/Destination address, transfer size, iteration과 control/status descriptor.

### Trigger
Hardware Module 사이 Event를 직접 전달하는 signal/pulse.

### `volatile`
Compiler에 외부 변화 가능성이 있는 memory access임을 알리는 C qualifier.
Atomicity/thread safety를 제공하지 않는다.

### `uintptr_t`
Pointer 값을 손실 없이 담을 수 있도록 정의된 unsigned integer type.

### Vector Table / Vector Index / VTOR
Exception Handler table, entry index, 현재 Vector Table base를 지정하는 SCB Register.

### VCO / PLL Lock / Valid
PLL 내부 oscillator와 목표 Clock 안정화 상태.

### Weak / Strong Symbol
Linker symbol 선택 우선순위.

### Write Buffer
CPU Store와 Peripheral 완료 사이에 write를 buffering할 수 있는 구조.

### Address Modulo
eDMA address를 power-of-two 영역에서 자동 wrap하는 addressing 기능.

### Bandwidth Control (BWC)
eDMA가 intentional stall을 넣어 bus request pressure를 조절하는 기능.

## UART 학습에서 추가된 일반 용어

### Asynchronous Serial
송신기와 수신기가 별도 Clock wire를 공유하지 않고 각자 내부 Clock으로 bit timing을 복원하는 Serial 방식.

### Baud Rate
초당 symbol 수. 현재 binary NRZ UART에서는 line bit rate와 수치상 같게 보일 수 있다.

### Oversampling
UART Receiver가 한 bit time을 내부적으로 더 세밀한 timing으로 관찰하는 구조.
Wire에 추가 bit를 삽입하는 기능이 아니다.

### Resynchronization
Frame 내부의 유효 transition을 이용해 Receiver sampling phase를 보정하는 동작.

### Shift Register
Parallel word와 serial bit stream 사이 변환을 수행하는 Hardware stage.

### Transmit / Receive Data Buffer
TX에서 다음 word가 대기하거나 RX에서 completed word가 Software service를 기다리는 storage.

### Blocking
조건이 만족될 때까지 Caller에게 control을 돌려주지 않는 control-flow 특성.

### Non-blocking Polling
Status를 한 번 확인하고 가능한 작업만 수행한 뒤 즉시 return하는 Polling 방식.

### Overrun
Producer가 새 data를 만들었지만 receive storage가 비워지지 않아 새 data를 보존하지 못하는 상태.

### Hardware FIFO
Peripheral 내부의 multiple-entry queue.

### Watermark
FIFO의 Service Request를 발생시키는 threshold.

### Ring Buffer
고정 배열을 원형으로 재사용하는 Software queue.

### Producer / Consumer
Queue에 data를 넣는 주체와 꺼내는 주체.

### Data Ownership
DATA Register 또는 Buffer를 어느 execution context가 읽고/쓰는지 정하는 책임 경계.

### Queue + Kick
TX Software Queue에 새 data를 publish한 뒤 service interrupt를 다시 활성화하여 송신을 시작하는 패턴.

### Interrupt Storm
Interrupt source가 계속 active인데 source/service 조건을 해결하지 않아 ISR이 반복 진입하는 상태.

### Physical Transmission Complete
Software queue나 TX FIFO가 비었다는 의미가 아니라 마지막 Serial Stop까지 실제 전송이 끝난 상태.

### Peripheral-trigger DMA
Peripheral Event가 DMAMUX/eDMA Hardware Request의 원인이 되는 DMA 방식.

### One-shot DMA / Re-arm
고정 block 완료 후 Hardware Request를 정지시키고 다음 transfer를 위해 descriptor/request state를 다시 준비하는 구조.

### Ping-Pong Buffer
두 영역을 번갈아 DMA와 Application이 소유하여 transfer와 processing을 겹치는 buffering 구조.

### Buffer Ownership
특정 시점에 DMA와 Application 중 누가 buffer를 읽거나 덮어쓸 수 있는지 정의한 protocol.

### Ownership Deadline
DMA가 같은 buffer를 다시 사용하기 전에 Application이 처리를 완료해야 하는 시간 제약.

### End Of Packet (EOP)
Variable-length receive에서 Packet boundary를 나타내는 event/response 개념.

### Idle Framing
일정 시간의 UART line idle gap을 Packet boundary로 사용하는 framing 방식.

## Access Semantic 주의

`W0C`, `W1S`, `W1T` 등은 embedded 분야의 일반 개념을 이해하기 위해 포함한다.

**S32K144의 모든 Register가 이 모든 Access Type을 구현한다는 뜻은 아니다.**

실제 코드를 작성할 때는 항상 해당 MCU Reference Manual의 Register diagram과
Field description을 우선한다.
