---
title: S32K144 eDMA Software-Triggered Memory Copy Lab
document_type: lab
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
last_verified: 2026-08-08
---

# S32K144 eDMA Software-Triggered Memory Copy Lab

S32K144 eDMA Channel을 Software Request로 실행하여 먼저 Cookbook 형태의 문자열 전송을 확인하고, 이어서 `uint8_t[16]` Source 배열을 Destination 배열로 복사한다.

이 Lab의 핵심은 `memcpy()` 결과만 확인하는 것이 아니라 다음 Hardware 상태를 연결해서 관찰하는 것이다.

```text
TCD 초기화
→ SSRT Software Request
→ START / ACTIVE
→ Source Read / Destination Write
→ SADDR / DADDR 진행
→ CITER 감소
→ Major Loop 완료
→ SLAST / DLASTSGA final adjustment
→ CITER reload
→ DONE
```

> 원본 Day 4 학습 자료에는 Cookbook 문자열 전송과 `uint8_t[16]` 배열 복사가 모두 동작 확인 완료라고 기록되어 있다. 이 GitHub 후보 Lab은 그 실습을 재구성한 것이며, 후보본 자체의 Target 재실행·Register View 캡처·실측 결과는 아직 별도로 확보하지 않았다.

## 관련 문서

- [eDMA Architecture, TCD and Transfer Flow](../../curriculum/s32k144/edma/edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing, Modulo, Scatter-Gather and BWC](../../curriculum/s32k144/edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- [DMAMUX and Peripheral DMA Requests](../../curriculum/s32k144/edma/dmamux-and-peripheral-dma-requests.md)
- [eDMA / DMAMUX Register Reference](../../curriculum/s32k144/register-reference/edma-dmamux-registers.md)
- [실행 코드](../../examples/s32k144/edma-software-trigger-memory-copy/main.c)
- [Example 설명](../../examples/s32k144/edma-software-trigger-memory-copy/README.md)
- [eDMA 자료 인덱스](../../references/s32k144-edma-document-index.md)

---

## 1. 실습 목표

실습 후 다음 질문에 답할 수 있어야 한다.

1. Software-triggered DMA에서는 왜 DMAMUX가 필요하지 않은가?
2. `SSRT=0`이 왜 No Operation이 아니라 Channel 0 START인가?
3. `SADDR`와 `DADDR`에는 데이터가 아니라 무엇이 들어가는가?
4. `SOFF=1`, `DOFF=0`과 `DOFF=1`의 결과 차이는 무엇인가?
5. `SSIZE/DSIZE`와 `NBYTES`는 어떻게 다른가?
6. Minor Loop 한 번은 언제 끝나는가?
7. `CITER`는 누가 감소시키는가?
8. `BITER`는 왜 Minor Loop마다 감소하지 않는가?
9. Major 완료 후 `CITER`가 초기값으로 다시 보일 수 있는 이유는 무엇인가?
10. `SLAST`와 `DLASTSGA`는 누가 계산하고 누가 적용하는가?
11. `START`, `ACTIVE`, `DONE`은 각각 어떤 시점을 의미하는가?
12. Error 발생 시 `ES`, `ERR`와 TCD 설정을 어떤 순서로 확인해야 하는가?

---

## 2. 대상 환경

| 항목 | 값 |
|---|---|
| MCU | S32K144 |
| Board | S32K144EVB-Q100 |
| IDE | S32 Design Studio 3.6.6 |
| RTD | S32K1_S32M24x RTD AUTOSAR R21-11 3.0.0 QLP06 |
| DMA 방식 | Software-triggered eDMA |
| Channel | 0 |
| 기본 Transfer | 8-bit / Minor Loop 1 byte |
| 직접 검증 도구 | Debugger Expressions, Memory View, Register View |
| 외부 계측 | 현재 SRAM→SRAM 실습에는 직접 Pin 파형 없음 |

현재 RTD Header의 정확한 DMA instance symbol과 TCD typedef/macro는 Register Reference의 `OPEN-006`에서 재검증한다.

---

## 3. 실습 범위

### STEP 1 — Cookbook 기본

```text
"Hello World"
      ↓
eDMA Channel 0
      ↓
단일 Destination byte
```

Source는 문자마다 이동하지만 Destination은 고정된다.

```text
SOFF = +1
DOFF = 0
```

예상 최종값:

```text
TCD0_Dest = 'd' = 0x64
```

### STEP 2 — 배열 복사

```text
source[16]
    ↓
eDMA Channel 0
    ↓
destination[16]
```

Source와 Destination이 모두 이동한다.

```text
SOFF = +1
DOFF = +1
```

예상 최종값:

```text
destination[0..15] == source[0..15]
```

---

## 4. 현재 데이터

### Cookbook Source

```c
uint8_t TCD0_Source[] = "Hello World";
volatile uint8_t TCD0_Dest = 0u;
```

C 문자열의 storage에는 terminating `\0`도 있지만, 현재 Cookbook 실습은 문자 11개를 전송한다.

### 배열 Source / Destination

```c
uint8_t source[16] =
{
    0u,  1u,  2u,  3u,
    4u,  5u,  6u,  7u,
    8u,  9u, 10u, 11u,
    12u, 13u, 14u, 15u
};

volatile uint8_t destination[16] = {0u};
```

---

## 5. TCD 설정 비교

| 항목 | Cookbook | 배열 복사 |
|---|---:|---:|
| Channel | 0 | 0 |
| `SOFF` | `+1` | `+1` |
| `SSIZE` | 8-bit | 8-bit |
| `SMOD` | 0 | 0 |
| `DOFF` | `0` | `+1` |
| `DSIZE` | 8-bit | 8-bit |
| `DMOD` | 0 | 0 |
| `NBYTES` | 1 | 1 |
| `CITER` | 11 | 16 |
| `BITER` | 11 | 16 |
| `SLAST` | -11 | -16 |
| `DLASTSGA` | 0 | -16 |
| `ESG` | 0 | 0 |
| `INTMAJOR` | 0 | 0 |
| `DREQ` | 1 | 1 |
| `BWC` | 0 | 0 |

이 표의 정확한 Register Field layout/Encoding은 [eDMA / DMAMUX Register Reference](../../curriculum/s32k144/register-reference/edma-dmamux-registers.md)에서 추적한다.

---

## 6. 초기화 전 상태 정리

현재 예제는 각 실습 시작 전에 다음 Command를 사용한다.

```c
DMA_HW->CDNE = DMA_CHANNEL;
DMA_HW->CERR = DMA_CHANNEL;
```

의도:

```text
이전 실행에서 남은 DONE 상태 정리
이전 실행에서 남은 Error 상태 정리
```

이 Register는 일반적인 저장형 RW Register처럼 다루지 않는다. 현재 Day 4 자료에서는 Channel 번호를 write하는 eDMA Command Register로 설명한다.

---

## 7. STEP 1 — Cookbook TCD 초기화

### Source

```c
DMA_HW->TCD[DMA_CHANNEL].SADDR =
    DMA_TCD_SADDR_SADDR(
        (uint32_t)(uintptr_t)&TCD0_Source[0]);

DMA_HW->TCD[DMA_CHANNEL].SOFF =
    DMA_TCD_SOFF_SOFF(1);
```

개념:

```text
첫 Source address = &TCD0_Source[0]
각 Source read 뒤 +1 byte
```

### Transfer Attribute

```c
DMA_HW->TCD[DMA_CHANNEL].ATTR =
      DMA_TCD_ATTR_SMOD(0u)
    | DMA_TCD_ATTR_SSIZE(0u)
    | DMA_TCD_ATTR_DMOD(0u)
    | DMA_TCD_ATTR_DSIZE(0u);
```

현재 Day 4 자료 기준:

```text
SMOD = 0 → modulo 미사용
SSIZE = 0 → 8-bit
DMOD = 0 → modulo 미사용
DSIZE = 0 → 8-bit
```

### Minor Loop Byte Count

```c
DMA_HW->TCD[DMA_CHANNEL].NBYTES.MLNO =
    DMA_TCD_NBYTES_MLNO_NBYTES(1u);
```

즉 Service Request 한 번에 1 byte를 옮긴다.

### Source Final Adjustment

```c
DMA_HW->TCD[DMA_CHANNEL].SLAST =
    DMA_TCD_SLAST_SLAST(-11);
```

Source가 11 byte 진행한 뒤 Major completion에서 시작 방향으로 11 byte adjustment하도록 Software가 값을 설정한다.

### Destination

```c
DMA_HW->TCD[DMA_CHANNEL].DADDR =
    DMA_TCD_DADDR_DADDR(
        (uint32_t)(uintptr_t)&TCD0_Dest);

DMA_HW->TCD[DMA_CHANNEL].DOFF =
    DMA_TCD_DOFF_DOFF(0);
```

Destination은 같은 주소에 계속 write한다.

### Iteration

```c
DMA_HW->TCD[DMA_CHANNEL].CITER.ELINKNO =
      DMA_TCD_CITER_ELINKNO_CITER(11u)
    | DMA_TCD_CITER_ELINKNO_ELINK(0u);

DMA_HW->TCD[DMA_CHANNEL].BITER.ELINKNO =
      DMA_TCD_BITER_ELINKNO_BITER(11u)
    | DMA_TCD_BITER_ELINKNO_ELINK(0u);
```

### Destination Final Adjustment

```c
DMA_HW->TCD[DMA_CHANNEL].DLASTSGA =
    DMA_TCD_DLASTSGA_DLASTSGA(0);
```

Destination이 고정이므로 별도 final adjustment가 필요하지 않은 구성이다.

---

## 8. STEP 2 — 배열 복사 TCD 초기화

핵심 차이는 Destination이다.

```c
DMA_HW->TCD[DMA_CHANNEL].DADDR =
    DMA_TCD_DADDR_DADDR(
        (uint32_t)(uintptr_t)&destination[0]);

DMA_HW->TCD[DMA_CHANNEL].DOFF =
    DMA_TCD_DOFF_DOFF(1);
```

그리고 반복 횟수와 final adjustment:

```text
CITER = 16
BITER = 16
SLAST = -16
DLASTSGA = -16
```

따라서 개념적으로:

```text
source[0]      → destination[0]
source[1]      → destination[1]
...
source[15]     → destination[15]
```

이 된다.

---

## 9. Software Request 실행

현재 예제의 핵심:

```c
DMA_HW->SSRT = DMA_CHANNEL;
```

Channel 0이면:

```c
DMA_HW->SSRT = 0u;
```

이 값은 일반적인 Boolean false가 아니라 **Channel 0을 지정하는 Command 값**이다.

실행 구조:

```text
CPU
 │ SSRT = channel
 ▼
eDMA request
 │
 ▼
Channel arbitration
 │
 ▼
TCD 기준 Minor Loop 실행
```

---

## 10. START / ACTIVE Polling

현재 코드는 한 Software Request를 보낸 뒤:

```c
while ((DMA_HW->TCD[DMA_CHANNEL].CSR &
       (DMA_TCD_CSR_START_MASK |
        DMA_TCD_CSR_ACTIVE_MASK)) != 0u)
{
}
```

로 이번 Minor Loop가 더 이상 pending/active 상태가 아닐 때까지 기다린다.

개념:

```text
START = request/activation 과정
ACTIVE = 실제 Channel 실행 중
```

짧은 transfer에서는 `ACTIVE=1` 구간이 매우 짧아 Debugger에서 매번 눈으로 관찰하기 어려울 수 있다.

---

## 11. Major 완료까지 반복

현재 예제:

```c
while ((DMA_HW->TCD[DMA_CHANNEL].CSR &
        DMA_TCD_CSR_DONE_MASK) == 0u)
{
    DMA_HW->SSRT = DMA_CHANNEL;

    while ((DMA_HW->TCD[DMA_CHANNEL].CSR &
           (DMA_TCD_CSR_START_MASK |
            DMA_TCD_CSR_ACTIVE_MASK)) != 0u)
    {
    }

    g_minorLoopCount++;
}
```

중요:

```text
C 반복문이 Minor Loop 자체를 구현하는 것이 아니다.

CPU 반복문
→ Software Request를 반복 발생

eDMA Hardware
→ 각 Request에 대해 Minor Loop를 실행
```

현재 실습은 Peripheral Hardware Request 없이 Software가 Request를 반복하기 때문에 이 구조를 사용한다.

---

## 12. Breakpoint 위치

### Breakpoint A — Cookbook 완료

`g_cookbookComplete = 1u;` 뒤 `nop`에 설정한다.

확인:

```text
TCD0_Source = "Hello World"
TCD0_Dest = 0x64 ('d')
DONE = 1
ACTIVE = 0
START = 0
```

`CITER`는 Major 완료 후 BITER에서 reload되어 다시 11로 보일 수 있다.

### Breakpoint B — 배열 복사 완료

`g_arrayCopyComplete = 1u;` 뒤 `nop`에 설정한다.

확인:

```text
source:
00 01 02 03 04 05 06 07
08 09 0A 0B 0C 0D 0E 0F

destination:
00 01 02 03 04 05 06 07
08 09 0A 0B 0C 0D 0E 0F
```

추가:

```text
DONE = 1
ACTIVE = 0
```

---

## 13. CITER 감소 관찰

Minor Loop 완료 직후:

```c
g_minorLoopCount++;
```

에 Breakpoint를 둘 수 있다.

배열 복사 예상:

```text
초기   CITER = 16
1회    CITER = 15
2회    CITER = 14
3회    CITER = 13
...
15회   CITER = 1
16회   Major completion
       → CITER가 BITER에서 reload되어 다시 16으로 보일 수 있음
```

첫 Source 값이 `0x00`이라 `destination[0]`의 변화가 눈에 잘 보이지 않을 수 있다.

관찰 편의를 위해 임시 Source를:

```c
0x10, 0x11, 0x12, ... 0x1F
```

로 바꾸면:

```text
1회 → 10 00 00 ...
2회 → 10 11 00 ...
3회 → 10 11 12 ...
```

처럼 확인하기 쉽다.

이 변경은 관찰용 변형이며 기본 Example의 정본 데이터는 아니다.

---

## 14. Register View 체크리스트

### TCD

```text
TCD[0].SADDR
TCD[0].SOFF
TCD[0].ATTR
TCD[0].NBYTES
TCD[0].SLAST
TCD[0].DADDR
TCD[0].DOFF
TCD[0].CITER
TCD[0].DLASTSGA
TCD[0].CSR
TCD[0].BITER
```

### eDMA common

```text
ES
ERQ
INT
ERR
HRS
```

현재 Software-trigger 실습에서는 특히:

```text
CSR.START
CSR.ACTIVE
CSR.DONE
CITER
ES
ERR
```

를 우선 확인한다.

---

## 15. Memory View 체크리스트

### STEP 1

```text
&TCD0_Source[0]
&TCD0_Dest
```

Destination 주소는 고정되고 값만 마지막 문자로 갱신되는지 확인한다.

### STEP 2

```text
&source[0]
&destination[0]
```

16 byte가 순서대로 대응하는지 확인한다.

---

## 16. 실습 결과 기록

### 16.1 Cookbook 문자열

| 항목 | 예상 | 실제 |
|---|---|---|
| Source | `"Hello World"` | |
| Destination 초기값 | `0x00` | |
| SOFF | `1` | |
| DOFF | `0` | |
| NBYTES | `1` | |
| CITER/BITER | `11/11` | |
| SLAST | `-11` | |
| 최종 Destination | `'d' = 0x64` | |
| DONE | `1` | |
| ES/ERR | Error 없음 예상 | |

### 16.2 8-bit 배열 복사

| 항목 | 예상 | 실제 |
|---|---|---|
| SOFF | `1` | |
| DOFF | `1` | |
| SSIZE | 8-bit | |
| DSIZE | 8-bit | |
| NBYTES | `1` | |
| CITER/BITER | `16/16` | |
| SLAST | `-16` | |
| DLASTSGA | `-16` | |
| destination[0..15] | source와 동일 | |
| DONE | `1` | |
| ES/ERR | Error 없음 예상 | |

### 16.3 CITER

| Minor Loop 완료 | 예상 CITER | 실제 CITER | SADDR | DADDR |
|---:|---:|---:|---|---|
| 0 | 16 | | 시작 | 시작 |
| 1 | 15 | | +1 | +1 |
| 2 | 14 | | +2 | +2 |
| 3 | 13 | | +3 | +3 |
| ... | ... | | | |
| 15 | 1 | | +15 | +15 |
| 16 | Major 완료 / reload 확인 | | SLAST 적용 | DLAST 적용 |

---

## 17. 정상 판정 기준

이 Lab에서 `PASS`로 기록하려면 결과값 하나만 보는 것보다 다음을 분리한다.

| 계층 | 확인 대상 |
|---|---|
| Build | 현재 Header에서 Example compile |
| TCD | 초기 Register 값이 의도와 일치 |
| Service | SSRT 이후 request가 retire |
| Minor | CITER 감소 또는 중간 Destination 변화 |
| Major | DONE set |
| Data | 최종 Destination 값 일치 |
| Error | ES/ERR에 예상 밖 Error 없음 |
| Final address | SLAST/DLAST 효과 확인 |

현재 제공된 원본은 두 데이터 전송의 성공을 기록하고 있지만, 위 표 전체의 실제 값을 GitHub 결과 문서로 채운 상태는 아니다.

---

## 18. 변형 실습 A — SLAST 비교

### Case A

```text
SLAST = -16
```

목표:

```text
Major 완료 뒤 Source address가 시작 방향으로 adjustment
```

### Case B

```text
SLAST = 0
```

목표:

```text
Major 완료 뒤 진행된 Source address 유지
```

주의:

Source object 범위를 넘어 다음 Major를 실행하지 않는다.

---

## 19. 변형 실습 B — DOFF 비교

### Case A

```text
DOFF = 0
```

같은 Destination address에 반복 write.

### Case B

```text
DOFF = +1
```

Destination 배열을 순차 write.

이 변형은 Cookbook 기본과 배열 복사의 핵심 차이를 직접 보여준다.

---

## 20. 변형 실습 C — 16-bit 배열

예:

```c
uint16_t source16[8] =
{
    0x1000u, 0x1001u, 0x1002u, 0x1003u,
    0x1004u, 0x1005u, 0x1006u, 0x1007u
};
```

원본 학습 자료의 후보 설정:

```text
SSIZE  = 16-bit
DSIZE  = 16-bit
SOFF   = 2
DOFF   = 2
NBYTES = 2
CITER  = 8
BITER  = 8
```

검증 목표:

```text
SADDR / DADDR가 element마다 2 byte씩 진행
destination16 == source16
```

실제 최신 Encoding은 Register Reference의 `OPEN-006` 해소 후 확정한다.

---

## 21. 변형 실습 D — 안전한 Error 관찰

무작위 주소를 사용해 Bus Fault를 유도하지 않는다.

학습 후보:

```text
16-bit transfer size
+
SOFF = 1
```

처럼 transfer width와 offset의 불일치를 만든 뒤 eDMA Error Status를 확인한다.

확인 후보:

```text
ES.VLD
SAE / SOE / NCE 등
ERR
```

정확히 어떤 Error Field가 assert되는지는 최신 RM과 실제 Target에서 확인한 뒤 기록한다.

---

## 22. 외부 계측 한계

현재 실습은:

```text
SRAM → SRAM
```

이다.

따라서 GPIO/PWM/UART처럼 EVB Pin에 직접 관찰 가능한 파형이 없다.

현재 직접 검증 도구:

```text
Debugger Expressions
Memory View
Register View
Breakpoint
Run / Resume
```

후속 UART/SPI/FTM/ADC DMA에서 Peripheral Pin/Event와 연결되면 내부 DMA 상태와 외부 파형을 함께 검증할 수 있다.

---

## 23. 문제 발생 시 디버깅 순서

무작위로 TCD 전체를 수정하지 않는다.

```text
1. Source/Destination object가 실제 SRAM에 존재하는가?

2. SADDR/DADDR가 해당 object의 주소와 일치하는가?

3. SSIZE/DSIZE가 C object element 크기와 맞는가?

4. SOFF/DOFF가 transfer width와 일관적인가?

5. NBYTES가 transfer width와 일관적인가?

6. CITER/BITER 초기값이 의도와 맞는가?

7. 이전 DONE/Error를 clear했는가?

8. SSRT 뒤 START/ACTIVE가 retire하는가?

9. CITER가 감소하거나 Destination이 변화하는가?

10. ES.VLD / ERR에 Error가 있는가?

11. Error가 있다면 address/offset/NBYTES/SG 관련 field를 분리한다.

12. Scatter-Gather 확장이라면 next TCD alignment를 확인한다.

13. Peripheral-trigger 확장이라면 Peripheral Request → DMAMUX → ERQ → TCD 순서로 분리한다.
```

---

## 24. 현재 검증 상태

### 원본 자료에서 제공된 사실

```text
Cookbook 문자열 transfer 동작 확인 완료
uint8_t[16] 배열 복사 동작 확인 완료
```

### 현재 GitHub 후보본에서 아직 필요한 것

```text
현재 Example compile
Target 실행
TCD Register View
CITER 중간 관찰
DONE/ES/ERR 캡처
Memory View
변형 실습
Error injection
```

따라서 front matter의 `code_tested`, `register_checked`, `hardware_tested`를 아직 `true`로 올리지 않는다.

---

## 25. 후속 학습

현재 Lab은 Software Request를 반복한다.

다음 Peripheral DMA에서는:

```text
CPU SSRT 반복
```

대신:

```text
Peripheral Event
→ DMA Request
→ DMAMUX
→ ERQ-enabled eDMA Channel
→ Minor Loop
```

로 바뀐다.

후속 ADC/UART/SPI/FTM DMA에서 새로 확인할 것은 eDMA 기본 TCD보다 **Peripheral Request generation과 DMAMUX routing**이다.
