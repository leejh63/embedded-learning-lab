---
title: LPIT Polling Super Loop and Software Debounce
document_type: concept
status: draft
target_mcu:
  - S32K144
board: S32K144EVB-Q100
environment:
  ide: S32 Design Studio 3.6.6
  rtd: S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06
verification:
  document_checked: false
  code_tested: false
  register_checked: false
  hardware_tested: false
  measured: false
  fault_tested: false
last_verified: 2026-08-06
---
# LPIT Polling Super Loop and Software Debounce

LPIT Timeout Flag를 Blocking 방식으로 기다리는 구조와 Non-blocking Polling,
Cooperative Super Loop, 1 ms Tick 기반 Software Debounce를 비교한다. 내용은
S32K144 LPIT 실습에서 출발하지만 다른 Bare-metal 시스템에도 적용할 수 있는
구조적 원리를 중심으로 정리한다.

## 관련 문서

- [LPIT Architecture와 Register](lpit-architecture-registers-and-modes.md)
- [Clock·LPIT Polling 실습](../../../labs/s32k144/clock-lpit-polling-rgb-mode.md)
- [실행 코드](../../../examples/s32k144/clock-lpit-polling-rgb-mode/main.c)
- [GPIO Pin Control과 Register 구조](../gpio/gpio-registers-and-pin-control.md)

## Polling과 Cooperative Super Loop

### Cookbook Blocking Polling

Cookbook 기본 형태:

```c
while ((IP_LPIT0->MSR & LPIT_MSR_TIF0_MASK) == 0u)
{
}
```

CPU는 TIF0가 Set될 때까지 이 Loop에서 다른 작업을 하지 않는다.

1초 Timer라면 버튼 확인도 최대 1초 늦어질 수 있다.

### Non-blocking Polling

현재 구조:

```c
for (;;)
{
    if (CH1 Flag)
    {
        Button_Service1ms();
    }

    if (CH0 Flag)
    {
        LED_Toggle();
    }
}
```

CPU가 특정 Flag 하나만 기다리지 않고 여러 Event를 순서대로 확인한다.

### Cooperative Super Loop

각 Service 함수가 짧게 실행한 뒤 Main Loop로 돌아와 다른 작업에 실행 기회를 준다.

```text
CH1 확인
CH0 확인
통신 확인
상태 확인
다시 CH1 확인
...
```

“Cooperative”인 이유:

- OS가 강제로 Task를 중단하지 않는다.
- 각 함수가 자발적으로 빨리 Return해야 한다.

### Blocking이 들어가면 발생하는 문제

```c
if (button_pressed)
{
    delay_ms(1000);
}
```

1초 동안:

- CH0 Flag 처리 지연
- CH1 Debounce Tick 손실
- UART/SPI Polling 중단
- 다른 작업 실행 불가

따라서 Super Loop Service는 다음 형태가 적절하다.

```text
현재 상태 확인
필요한 최소 작업
상태 변수 갱신
즉시 Return
```

### Polling 장단점

장점:

- 구조 단순
- Flag와 Register 학습에 적합
- NVIC/ISR 설정 불필요
- 실행 흐름 추적 쉬움

단점:

- CPU가 계속 Loop 실행
- 전력 소모
- 긴 작업이 전체 응답 지연
- Event 발생 시점과 처리 시점 사이 Jitter
- Flag가 Event 횟수를 Queue처럼 누적하지 않을 수 있음

### LPIT CH1 Tick 손실 가능성

TIF는 보통 “한 번 이상 Event가 발생했다”는 상태다. CPU가 10 ms 동안 Block됐는데 1 ms Timeout이 10번 발생해도 TIF1이 10개 쌓이지 않고 1인 상태로 남을 수 있다.

따라서 `g_millisecondTick`은 Main Loop가 항상 충분히 빨리 Flag를 처리한다는 조건에서만 실제 ms와 가깝다.

복잡한 시스템에서는:

- Interrupt
- Free-running Counter 차이 계산
- RTOS Tick
- DMA

등을 검토한다.

---

## 1 ms 기반 Software Debounce

### 기계식 버튼 바운싱

이상적 입력:

```text
0 ───────── 1
```

실제 접점:

```text
0 → 1 → 0 → 1 → 0 → 1 → 안정된 1
```

단순 Rising Edge 검출만 사용하면 한 번 눌렀는데 여러 Mode가 넘어갈 수 있다.

### 사용 변수

| 변수 | 의미 |
|---|---|
| `g_buttonStableState` | 확정된 현재 상태 |
| `g_buttonCandidateState` | 안정 여부를 검사 중인 후보 상태 |
| `g_buttonSameStateCount` | 후보가 연속 유지된 ms 수 |

### 1 ms마다 수행

```c
rawState = Button_ReadRaw();
```

후보와 같으면 Count 증가:

```text
1회 = 1 ms
20회 = 20 ms
```

후보와 다르면 후보를 교체하고 Count를 1로 Reset한다.

### 안정 상태 확정

조건:

```text
같은 후보 상태가 20 ms 이상 유지
AND
기존 Stable State와 다름
```

Released→Pressed일 때만 `true`를 반환하여 Mode를 변경한다.

Pressed 상태를 계속 유지해도 한 번만 Event가 발생한다.

### 예시

```text
0ms: 0
1ms: 1  → 후보 1, Count 1
2ms: 0  → 후보 0, Count 1
3ms: 1  → 후보 1, Count 1
4ms: 1  → Count 2
5ms: 0  → 후보 0, Count 1
6ms: 1  → 후보 1, Count 1
...
25ms: 1 → 20 ms 연속 유지
```

이때만 Press로 인정한다.

### Hardware Filter와 Software Debounce 차이

- RC Capacitor: Analog 전압의 급격한 변화를 완화
- PFE: 짧은 Digital Noise Pulse 일부 억제
- Software Debounce: 일정 시간 동안 동일 상태인지 검증

서로 보완 관계다.

---

## 설계 판단

- Polling 학습 단계에서는 Register Flag와 실행 흐름을 직접 확인하기 쉽다.
- 각 Service는 짧게 실행하고 즉시 Main Loop로 돌아와야 한다.
- `TIF`는 Event Queue가 아니므로 Main Loop가 오래 Block되면 1 ms Event 횟수를
  정확히 보존하지 못할 수 있다.
- 버튼의 RC 회로, PORT Passive Filter와 Software Debounce는 서로 대체 관계가
  아니라 보완 관계다.
- 시스템이 복잡해지면 Interrupt, Free-running Counter 차이 계산 또는 RTOS
  Tick으로 전환할 필요가 있다.
