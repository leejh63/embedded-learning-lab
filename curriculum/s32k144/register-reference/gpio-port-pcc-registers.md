---
title: S32K144 GPIO, PORT, and PCC Register Reference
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
# S32K144 GPIO, PORT, and PCC Register Reference

GPIO/PORT/PCC의 Register와 Field를 빠르게 조회하기 위한 문서다. Pad의 전기적 동작, Active-Low 회로, debounce 등 장문의 원리 설명은 [GPIO Pin Control과 Register 구조](../gpio/gpio-registers-and-pin-control.md)를 정본으로 사용한다.

## 1. 먼저 세 모듈을 구분한다

GPIO 핀 하나를 사용해도 실제로는 여러 하드웨어 블록이 관여한다.

```text
PCC
 │ Clock Gate
 ▼
PORT
 │ MUX / Pull / Filter / Interrupt 설정
 ▼
Pad
 │ 실제 외부 핀
 ▼
GPIO
   Direction / Input / Output Data
```

### PORT

Pin 자체의 기능 선택과 Pad 설정 담당.

예:

- GPIO로 쓸지
- UART/SPI/FTM 등 Alternate Function으로 쓸지
- Pull-up/down
- Passive Filter
- Pin interrupt condition

### GPIO

Pin이 GPIO로 선택된 뒤 실제 Digital Input/Output Data를 처리.

예:

- Input/Output 방향
- Pin 입력 읽기
- Output 값 set/clear/toggle

### PCC

PORT 등 Peripheral의 Interface Clock Gate를 관리.

---

## 2. 현재 RTD Symbol

Cookbook과 현재 RTD는 이름이 다르다.

| Cookbook | 현재 RTD 코드 | 의미 |
|---|---|---|
| `PCC` | `IP_PCC` | PCC Register Block |
| `PORTC` | `IP_PORTC` | PORT C Register Block |
| `PORTD` | `IP_PORTD` | PORT D Register Block |
| `PTC` | `IP_PTC` | GPIO Port C Register Block |
| `PTD` | `IP_PTD` | GPIO Port D Register Block |

현재 `IP_` 이름은 Driver 함수가 아니라 **RTD Register Definition Header Symbol**이다.

---

## 3. GPIO Register Map

S32K14x의 GPIO는 `0x400F_F000` 기준으로 Port별 0x40 byte 간격을 사용한다.

| Port | Base |
|---|---:|
| GPIOA | `0x400F_F000` |
| GPIOB | `0x400F_F040` |
| GPIOC | `0x400F_F080` |
| GPIOD | `0x400F_F0C0` |
| GPIOE | `0x400F_F100` |

각 Port 내부 핵심 Register:

| Offset | Register | Access | 역할 |
|---:|---|---|---|
| `0x00` | `PDOR` | RW | Output latch 전체 값 |
| `0x04` | `PSOR` | WORZ | 해당 output bit Set |
| `0x08` | `PCOR` | WORZ | 해당 output bit Clear |
| `0x0C` | `PTOR` | WORZ | 해당 output bit Toggle |
| `0x10` | `PDIR` | RO | 현재 Pin 입력 상태 |
| `0x14` | `PDDR` | RW | Input/Output 방향 |
| `0x18` | `PIDR` | RW | Input path disable |

---

## 4. PDDR — Port Data Direction Register

```c
IP_PTD->PDDR |= BLUE_LED_MASK;
```

PDDR는 bit 하나가 pin 하나에 대응한다.

```text
PDDR[n] = 0 → GPIO input
PDDR[n] = 1 → GPIO output
```

Blue LED PTD0:

```text
BLUE_LED_MASK = 1UL << 0 = 0x00000001
```

따라서:

```c
IP_PTD->PDDR |= 0x00000001u;
```

는 기존 다른 pin direction을 유지하면서 PTD0만 output으로 설정하는 RMW다.

#### 왜 PDDR만 설정하면 부족한가

Pin MUX가 GPIO가 아니면 GPIO output driver가 실제 Pad에 연결되지 않는다.

따라서:

```text
PORT PCR[MUX] = GPIO
        +
GPIO PDDR = Output
```

두 조건이 필요하다.

---

## 5. PDIR — Port Data Input Register

```c
input_state = IP_PTC->PDIR;
```

현재 Pad에서 Digital Input Receiver를 통해 들어온 상태를 읽는다.

```text
PDIR[n] = 0 → logic low
PDIR[n] = 1 → logic high
```

SW2 PTC12:

```c
if ((IP_PTC->PDIR & (1UL << 12)) != 0u)
```

은 PTC12 입력 bit만 mask하여 읽는 코드다.

중요:

- `PDIR=1`이 항상 "5 V"를 의미하지 않는다.
- 실제 pin voltage가 Data Sheet의 input high threshold를 넘었다는 Digital 판정 결과다.

---

## 6. PDOR — Port Data Output Register

GPIO output으로 설정된 pin에 내보낼 logic 값을 저장한다.

```text
PDOR[n] = 0 → output driver가 logic 0 요청
PDOR[n] = 1 → output driver가 logic 1 요청
```

하지만 실습에서는 PDOR 전체를 직접 RMW하기보다 PSOR/PCOR/PTOR를 주로 사용한다.

---

## 7. PSOR / PCOR / PTOR

### 7.1 PSOR — Port Set Output Register

```c
IP_PTD->PSOR = BLUE_LED_MASK;
```

동작:

```text
write 0 → 해당 PDOR bit 변화 없음
write 1 → 해당 PDOR bit = 1
```

### 7.2 PCOR — Port Clear Output Register

```c
IP_PTD->PCOR = BLUE_LED_MASK;
```

동작:

```text
write 0 → 변화 없음
write 1 → 해당 PDOR bit = 0
```

### 7.3 PTOR — Port Toggle Output Register

```c
IP_PTD->PTOR = BLUE_LED_MASK;
```

동작:

```text
write 0 → 변화 없음
write 1 → 해당 PDOR bit 반전
```

### 7.4 왜 `=`를 쓰는가

잘못된 습관:

```c
IP_PTD->PTOR |= BLUE_LED_MASK;
```

PTOR는 상태를 보관하는 일반 RW Register가 아니라 command 형태다. 따라서 읽고 OR한 뒤 다시 쓰는 RMW는 불필요하다.

의도가 명확한 형태:

```c
IP_PTD->PTOR = BLUE_LED_MASK;
```

---

## 8. Active-Low LED

EVB RGB LED는 Active-Low다.

```text
PTD0 = 0 → LED current path 형성 → Blue ON
PTD0 = 1 → LED OFF
```

따라서 GPIO 명령과 LED 상태는 반대다.

```text
PSOR → PDOR=1 → LED OFF
PCOR → PDOR=0 → LED ON
PTOR → ON/OFF 반전
```

"Set register에 1을 썼는데 LED가 꺼졌다"는 것은 GPIO 오류가 아니라 회로가 Active-Low이기 때문이다.

---

## 9. PORT_PCRn — Pin Control Register

현재 코드 예:

```c
IP_PORTC->PCR[12] = 0x00000110u;
IP_PORTD->PCR[0]  = 0x00000100u;
```

주요 Field:

| Bit | Field | 역할 |
|---:|---|---|
| 24 | `ISF` | Interrupt Status Flag, W1C |
| 19:16 | `IRQC` | Pin interrupt / DMA 조건 |
| 15 | `LK` | Pin configuration lock |
| 10:8 | `MUX` | Pin function 선택 |
| 6 | `DSE` | Drive Strength 설정 |
| 4 | `PFE` | Passive Input Filter |
| 1 | `PE` | Internal Pull Enable |
| 0 | `PS` | Pull Select |

현재 RTD Header는 `PORT_PCR_MUX(1u)` 같은 Macro를 제공한다.

---

## 10. MUX

```text
MUX = 000 → ALT0 / Disabled 또는 Analog path
MUX = 001 → ALT1 / GPIO
MUX = 010~111 → Pin별 alternate peripheral function
```

중요:

`MUX=2`가 모든 Pin에서 UART라는 뜻이 아니다.

```text
ALT2의 실제 기능은 pin별 Signal Multiplexing Table에서 확인
```

해야 한다.

---

## 11. `0x00000100` Decode

```text
0x00000100 = bit 8 = 1
```

MUX field가 bits10:8이므로:

```text
MUX = 001b = ALT1 = GPIO
```

나머지 현재 관련 field는 0이다.

즉 PTD0 출력 예에서는:

```text
GPIO function 선택
Passive Filter off
Internal Pull off
Pin interrupt off
```

이다.

---

## 12. `0x00000110` Decode

```text
0x00000110
= 0x100 + 0x10
```

따라서:

```text
MUX[10:8] = 001 → GPIO
PFE[4]    = 1   → Passive Filter enable
```

SW2/SW3 입력에 사용했다.

---

## 13. PFE — Passive Filter Enable

Digital input 앞에서 매우 짧은 noise/glitch를 완화하는 Pad-side filter 기능이다.

```text
Pin waveform
   ↓
Passive Filter
   ↓
Input Receiver / Synchronizer
   ↓
PDIR
```

중요:

- PFE가 기계식 버튼 debounce 전체를 해결한다고 보면 안 된다.
- 수 ms 단위의 switch bounce는 Software debounce가 별도로 필요하다.
- 정확한 제거 가능한 pulse width는 해당 device 문서/전기 사양을 확인해야 한다.

---

## 14. PE / PS — Internal Pull

```text
PE = 0 → internal pull disabled
PE = 1 → internal pull enabled
```

PE=1일 때:

```text
PS = 0 → pull-down
PS = 1 → pull-up
```

외부 resistor가 이미 회로에 존재하는 경우 내부 Pull이 필요하지 않을 수 있다.

Pull은 떠 있는 input을 기본 logic level로 정하는 약한 bias 역할이다.

---

## 15. DSE — Drive Strength

Output driver의 구동 강도 선택과 관련된다.

잘못 이해하면 안 되는 점:

```text
DSE=1 → 원하는 만큼 큰 전류를 흘려도 된다
```

가 아니다.

실제 pin source/sink current 한계는 Data Sheet의 전기적 특성을 따라야 한다.

Drive Strength는 edge rate, load driving capability, EMI와도 관련될 수 있다.

---

## 16. PORT와 GPIO의 차이를 코드로 보기

```c
IP_PORTD->PCR[0] = PORT_PCR_MUX(1u);
IP_PTD->PDDR |= 1UL << 0;
IP_PTD->PCOR = 1UL << 0;
```

각 줄은 전혀 다른 하드웨어 블록을 건드린다.

```text
PORTD PCR0
→ PTD0 Pad를 GPIO function에 연결

GPIOD PDDR0
→ GPIO block의 PTD0 direction을 output으로 설정

GPIOD PCOR0
→ GPIO output latch를 0으로 변경
```

---

## 17. PCC에서 PORT Clock Enable

```c
IP_PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;
```

PCC는 Peripheral Clock Controller다.

#### 핵심 Field

| Bit | Field | 역할 |
|---:|---|---|
| 31 | `PR` | Peripheral Present, RO |
| 30 | `CGC` | Clock Gate Control |
| 29 | `INUSE` | 사용 상태, RO |
| 26:24 | `PCS` | 일부 Peripheral의 Functional Clock Source 선택 |

PORT처럼 별도 functional clock mux가 필요 없는 Peripheral은 주로 CGC를 이용한다.

---

## 18. `PCCn[index]`의 의미

```c
IP_PCC->PCCn[PCC_PORTD_INDEX]
```

분해:

```text
IP_PCC
→ PCC Register Block

PCCn[]
→ Peripheral별 PCC Register array

PCC_PORTD_INDEX
→ PORTD에 해당하는 array index
```

이 index는:

- Pin number가 아님
- IRQ number가 아님
- PORT letter의 ASCII 값이 아님

Header가 memory map 순서에 맞춰 정의한 Register slot 번호다.

---

## 19. 초기화 순서

GPIO 출력의 일반적인 안전 순서:

```text
1. PORT Clock enable
2. Output latch를 안전 상태로 preload
3. PDDR output 설정
4. PCR MUX를 GPIO로 설정
```

현재 LED는 Active-Low이므로 output latch를 먼저 High로 만들어 순간 점등 가능성을 줄였다.

입력:

```text
1. PORT Clock enable
2. PDDR input
3. PCR MUX/Pull/Filter 설정
4. PDIR read
```

---

## 20. Debugger 확인

```text
IP_PCC->PCCn[PCC_PORTC_INDEX]
IP_PCC->PCCn[PCC_PORTD_INDEX]
IP_PORTC->PCR[12]
IP_PORTC->PCR[13]
IP_PORTD->PCR[0]
IP_PORTD->PCR[15]
IP_PTC->PDDR
IP_PTC->PDIR
IP_PTD->PDDR
IP_PTD->PDOR
```

판정할 때 전체 32-bit 값보다 **관련 Field/Bit**를 우선 본다.

다른 초기화 코드가 같은 Register의 다른 Bit를 건드리면 전체 raw value가 달라질 수 있기 때문이다.
