---
title: S32K144 eDMA and DMAMUX Register Reference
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
last_verified: 2026-08-08
---

# S32K144 eDMA and DMAMUX Register Reference

S32K144 학습 중 등장한 eDMA Controller, Channel TCD, Command Register, Error/Interrupt 상태와 DMAMUX Channel Configuration을 조회하기 위한 Living Reference다.

장문의 동작 원리는 다음 Concept 문서를 정본으로 사용한다.

- [eDMA Architecture, TCD and Transfer Flow](../edma/edma-architecture-tcd-and-transfer-flow.md)
- [eDMA Addressing, Modulo, Scatter-Gather and BWC](../edma/edma-addressing-modulo-scatter-gather-and-bwc.md)
- [DMAMUX and Peripheral DMA Requests](../edma/dmamux-and-peripheral-dma-requests.md)

> 이 문서는 2026-08-08 제공된 Day 4 eDMA 학습 자료에서 처음 등록했다. 해당 자료는 Cookbook AN5413 Rev.5와 구 S32K144 Reference Manual Rev.1 Draft H를 기준으로 작성되어 있으므로, 최신 S32K1xx RM Rev.14.2 및 현재 RTD Header 직접 대조 전까지 `document_checked/header verified` 상태로 승격하지 않는다.

---

## 1. 현재 Tracking 범위

현재 입력 자료에서 직접 등장한 범위:

```text
eDMA Controller common
├─ ES
├─ ERQ
├─ INT
├─ ERR
├─ HRS
└─ Command Register
   ├─ CDNE
   ├─ SSRT
   ├─ CERR
   └─ CINT

Channel TCD
├─ SADDR
├─ SOFF
├─ ATTR
│  ├─ SMOD
│  ├─ SSIZE
│  ├─ DMOD
│  └─ DSIZE
├─ NBYTES
├─ SLAST
├─ DADDR
├─ DOFF
├─ CITER
├─ DLASTSGA
├─ CSR
└─ BITER

DMAMUX
└─ CHCFG[n]
   ├─ SOURCE
   ├─ TRIG
   └─ ENBL
```

현재 자료에서 이름만 등장하고 세부 정의가 부족한 Controller Register는 이름을 추적하되 Offset/Access/Reset을 임의로 채우지 않는다.

---

## 2. 현재 사용 Symbol

제공된 코드에서는 eDMA instance 차이를 다음 abstraction으로 흡수한다.

```c
#if defined(IP_DMA)
    #define DMA_HW    (IP_DMA)
#elif defined(IP_DMA_0)
    #define DMA_HW    (IP_DMA_0)
#elif defined(DMA)
    #define DMA_HW    (DMA)
#else
    #error "DMA peripheral instance macro not found"
#endif
```

따라서 현재 입력 자료가 확정하는 것은:

```text
프로젝트에서 DMA register block을 가리키는 symbol이 필요하다.
```

까지다.

다음은 아직 확정하지 않는다.

```text
실제 설치 RTD에서 최종 symbol이 IP_DMA인지
IP_DMA_0인지
DMA인지
각 symbol의 typedef/base expansion이 무엇인지
```

이 항목은 `OPEN-006`에서 추적한다.

---

## 3. eDMA Controller Common Register

제공된 Day 4 자료는 다음 Common Register를 구분한다.

| Register | 현재 학습 역할 | 세부 Offset/Access 검증 |
|---|---|---|
| `CR` | eDMA common control | 추가 확인 필요 |
| `ES` | Error Status | `OPEN-006` |
| `ERQ` | Hardware Request Enable | `OPEN-006` |
| `EEI` | Error Interrupt Enable | 추가 확인 필요 |
| `CEEI/SEEI` | Error Interrupt command | 추가 확인 필요 |
| `CERQ/SERQ` | Hardware Request command | 추가 확인 필요 |
| `CDNE` | DONE clear command | source-supplied / 최신 RM 재확인 |
| `SSRT` | Software START command | source-supplied / 최신 RM 재확인 |
| `CERR` | Error clear command | source-supplied / 최신 RM 재확인 |
| `CINT` | Interrupt request clear command | source-supplied / 최신 RM 재확인 |
| `INT` | Channel interrupt status | source-supplied / 최신 RM 재확인 |
| `ERR` | Channel error status | source-supplied / 최신 RM 재확인 |
| `HRS` | Hardware request status | source-supplied / 최신 RM 재확인 |
| `DCHPRI` | Channel priority | 고급 기능 / 미사용 |

현재 Day 4 코드에서 직접 사용하는 Common Command Register:

```text
CDNE
CERR
SSRT
```

`CINT`는 DMA Interrupt 확장 설명에서 등장한다.

---

## 4. WORZ Command Register

제공된 자료는 다음 eDMA Command Register를 `WORZ` 계열로 설명한다.

```text
CEEI
SEEI
CERQ
SERQ
CDNE
SSRT
CERR
CINT
```

`WORZ`:

```text
Write Only, Reads Zero
```

핵심:

```text
write → Hardware command 발생
read  → 0으로 보일 수 있음
```

따라서 Command Register를 일반 RW 변수처럼:

```text
"방금 5를 썼으니 read하면 5가 남아 있어야 한다"
```

라고 해석하지 않는다.

정확한 최신 Access Type 표는 `OPEN-006` 해결 전까지 pending이다.

---

## 5. Command 값의 `0`은 No Operation이 아니다

현재 Channel 0 코드:

```c
DMA_HW->SSRT = 0u;
DMA_HW->CDNE = 0u;
DMA_HW->CERR = 0u;
```

제공된 자료에서 이 `0`은 Channel 번호다.

```text
SSRT = 0 → Channel 0 Software START
CDNE = 0 → Channel 0 DONE clear
CERR = 0 → Channel 0 Error clear
```

즉:

```text
raw value 0
≠
항상 no operation
```

이다.

Command Register 내부 NOP/CADN 같은 별도 control field와 Channel-number field를 구분해야 한다.

정확한 최신 bit layout은 `OPEN-006`에서 재확인한다.

---

## 6. TCD Memory 구조

제공된 자료는 S32K144 eDMA에서 각 Channel이 독립 TCD를 갖고, TCD 하나가 32 byte라고 설명한다.

```text
Channel 0 → TCD0
Channel 1 → TCD1
...
```

제공 자료 기준 TCD 간격:

```text
0x20 = 32 bytes
```

Channel `a`:

```text
TCD base + a × 0x20
```

이 값은 구 Draft RM 기반 source-supplied 정보다. 최신 RM에서 재대조하기 전까지 확정 검증 완료로 표시하지 않는다.

---

## 7. Channel 0 TCD Offset — source-supplied baseline

제공된 Day 4 자료가 명시한 Channel 0 offset:

| Offset | Register | Width | 현재 상태 |
|---:|---|---:|---|
| `0x1000` | `SADDR` | 32 bit | source-supplied |
| `0x1004` | `SOFF` | 16 bit | source-supplied |
| `0x1006` | `ATTR` | 16 bit | source-supplied |
| `0x1008` | `NBYTES` 계열 | 32 bit | source-supplied |
| `0x100C` | `SLAST` | 32 bit | source-supplied |
| `0x1010` | `DADDR` | 32 bit | source-supplied |
| `0x1014` | `DOFF` | 16 bit | source-supplied |
| `0x1016` | `CITER` | 16 bit | source-supplied |
| `0x1018` | `DLASTSGA` | 32 bit | source-supplied |
| `0x101C` | `CSR` | 16 bit | source-supplied |
| `0x101E` | `BITER` | 16 bit | source-supplied |

주의:

- 현재 표는 최신 Rev.14.2 RM 직접 검증 결과가 아니다.
- Base Address와 absolute address는 이 문서에서 임의로 계산하지 않는다.
- 현재 RTD struct member와 실제 memory map 일치 여부는 Header/RM 대조 후 승격한다.

---

## 8. SADDR — Source Address

현재 코드:

```c
DMA_HW->TCD[DMA_CHANNEL].SADDR =
    DMA_TCD_SADDR_SADDR(
        (uint32_t)(uintptr_t)&source[0]);
```

역할:

```text
Source data 자체
X

Source Bus Read를 시작할 address
O
```

초기값은 CPU/Software가 설정하고, 실행 중 address state는 eDMA Hardware가 `SOFF` 규칙을 적용하여 진행시킨다고 학습했다.

현재 Access Type/Reset Value:

```text
추가 확인 필요
```

---

## 9. SOFF — Signed Source Address Offset

현재 8-bit 배열:

```c
DMA_TCD_SOFF_SOFF(1)
```

제공 자료의 의미:

```text
Source read 뒤
next source address = current source address + SOFF
```

현재:

```text
SOFF = +1 byte
```

16-bit 배열 확장 후보:

```text
SOFF = +2 byte
```

정확한 signed width와 write 제한은 최신 RM 재검증 대상이다.

---

## 10. ATTR — Transfer Attributes

현재 코드:

```c
DMA_TCD_ATTR_SMOD(0u)
| DMA_TCD_ATTR_SSIZE(0u)
| DMA_TCD_ATTR_DMOD(0u)
| DMA_TCD_ATTR_DSIZE(0u)
```

현재 추적 Field:

| Field | 현재 raw | 제공 자료의 의미 |
|---|---:|---|
| `SMOD` | `0` | Source Modulo disabled |
| `SSIZE` | `0` | 8-bit Source transfer |
| `DMOD` | `0` | Destination Modulo disabled |
| `DSIZE` | `0` | 8-bit Destination transfer |

제공 자료의 size Encoding:

```text
000 → 8-bit
001 → 16-bit
010 → 32-bit
011 → 64-bit
100~111 → Reserved
```

이 Encoding은 최신 RM과 Header에서 다시 확인한다.

---

## 11. SMOD / DMOD

제공 자료는 Modulo를 power-of-two address region에서 wrap하는 Circular Addressing 지원으로 설명한다.

```text
SMOD → Source address modulo
DMOD → Destination address modulo
```

제공 자료의 개념식:

```text
Modulo region size = 2^MOD bytes
```

예:

```text
MOD=4 → 16-byte region
```

중요:

```text
Modulo가 자동 관리
→ address wrap

Modulo가 자동 관리하지 않음
→ head/tail
→ empty/full
→ overwrite policy
```

정확한 Encoding과 base alignment 조건은 `OPEN-006` 대상이다.

---

## 12. NBYTES — Minor Byte Count

현재 8-bit 학습:

```c
DMA_HW->TCD[DMA_CHANNEL].NBYTES.MLNO =
    DMA_TCD_NBYTES_MLNO_NBYTES(1u);
```

현재 의미:

```text
Service Request 1회
→ Minor Loop 1회
→ 총 1 byte transfer
```

`SSIZE/DSIZE`와 구분:

```text
SSIZE/DSIZE
= Bus access width

NBYTES
= Minor Loop 전체 byte count
```

현재 자료는 `MLNO`를 Minor Loop Mapping Disabled 형태로 설명한다.

현재 RTD의 union/struct layout과 Minor Loop Mapping field는 Header에서 재확인한다.

---

## 13. SLAST — Source Final Adjustment

Cookbook:

```text
SLAST = -11
```

배열 복사:

```text
SLAST = -16
```

역할:

```text
Software
→ final adjustment 값을 계산/설정

eDMA Hardware
→ Major Loop 완료 시 Source address에 적용
```

`SLAST=0`도 설계에 따라 정상일 수 있다. Major 완료 후 진행된 Source address를 그대로 유지하려는 경우다.

---

## 14. DADDR / DOFF

`DADDR`:

```text
Destination Bus Write address
```

`DOFF`:

```text
Destination write 뒤 적용하는 signed offset
```

현재 비교:

```text
Cookbook 단일 Destination
DOFF = 0

배열 복사
DOFF = +1
```

이 차이로 같은 Destination에 덮어쓰기와 배열 순차 기록이 갈린다.

---

## 15. CITER / BITER

현재 배열 복사:

```text
CITER = 16
BITER = 16
```

Cookbook:

```text
CITER = 11
BITER = 11
```

제공 자료의 동작:

```text
CITER
= 현재 남은 Major iteration count
= Minor Loop 완료마다 eDMA Hardware가 감소

BITER
= 초기 iteration count
= Minor Loop마다 감소하지 않음
= Major 완료 뒤 CITER reload source
```

따라서 Major 완료 뒤 Debugger에서 CITER가 다시 BITER 값으로 보일 수 있다는 설명이 포함되어 있다.

`CITER == BITER` 초기 조건과 Configuration Error의 정확한 조건은 최신 RM 재검증 대상이다.

---

## 16. ELINK — Minor Loop Channel Linking

현재:

```text
ELINK = 0
```

제공 자료의 개념:

```text
Minor Loop 완료
→ 다른 DMA Channel START 가능
```

이 기능은 Scatter-Gather와 다르다.

```text
Channel Linking
= 다른 Channel을 시작

Scatter-Gather
= 같은 Channel의 TCD 내용을 교체
```

---

## 17. DLASTSGA

제공 자료에서 `DLASTSGA`는 `CSR[ESG]`에 따라 의미가 달라진다.

### ESG=0

```text
Destination final address adjustment
```

현재 배열 복사:

```text
DOFF = +1
16회 진행
DLASTSGA = -16
```

### ESG=1

```text
다음 TCD가 있는 memory address
```

즉 같은 32-bit storage가 일반 final adjustment와 Scatter-Gather pointer 역할을 조건부로 공유한다고 설명되어 있다.

정확한 Access/Alignment/Error 조건은 최신 RM 재검증 대상이다.

---

## 18. CSR — TCD Control and Status

현재 입력 자료에서 추적하는 Field:

| Field | 현재 코드 값 | 역할 |
|---|---:|---|
| `START` | `0` | Software initiated service request 상태 |
| `INTMAJOR` | `0` | Major completion interrupt 비활성 |
| `INTHALF` | `0` | Half-point interrupt 비활성 |
| `DREQ` | `1` | Major 완료 시 Hardware Request enable 정리 관련 |
| `ESG` | `0` | Scatter-Gather 비활성 |
| `MAJORELINK` | `0` | Major Channel Link 비활성 |
| `ACTIVE` | `0` 초기 | Channel 실행 상태 |
| `DONE` | `0` 초기 | Major completion 상태 |
| `MAJORLINKCH` | `0` | Link target 미사용 |
| `BWC` | `0` | intentional eDMA stall 없음 |

정확한 bit 위치와 software write 가능 여부는 현재 입력 자료만으로 완전 검증하지 않는다.

---

## 19. START / ACTIVE / DONE

제공 자료의 상태 구분:

```text
START
= Software initiated request가 존재하는 상태

ACTIVE
= Channel이 실제 실행 중인 Hardware status

DONE
= Minor Loop 한 번이 아니라 Major Loop 전체 완료 상태
```

현재 polling:

```c
while ((DMA_HW->TCD[DMA_CHANNEL].CSR &
       (DMA_TCD_CSR_START_MASK |
        DMA_TCD_CSR_ACTIVE_MASK)) != 0u)
{
}
```

Major 완료:

```c
while ((DMA_HW->TCD[DMA_CHANNEL].CSR &
        DMA_TCD_CSR_DONE_MASK) == 0u)
{
    ...
}
```

현재 자료의 Runtime claim은 source-supplied로 추적한다. GitHub 후보본 기준 Target 재검증 전까지 `observed`로 올리지 않는다.

---

## 20. DREQ

제공 자료:

```text
DREQ=1
→ Major Loop 완료 시 해당 Hardware Request Enable을 Hardware가 clear
```

현재 Day 4는 Software-trigger이므로 ERQ 기반 Peripheral Request 효과가 직접 드러나는 실습은 아니다.

Peripheral-trigger 실습에서 다시 검증한다.

---

## 21. INTMAJOR / INTHALF / CINT

제공 자료:

```text
INTMAJOR=1
→ Major Loop 완료 시 DMA interrupt request 상태 생성

INTHALF=1
→ Major iteration의 half-point에서 interrupt request

CINT
→ 지정 Channel의 DMA interrupt request clear command
```

현재 Day 4 working code는 Polling 방식이며 DMA Interrupt는 실제 Target 실행 범위에 포함되지 않았다.

---

## 22. BWC — Bandwidth Control

제공 자료의 BWC Encoding:

```text
00 → No eDMA stalls
01 → Reserved
10 → 각 R/W 후 4 cycles stall
11 → 각 R/W 후 8 cycles stall
```

목적:

```text
eDMA Bus transaction 사이에 intentional stall
→ Crossbar에 보이는 DMA request pressure 완화
```

BWC는 CPU/DMA bus share를 정확한 비율로 예약하는 QoS field가 아니다.

위 Encoding과 적용 예외는 최신 RM 직접 대조 전까지 source-supplied 상태다.

---

## 23. ES — Error Status

제공 자료에서 추적하는 Error Field:

| Field | 의미 |
|---|---|
| `DBE` | Destination Bus Error |
| `SBE` | Source Bus Error |
| `SGE` | Scatter/Gather Configuration Error |
| `NCE` | NBYTES/CITER Configuration Error |
| `DOE` | Destination Offset Error |
| `DAE` | Destination Address Error |
| `SOE` | Source Offset Error |
| `SAE` | Source Address Error |
| `CPE` | Channel Priority Error |
| `ERRCHN` | Error Channel |
| `VLD` | Valid Error 존재 |

제공 자료가 예시로 든 오류 조건:

- transfer size와 address alignment 불일치
- transfer size와 offset 불일치
- NBYTES와 transfer size 불일치
- 잘못된 Scatter-Gather alignment
- 잘못된 Source/Destination access

정확한 Error assertion condition은 최신 RM에서 다시 확인한다.

---

## 24. DMAMUX CHCFG[n]

제공 자료는 DMAMUX Channel Configuration을 다음처럼 설명한다.

```text
bit7      ENBL
bit6      TRIG
bits5:0   SOURCE
```

이 bit layout은 구 Draft RM 기반 source-supplied 정보다. 최신 RM 직접 대조 전까지 확정하지 않는다.

### SOURCE

```text
어느 Peripheral DMA Request Source를
해당 DMA Channel input에 route할 것인가
```

TCD `SADDR`의 데이터 Source Address와 다른 개념이다.

### ENBL

```text
0 → routing disabled
1 → selected source routing enabled
```

### TRIG

제공 자료:

```text
0 → Normal Mode
1 → Periodic Trigger Mode
```

Periodic Trigger가 가능한 정확한 Channel 범위는 추가 확인 필요다.

---

## 25. DMAMUX ENBL과 eDMA ERQ

두 Enable은 다른 계층이다.

```text
DMAMUX ENBL
= Peripheral Request Source를 Channel input까지 route

eDMA ERQ
= 해당 Channel이 Hardware Request를 받아들일지 enable
```

Peripheral-trigger 개념:

```text
Peripheral Event
→ DMA Request
→ DMAMUX SOURCE/ENBL
→ eDMA Channel input
→ ERQ
→ Channel Arbitration
→ TCD 실행
```

현재 Software-trigger:

```text
CPU SSRT
→ eDMA Channel
```

이므로 DMAMUX/ERQ 없이 학습한 구조다.

---

## 26. 현재 Raw Value 연결

현재 Register Reference에 연결할 raw/field value:

| Value | Register/Field | 현재 의미 |
|---:|---|---|
| `0u` | `SSRT` command channel field | Channel 0 Software START |
| `0u` | `CDNE` command channel field | Channel 0 DONE clear |
| `0u` | `CERR` command channel field | Channel 0 Error clear |
| `0u` | `ATTR.SSIZE/DSIZE` | 8-bit transfer |
| `0u` | `ATTR.SMOD/DMOD` | Modulo disabled |
| `0u` | `CITER/BITER.ELINK` | Minor Channel Linking disabled |
| `0u` | `CSR.BWC` | no intentional eDMA stall |
| `0u` | `DMAMUX.TRIG` | Normal routing mode — source-supplied |
| `1u` | `NBYTES` | 현재 8-bit 실습 Minor Loop 1 byte |
| `11u` | `CITER/BITER` | Cookbook `"Hello World"` 문자 11회 |
| `16u` | `CITER/BITER` | 8-bit 배열 16회 |
| `-11` | `SLAST` | Cookbook Source final adjustment |
| `-16` | `SLAST/DLASTSGA` | 배열 복사 final adjustment |

같은 raw value라도 Register/Field가 다르면 의미가 다르다.

---

## 27. 현재 Debugger 관찰 대상

제공된 Day 4 자료의 권장 항목:

```text
TCD[n].SADDR
TCD[n].SOFF
TCD[n].ATTR
TCD[n].NBYTES
TCD[n].SLAST
TCD[n].DADDR
TCD[n].DOFF
TCD[n].CITER
TCD[n].DLASTSGA
TCD[n].CSR
TCD[n].BITER

ES
ERQ
INT
ERR
HRS
```

구조적으로 연결해서 본다.

```text
SSRT
→ START
→ ACTIVE
→ SADDR/DADDR 진행
→ CITER 감소
→ Major completion
→ final adjustment
→ CITER reload
→ DONE
```

---

## 28. 현재 실습에서 사용된 값

### Cookbook 문자열

```text
SADDR     = &TCD0_Source[0]
SOFF      = +1
SSIZE     = 8-bit
SMOD      = 0

DADDR     = &TCD0_Dest
DOFF      = 0
DSIZE     = 8-bit
DMOD      = 0

NBYTES    = 1
CITER     = 11
BITER     = 11
SLAST     = -11
DLASTSGA  = 0
```

제공된 실행 기록:

```text
최종 Destination = 'd' = 0x64
```

### 8-bit 배열 복사

```text
SADDR     = &source[0]
SOFF      = +1
SSIZE     = 8-bit
SMOD      = 0

DADDR     = &destination[0]
DOFF      = +1
DSIZE     = 8-bit
DMOD      = 0

NBYTES    = 1
CITER     = 16
BITER     = 16
SLAST     = -16
DLASTSGA  = -16
```

제공된 실행 기록:

```text
destination[0..15] = source[0..15]
```

이 실행 기록은 현재 입력 자료의 `supplied` evidence로 유지한다.

---

## 29. 잘못 설정했을 때 확인 순서

현재 자료가 제안한 Register 중심 순서:

```text
1. SADDR/DADDR가 실제 SRAM object를 가리키는가?
2. SSIZE/DSIZE가 C type 크기와 맞는가?
3. SOFF/DOFF가 transfer size/alignment와 맞는가?
4. NBYTES가 transfer width와 일관적인가?
5. CITER/BITER 초기값이 일관적인가?
6. 이전 DONE/Error 상태가 남아 있지 않은가?
7. SSRT 후 START/ACTIVE가 retire하는가?
8. ES.VLD가 set되는가?
9. SAE/SOE/DAE/DOE/NCE/SGE 등 세부 Error는 무엇인가?
10. Scatter-Gather라면 next TCD alignment가 맞는가?
11. Peripheral-trigger라면 DMAMUX와 ERQ를 분리해서 확인하는가?
```

---

## 30. 미검증 항목 — OPEN-006

다음은 현재 source에서 설명이 있으나 최신 기준 검증 전이다.

### 최신 RM

- eDMA Channel 수
- eDMA Base Address / Common Register offset
- TCD 32-byte size와 memory spacing
- TCD offset 전체
- Command Register exact field layout
- WORZ exact Access Type
- START/ACTIVE/DONE exact access semantic
- CITER reload timing
- `SMOD/DMOD` exact Encoding/alignment
- `DLASTSGA` dual-purpose 조건
- Scatter-Gather next TCD alignment/error
- BWC exact Encoding와 적용 예외
- ES exact field/condition
- DMAMUX CHCFG layout
- Periodic Trigger 지원 Channel

### 현재 RTD Header

- 실제 DMA instance symbol
- 실제 DMAMUX instance symbol
- eDMA typedef
- TCD struct/union member 이름
- `DMA_TCD_*` macro
- Common Register macro
- DMAMUX macro

### Runtime

- GitHub 후보본 기준 문자열 실습 재현
- 배열 복사 재현
- CITER 감소 관찰값 기록
- DONE/ES/ERR 실제 Register View
- DMA Interrupt
- Peripheral-trigger
- Scatter-Gather
- BWC
- Error injection

---

## 31. Tracking Origin

```text
2026-08-08 / day04_s32k144_edma_detailed_v2.0.md
```

이 항목은 기존 `baseline-import` 항목과 달리 실제 Reference 추가 날짜와 출처를 보존한다.

관련 자료:

- [eDMA Document Index](../../../references/s32k144-edma-document-index.md)
- [Register Master Index](register-index.md)
- [Raw Value Catalog](raw-value-catalog.md)
- [Open Issues](open-issues.md)

후속 Lab/Example은 Register Reference의 최초 출처를 대체하지 않고 Related Evidence로 연결한다.
