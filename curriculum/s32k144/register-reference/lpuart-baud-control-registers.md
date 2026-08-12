---
title: S32K144 LPUART BAUD and CTRL Register Reference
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
  code_tested: true
  register_checked: false
  hardware_tested: true
  measured: false
  fault_tested: false
last_verified: 2026-08-12
---

# S32K144 LPUART BAUD and CTRL Register Reference

> [!IMPORTANT]
> 이 파일은 Day 7 입력 자료를 Living Reference 형식으로 재배치한 후보본이다.
> 입력 자료의 세부 Register 설명은 구 S32K144 Reference Manual 자료와 Cookbook을 포함한다.
> 현재 RTD Header와 최신 S32K1xx RM을 field-by-field로 직접 대조하지 않았으므로
> `Document/Header verified` 상태로 올리지 않는다.

## 1. 역할

이 문서는 LPUART의 다음 두 Register를 조회하기 위한 Reference다.

```text
BAUD @ +0x10
CTRL @ +0x18
```

Concept 설명은 다음 문서에서 담당한다.

- [LPUART Clock, Baud, Oversampling and Resynchronization](../uart/lpuart-clock-baud-oversampling-and-resynchronization.md)
- [LPUART TX/RX Data Path and Status Semantics](../uart/lpuart-tx-rx-data-path-and-status.md)

## 2. 현재 Day 7 사용값

현재 실제 코드:

```text
LPUART Functional Clock = 8 MHz
BAUD.OSR field          = 15
Actual OSR              = 16x
BAUD.SBR                = 52
Target Baud             = 9600
Calculated Baud         ≈ 9615.38

CTRL.TE = 1
CTRL.RE = 1

Parity     = disabled
Interrupt  = disabled
DMA        = disabled
FIFO       = baseline에서 사용하지 않음
```

현재 코드는 Cookbook raw literal을 직접 쓰지 않고
가능하면 현재 Header macro를 사용하고,
Header naming 차이가 있을 경우 최소 Local field macro를 둔다.

## 3. LPUART 핵심 Offset 관계

입력 Stage 7A/7B가 사용하는 핵심 offset:

| Register | Offset | 역할 |
|---|---:|---|
| BAUD | `0x10` | Baud / oversampling / stop / DMA request 관련 설정 |
| STAT | `0x14` | Live status, event/error, 일부 control |
| CTRL | `0x18` | TX/RX enable, frame/parity, IRQ enable, loop/polarity |
| DATA | `0x1C` | Write=TX path, Read=RX path |

이 파일에서는 BAUD와 CTRL만 정본으로 다룬다.

## 4. BAUD Register

### 4.1 Offset

```text
BAUD @ LPUART base + 0x10
```

입력 Stage 7A가 명시한 offset이다.

### 4.2 Reset Value

입력 Stage 7A에는 `BAUD reset value` 항목은 존재하지만
후보 패키지 본문에 numeric reset value가 보존되어 있지 않다.

따라서:

```text
BAUD Reset Value = 추가 확인 필요
```

로 유지한다.

최신 S32K1xx RM과 현재 Header를 직접 대조하기 전
추측값을 넣지 않는다.

## 5. BAUD Field 분류

입력 Stage 7A에서 추적하는 Field:

| Field | 역할 | 현재 Day 7 | 상세 위치 검증 |
|---|---|---|---|
| MAEN1 / MAEN2 | Match Address 기능 관련 | 사용 안 함 | 추가 확인 필요 |
| M10 | 확장 data length 관련 | 사용 안 함 | 추가 확인 필요 |
| OSR | Oversampling Ratio 설정 | `15` | 현재 코드에서 `[28:24]` 사용 |
| TDMAE | TX DMA Request Enable | `0` | 추가 확인 필요 |
| RDMAE | RX DMA Request Enable | `0` | 추가 확인 필요 |
| RIDMAE | Idle 관련 DMA behavior | 사용 안 함 | 추가 확인 필요 |
| MATCFG | Match configuration | 사용 안 함 | 추가 확인 필요 |
| BOTHEDGE | Sampling edge 관련 설정 | `0` | 추가 확인 필요 |
| RESYNCDIS | Resynchronization disable control | `0` | 추가 확인 필요 |
| LBKDIE | LIN Break Detect DMA/IRQ 관련 | 사용 안 함 | 추가 확인 필요 |
| RXEDGIE | RX Active Edge 관련 | 사용 안 함 | 추가 확인 필요 |
| SBNS | Stop Bit Number | `0` → 현재 학습에서 1 stop | 추가 확인 필요 |
| SBR | Baud Rate Modulo Divisor | `52` | 현재 코드에서 `[12:0]` 사용 |

이 표는 **입력 패키지의 field coverage를 잃지 않기 위한 색인**이다.
현재 Day 7에서 사용하지 않은 Field의 exact bit position/encoding은
최신 자료 대조 전까지 확정하지 않는다.

## 6. `OSR`

현재 실제 코드가 직접 보존한 field 위치:

```text
BAUD.OSR [28:24]
```

현재 값:

```text
OSR field = 15
Actual oversampling ratio = OSR + 1 = 16
```

현재 코드의 fallback macro:

```c
#define UART_BAUD_OSR_SHIFT_LOCAL (24u)
#define UART_BAUD_OSR_WIDTH_MASK  (0x1Fu)
```

중요:

```text
Field value 15
≠
15x

Actual ratio
= 16x
```

이다.

## 7. `SBR`

현재 실제 코드가 직접 보존한 field:

```text
BAUD.SBR [12:0]
```

현재 값:

```text
SBR = 52
```

current fallback mask:

```c
#define UART_BAUD_SBR_WIDTH_MASK (0x1FFFu)
```

현재 Baud 계산:

```text
8,000,000 / (16 × 52)
≈ 9615.38 baud
```

SBR=0의 operational 의미를 단순히 수학적인 divide-by-zero로 처리하지 않는다.
입력 Stage 7A도 정상 Baud Generator operation에서는
current RM의 유효 divider 조건을 따르도록 경계를 둔다.

정확한 유효 범위는 최신 RM 확인 대상이다.

## 8. `SBNS`

입력 Stage 7A와 현재 코드의 해석:

```text
SBNS = 0
→ 현재 Day 7에서 1 Stop Bit
```

현재 Frame:

```text
8-N-1
```

이다.

다른 mode/format dependency는 최신 RM 확인 대상이다.

## 9. `BOTHEDGE`

현재 baseline:

```text
BOTHEDGE = 0
Actual OSR = 16x
```

입력 Stage 4/7A는 낮은 OSR 영역에서 BOTHEDGE 조건이 중요할 수 있음을 설명한다.

그러나 정확한 mandatory/allowed 범위는
입력 자료의 Draft RM 조건을 최신 규칙으로 그대로 복사하지 않고:

```text
추가 확인 필요
```

로 유지한다.

## 10. `RESYNCDIS`

현재 실제 코드에서 BAUD의 다른 bit를 set하지 않으므로
입력 학습 해석에서는:

```text
RESYNCDIS = 0
→ Resynchronization 사용 가능
```

으로 이해한다.

Resynchronization의 개념:

```text
Frame 내부 유효 falling edge
→ Receiver sampling phase correction 기회
```

이다.

하지만 edge가 없는 data pattern이 존재할 수 있으므로
worst-case baud mismatch 자체를 해결하는 기능으로 과장하지 않는다.

## 11. `TDMAE` / `RDMAE`

현재 Day 7 baseline:

```text
TDMAE = 0
RDMAE = 0
```

즉 LPUART DATA service를 eDMA request로 넘기지 않는다.

중요한 역할 구분:

```text
TE / RE
= Transmitter / Receiver Hardware 활성

TDMAE / RDMAE
= 해당 service condition을 DMA request path에 연결
```

DMA 자체는 후속 Stage에서 다룬다.

## 12. BAUD Raw Value `0x0F000034`

입력 Stage 7A와 Cookbook 계보에서는 다음 raw value를 분석한다.

```text
BAUD = 0x0F000034
```

입력 패키지가 보존한 핵심 decode:

```text
OSR       = 15 → actual 16x
SBR       = 52
SBNS      = 0 → 1 stop
BOTHEDGE  = 0
RESYNCDIS = 0
TDMAE     = 0
RDMAE     = 0
```

현재 실제 코드에서는 이 raw literal을 직접 쓰지 않고:

```c
IP_LPUART1->BAUD =
      UART_BAUD_OSR(LPUART1_OSR_FIELD_VALUE)
    | UART_BAUD_SBR(LPUART1_SBR_VALUE);
```

형태로 Field 의미를 보존한다.

따라서 Raw Catalog의 역할은:

```text
과거 raw value를 역조회
```

이고,
새 코드에서 raw literal을 권장하는 것이 아니다.

## 13. BAUD Programming Order

입력 Stage 7A와 현재 코드가 공유하는 기본 순서:

```text
1. Transmitter / Receiver disable
2. BAUD / format 관련 설정
3. CTRL 설정
4. TE / RE enable
```

현재 코드:

```c
IP_LPUART1->CTRL = 0u;
IP_LPUART1->BAUD = ...;
IP_LPUART1->CTRL = UART_CTRL_TE_MASK | UART_CTRL_RE_MASK;
```

이는 BAUD 설정 중 TX/RX를 끈 상태로 두는 구조다.

정확히 어떤 BAUD field가 어떤 enable 상태에서만 변경 가능한지는
최신 RM의 programming rule을 최종 기준으로 한다.

## 14. CTRL Register

### 14.1 Offset

```text
CTRL @ LPUART base + 0x18
```

입력 Stage 7A가 명시한 offset이다.

### 14.2 Reset Value

입력 Stage 7A에는 `CTRL reset value` 항목이 있으나
후보 패키지 본문에는 numeric reset value가 구체적으로 보존되지 않았다.

따라서:

```text
CTRL Reset Value = 추가 확인 필요
```

로 유지한다.

## 15. CTRL Field 분류

입력 Stage 7A에서 추적하는 주요 Field:

| Field | 역할 | 현재 Day 7 |
|---|---|---|
| TE | Transmitter Enable | `1` |
| RE | Receiver Enable | `1` |
| PE | Parity Enable | `0` |
| PT | Parity Type | PE=0이므로 baseline에서 사용하지 않음 |
| M | Character length 관련 | `0` |
| M7 | 7-bit mode 관련 | `0` |
| TIE | TX data service Interrupt Enable | `0` |
| TCIE | Transmission Complete Interrupt Enable | `0` |
| RIE | RX data service Interrupt Enable | `0` |
| ILIE | Idle Line Interrupt Enable | `0` |
| ORIE | Overrun Interrupt Enable | `0` |
| NEIE | Noise Error Interrupt Enable | `0` |
| FEIE | Framing Error Interrupt Enable | `0` |
| PEIE | Parity Error Interrupt Enable | `0` |
| TXINV | TX polarity inversion | `0` |
| TXDIR | Single-wire TX direction 관련 | `0` |
| LOOPS | Loop / single-wire control 관련 | `0` |
| RSRC | Loop/source 관련 | `0` |
| RWU / WAKE | Receiver wake 관련 | 사용 안 함 |

입력 Stage 7A에는 이보다 더 많은 dependency가 존재하지만
현재 baseline과 직접 연결되지 않는 exact bit/encoding은
최신 RM 대조 전까지 별도 확정하지 않는다.

## 16. `TE`

현재 실제 코드 fallback bit 위치:

```text
CTRL.TE = bit 19
```

현재:

```text
TE = 1
```

의미:

```text
Transmitter Hardware 활성
```

이다.

TE가 1이라는 사실만으로
TX Interrupt나 DMA가 활성이라는 뜻은 아니다.

## 17. `RE`

현재 실제 코드 fallback bit 위치:

```text
CTRL.RE = bit 18
```

현재:

```text
RE = 1
```

의미:

```text
Receiver Hardware 활성
```

이다.

현재 RX Data service는 Polling이 담당한다.

## 18. `PE` / `PT`

현재 Day 7:

```text
PE = 0
→ No Parity
```

따라서 `PT`는 baseline Frame 해석에서 의미를 사용하지 않는다.

현재 Frame:

```text
8-N-1
```

이다.

Parity mode를 확장할 때 PE/PT dependency를 다시 확인한다.

## 19. `M`, `M7`, `M10`

입력 Stage 7A는 character size 설정에서
`M`, `M7`, `M10` dependency를 별도 항목으로 추적한다.

현재 baseline:

```text
M  = 0
M7 = 0
M10 = 사용하지 않음
```

그리고 low 8-bit character를 송수신한다.

9/10-bit 또는 다른 character length로 확장할 경우
BAUD/CTRL/DATA의 여러 field가 함께 연동되므로
한 field만 독립적으로 바꾸지 않는다.

정확한 조합표는 최신 RM 확인 대상이다.

## 20. Interrupt Enable Bit의 의미

가장 중요한 규칙:

```text
Interrupt Enable Bit가 Flag를 만들어 내는 것이 아니다.
```

입력 Stage 7A:

```text
RDRF
→ Peripheral receive condition

RIE
→ RDRF 계열 condition을 CPU IRQ request에 연결

TDRE
→ Peripheral transmit service condition

TIE
→ TDRE 계열 condition을 CPU IRQ request에 연결

TC
→ Peripheral transmission complete condition

TCIE
→ TC condition을 CPU IRQ request에 연결
```

따라서:

```text
Flag / condition
```

과:

```text
IRQ enable
```

을 분리한다.

## 21. `TIE`와 `TDRE`

```text
TDRE
= 다음 TX data service condition

TIE
= 해당 condition을 Interrupt path로 사용하도록 enable
```

현재 baseline:

```text
TIE = 0
```

이므로 CPU는:

```text
while (TDRE == 0)
{
}
```

Polling으로 기다린다.

## 22. `RIE`와 `RDRF`

```text
RDRF
= RX data service condition

RIE
= 해당 condition을 Interrupt path로 연결
```

현재 baseline:

```text
RIE = 0
```

이며 main/polling function이 `RDRF`를 직접 확인한다.

## 23. `TCIE`와 `TC`

```text
TC
= Physical transmission complete condition

TCIE
= TC condition을 CPU Interrupt request에 연결
```

현재 baseline은 TC Interrupt를 사용하지 않는다.

## 24. Error Interrupt Enables

입력 Stage 7A는 다음 field를 구분한다.

```text
ORIE
NEIE
FEIE
PEIE
```

이들은 각각 error condition의 IRQ 연결과 관련된 field로 추적한다.

현재 baseline에서는 모두 0이고
Polling receive path에서 실제 코드가 직접 처리하는 것은 `OR`뿐이다.

NF/FE/PF의 실제 error-aware policy는 후속 Stage로 분리한다.

## 25. `TXINV`, `TXDIR`, `LOOPS`, `RSRC`

이 field들은 current Day 7 기본 two-wire UART에는 사용하지 않는다.

현재 baseline:

```text
PTC7 = TX
PTC6 = RX
Normal polarity
Normal two-wire operation
```

따라서 advanced loop/single-wire/polarity 기능은
coverage만 등록하고 runtime verified로 표시하지 않는다.

## 26. Cookbook Raw CTRL `0x000C0000`

입력 Stage 7A는 Cookbook raw value:

```text
CTRL = 0x000C0000
```

을 다음 핵심으로 해석한다.

```text
bit19 TE = 1
bit18 RE = 1

Parity = disabled
IRQ    = disabled
기본 two-wire 8-bit 동작
```

현재 실제 코드는 raw value 대신:

```c
IP_LPUART1->CTRL =
      UART_CTRL_TE_MASK
    | UART_CTRL_RE_MASK;
```

를 사용한다.

## 27. 현재 코드의 Header Compatibility 방식

실제 코드의 원칙:

```text
현재 RTD Header에 정식 Field Macro가 있으면 우선 사용

없거나 Naming이 다른 경우
→ Hardware field 위치를 이용한 Local Macro
```

예:

```c
#if defined(LPUART_CTRL_TE_MASK)
    #define UART_CTRL_TE_MASK LPUART_CTRL_TE_MASK
#else
    #define UART_CTRL_TE_BIT_LOCAL (19u)
    #define UART_CTRL_TE_MASK (1UL << UART_CTRL_TE_BIT_LOCAL)
#endif
```

이 구조를 이용해
Cookbook의 구 raw register literal과 현재 코드의 의미를 분리한다.

단, 이 Compatibility fallback이 최신 Header 전체 field 정의를 검증했다는 뜻은 아니다.

## 28. 현재 검증 상태

| 항목 | 상태 |
|---|---|
| 실제 코드 Build | PASS |
| 실제 Board 명령 동작 | PASS |
| `IP_LPUART1->BAUD` 접근 | code-used |
| `IP_LPUART1->CTRL` 접근 | code-used |
| OSR local fallback `[28:24]` | supplied by verified code |
| SBR local fallback `[12:0]` | supplied by verified code |
| TE local fallback bit 19 | supplied by verified code |
| RE local fallback bit 18 | supplied by verified code |
| 최신 RM field-by-field 대조 | Pending |
| 현재 RTD Header 전체 field macro 대조 | Pending |
| BAUD/CTRL register snapshot | Pending |
| Advanced field runtime | Not used |

`code-tested`는 현재 baseline 코드가 동작했다는 뜻이며
BAUD/CTRL의 모든 field가 공식 문서 검증되었다는 뜻이 아니다.

## 29. Living Reference 등록 후보

`register-index.md` 최종 통합 시 다음 항목을 추가한다.

```text
LPUART BAUD (OSR/SBR/SBNS/BOTHEDGE/RESYNCDIS)
LPUART BAUD DMA/match/edge-related fields
LPUART CTRL TE/RE
LPUART CTRL frame/parity fields
LPUART CTRL interrupt enable fields
LPUART CTRL loop/polarity/wake fields
```

Tracking origin:

```text
2026-08-12 / Day 7 UART source
```

Issue:

```text
UART current-Revision / RTD field verification
→ 최종 통합 시 OPEN 항목으로 등록
```

## 30. Raw Value Catalog 등록 후보

최종 통합 시 다음 두 값을 `raw-value-catalog.md`에 추가한다.

### `0x0F000034` — Cookbook LPUART BAUD

```text
OSR=15(actual16)
SBR=52
SBNS=0
BOTHEDGE=0
RESYNCDIS=0
TDMAE=0
RDMAE=0
```

### `0x000C0000` — Cookbook LPUART CTRL

```text
TE=1
RE=1
나머지 baseline field = 0
```

새 구현에서는 raw literal 대신 current field macro 사용을 우선한다.

## 31. 미검증 항목

- BAUD numeric reset value
- CTRL numeric reset value
- BAUD의 모든 field exact bit position
- CTRL의 TE/RE 외 모든 field exact bit position
- MAEN1/MAEN2/MATCFG exact behavior
- M/M7/M10 exact character-size dependency
- RIDMAE exact behavior
- LBKDIE / RXEDGIE exact request behavior
- 낮은 OSR에서 BOTHEDGE exact programming rule
- RESYNCDIS exact device-specific resync rule
- Current RTD Header의 exact field macro naming
- Latest RM access condition
- Actual MCU Mask Set / Errata 영향

## 32. 참고 자료

입력 자료:

- Day 7 Stage 7A — BAUD / CTRL
- Day 7 Stage 3 — Clock / Baud
- Day 7 Stage 4 — Oversampling / Resynchronization
- 실제 Day 7 Build/Board 동작 코드
- NXP `S32K1xx Series Cookbook`, AN5413 Rev.5
- 입력 패키지가 사용한 S32K144 Reference Manual Rev.1 Draft H

후속 검증 기준:

- 저장소가 채택한 최신 S32K1xx MCU Family Reference Manual 기준선
- 현재 설치된 S32K144 LPUART Header
- 실제 S32K144EVB-Q100 환경
