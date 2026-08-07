---
title: S32K144 WDOG Register Reference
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
# S32K144 WDOG Register Reference

WDOG의 Register, unlock/refresh command와 현재 Cookbook 기반 설정값을 정리한다. Cookbook 코드에서 실제 사용된 값과 최신 Rev.14.2 RM/현재 RTD Header까지 확인된 사실을 구분하며, 세부 Access/Reset 조건은 현재 공식 RM 대조 전까지 검증 완료로 표시하지 않는다.

## 1. WDOG는 무엇인가

WDOG(Watchdog Timer)는 CPU가 정상적인 Software 흐름을 유지하는지 감시하는 독립 Timer다.

정상 제품 구조:

```text
Software 정상 실행
   ↓ 일정 시간 내 Refresh
WDOG counter reset
   ↓
계속 실행
```

비정상:

```text
무한 루프 / task 정지 / program flow 오류
   ↓
Refresh 실패
   ↓
WDOG timeout
   ↓
Interrupt 또는 MCU reset
```

현재 Cookbook 학습에서는 다른 기능을 보기 쉽게 하기 위해 WDOG를 Disable한다.

---

## 2. Base와 Register Map

S32K1xx RM Rev.13 기준:

```text
WDOG base = 0x4005_2000
```

| Offset | Register | Access | Reset |
|---:|---|---|---:|
| `0x00` | `CS` | RW | `0x00002980` |
| `0x04` | `CNT` | RW, special command semantics | `0x00000000` |
| `0x08` | `TOVAL` | RW | `0x00000400` |
| `0x0C` | `WIN` | RW | `0x00000000` |

---

## 3. 현재 코드

```c
IP_WDOG->CNT   = 0xD928C520u;
IP_WDOG->TOVAL = 0x0000FFFFu;
IP_WDOG->CS    = 0x00002100u;
```

이 세 줄은 각각 목적이 다르다.

```text
CNT   → Unlock command
TOVAL → Timeout value
CS    → Clock/command format/enable 등의 control
```

---

## 4. `IP_WDOG->CNT = 0xD928C520u`

### 4.1 CNT가 단순 Counter Value Register가 아닌 이유

CNT는 read하면 watchdog counter를 볼 수 있지만, write에는 특수 command sequence가 정의되어 있다.

Unlock sequence:

```text
0xC520
0xD928
```

32-bit command가 허용되는 설정에서는 이를 한 번의 32-bit write로:

```c
0xD928C520u
```

형태로 보낼 수 있다.

따라서 이 코드는:

```text
Watchdog counter를 0xD928C520으로 설정
```

하는 것이 아니다.

정확한 의미:

```text
WDOG configuration unlock command 실행
```

이다.

### 4.2 왜 Magic Number가 존재하는가

Watchdog은 안전 기능이므로 runaway code가 우연히 단일 bit write를 수행해 disable하지 못하도록 특수 key sequence를 요구한다.

즉 magic key는 단순 불편함이 아니라 **우발적인 설정 변경을 어렵게 만드는 안전 장치**다.

---

## 5. Refresh Sequence와 Unlock Sequence 구분

Unlock:

```text
0xC520 → 0xD928
combined 32-bit: 0xD928C520
```

Refresh:

```text
0xA602 → 0xB480
combined 32-bit: 0xB480A602
```

둘을 혼동하면 안 된다.

```text
Unlock → configuration을 변경할 수 있게 함
Refresh → timeout counter를 다시 시작
```

---

## 6. TOVAL

```c
IP_WDOG->TOVAL = 0x0000FFFFu;
```

TOVAL은 16-bit timeout value를 포함한다.

```text
0xFFFF = 65535
```

현재 학습 코드는 최대 timeout 값을 설정한 뒤 WDOG를 Disable한다.

주의:

```text
TOVAL = 0
```

은 watchdog이 즉시/지속적으로 reset 조건을 만들 수 있으므로 사용하면 안 된다.

실제 timeout 시간은:

```text
TOVAL
× watchdog input clock period
× optional prescaler
```

로 결정된다.

---

## 7. CS — Control and Status Register

주요 Field:

| Bit | Field | 역할 |
|---:|---|---|
| 15 | `WIN` | Window mode enable, write-once |
| 14 | `FLG` | WDOG interrupt flag, W1C |
| 13 | `CMD32EN` | 32-bit command 지원 |
| 12 | `PRES` | /256 prescaler |
| 11 | `ULK` | Unlock status, RO |
| 10 | `RCS` | Reconfiguration success, RO |
| 9:8 | `CLK` | Watchdog clock source |
| 7 | `EN` | Watchdog counter enable |
| 6 | `INT` | timeout 전 interrupt 사용 |
| 5 | `UPDATE` | 이후 재설정 허용 여부 |
| 4:3 | `TST` | Watchdog test mode |
| 2 | `DBG` | Debug에서 watchdog 동작 |
| 1 | `WAIT` | Wait mode 동작 |
| 0 | `STOP` | Stop mode 동작 |

많은 control field가 **write-once after reset** 성격을 가진다.

---

## 8. `0x00002100` Decode

```text
0x00002100
= 0x00002000 + 0x00000100
```

따라서:

```text
bit13 CMD32EN = 1
bits9:8 CLK   = 01
bit7 EN       = 0
```

현재 의미:

```text
32-bit command write 지원
Watchdog clock source field = LPO 계열 선택
Watchdog counter disabled
```

따라서 Cookbook에서 이 값을 "WDOG Disable"이라고 부르는 핵심 이유는:

```text
EN = 0
```

이다.

나머지 Field도 같은 write에서 함께 정의되므로 raw value 전체를 이해해야 한다.

---

## 9. Clock Source

`CS[CLK]`로 Watchdog counter clock을 선택한다.

Rev.13 S32K14x 계열의 개념:

```text
00 → bus clock
01 → LPO clock
10 → SOSC
11 → SIRC
```

Watchdog을 bus clock과 독립된 source로 구동할 수 있는 이유는 CPU/system clock 장애까지 감시할 수 있게 하기 위해서다.

---

## 10. Window Mode

일반 Watchdog:

```text
Timeout 전에 언제든 Refresh 가능
```

Window Watchdog:

```text
너무 늦은 Refresh → 오류
너무 빠른 Refresh → 오류
정해진 Window 안의 Refresh만 정상
```

이는 "Software가 멈추지 않았다"뿐 아니라 "예상보다 비정상적으로 빠르게 루프를 도는 상황"도 감지하는 데 사용될 수 있다.

---

## 11. Debug Mode

`CS[DBG]`는 debugger halt 동안 watchdog이 계속 동작할지를 결정한다.

실습 중 Breakpoint에서 갑자기 reset되는 문제가 있으면 WDOG Debug 동작 여부를 확인해야 한다.

---

## 12. 실제 제품에서 단순 Disable하면 안 되는 이유

학습 예제에서는 Peripheral 동작 확인이 목표라 WDOG를 끈다.

제품에서는 일반적으로:

```text
Task/ISR 상태 확인
    ↓
System Health 판단
    ↓
정상일 때만 Watchdog Refresh
```

구조가 필요하다.

Main loop가 무조건 refresh하면 중요한 Task가 죽어도 watchdog이 이를 탐지하지 못할 수 있다.

---

## 13. Debugger 확인

```text
IP_WDOG->CS
IP_WDOG->CNT
IP_WDOG->TOVAL
IP_WDOG->WIN
```

현재 학습 코드 이후 핵심:

```text
CS[EN] = 0
TOVAL = 0xFFFF
```

단, write-once/unlock 상태와 reset 종류에 따라 읽히는 값의 해석이 달라질 수 있으므로 ULK/RCS도 함께 확인한다.
