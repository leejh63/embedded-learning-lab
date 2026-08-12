---
title: S32K144 Register Reference Change Log
document_type: reference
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
last_verified: 2026-08-12
---
# S32K144 Register Reference Change Log

Git commit history가 파일 변경의 정본이며, 이 문서는 **의미가 바뀌는 기술적 변경**만 요약한다.

### Version policy

```text
v1.0  기존 Dictionary를 Living Reference 초기 기준선으로 이관
v1.1  기존 Register 설명 보강 또는 오류 수정
v1.x  ADC/UART/SPI/CAN 등 새 Peripheral 추가
v2.0  문서 구조 자체의 큰 변경 또는 S32K344 비교 체계 통합
```

기존 내용을 덮어쓰면서 근거를 잃지 않는다.

---

### v1.0 — 2026-08-07

초기 기준선:

- Register/MMIO 기본 개념
- RTD `IP_` symbol
- pointer/base/offset
- bit/field/mask/encoding
- RW/RO/WO/WORZ/W1C
- RMW/volatile/reserved/reset value
- GPIO/PORT/PCC
- WDOG
- SCG/SOSC/SPLL
- LPIT
- NVIC/SCB/VTOR
- Startup/SIM
- Raw catalog
- Register master index

중요 이슈: `SOSCCFG=0x24`와 high-range correction candidate는 `OPEN-001`.

---

### v1.1 — 2026-08-08

Day 4 eDMA 학습에서 eDMA/DMAMUX 범위를 추가했다.

- `edma-dmamux-registers.md`
- eDMA command/status
- TCD `SADDR`~`BITER`
- `START/ACTIVE/DONE`
- `CITER/BITER`
- `SMOD/DMOD`
- `DLASTSGA`
- `BWC`
- DMAMUX `SOURCE/TRIG/ENBL`
- Raw decode
- Glossary
- `OPEN-006`

Tracking origin:

```text
2026-08-08 / Day 4 eDMA source
```

---

### v1.2 — 2026-08-09

Day 5 FTM/PWM 학습에서 FTM Register 범위를 추가했다.

- `ftm-core-registers.md`
- `ftm-pwm-sync-output-registers.md`
- `ftm-fault-filter-config-registers.md`
- Core `SC/CNT/MOD/CnSC/CnV/CNTIN/STATUS/MODE`
- Synchronization / Buffer / Output / Deadtime
- Fault / Filter / Quadrature / Debug
- Raw decode
- Master Index
- `OPEN-007`

Runtime evidence:

```text
Build PASS
Board functional PASS
IP_FTM0 usable
FTM0_CH1 / PTD16 PWM functional
```

---

### v1.3 — 2026-08-12

Day 7 UART 학습에서 LPUART Register 범위와 관련 일반 개념을 Living Reference에 추가했다.

신규 Register Reference:

- `lpuart-baud-control-registers.md`
- `lpuart-status-data-fifo-registers.md`

추가 범위:

```text
PCC LPUART1 PCS/CGC
PORTC PCR6/PCR7 MUX

BAUD
- OSR / SBR / SBNS
- BOTHEDGE / RESYNCDIS
- TDMAE / RDMAE / RIDMAE

CTRL
- TE / RE
- frame/parity fields
- interrupt enable fields

STAT
- TDRE / TC / RDRF / RAF
- OR / NF / FE / PF / IDLE
- W1C + R/W mixed-register 주의

DATA
- Write → TX path
- Read → RX path
- receive metadata / extended fields

FIFO / WATER
- capability / enable / empty / flush
- TXOF / RXUF
- RXCOUNT / TXCOUNT
- RXWATER / TXWATER
```

Raw catalog 추가:

```text
0x0F000034 — Cookbook LPUART BAUD
0x000C0000 — Cookbook LPUART CTRL
0x00C00000 — source-derived STAT reset
0x00C00011 — source-derived FIFO reset
0x000033FF — source-derived RIDMAE EOP response
```

Tracking origin:

```text
2026-08-12 / Day 7 UART source
```

Runtime evidence:

```text
LPUART1 / PTC6 RX / PTC7 TX
9600 / 8-N-1
Blocking Polling
1/0/t/s/h command
Build PASS
Board functional PASS
```

Reference-only / pending:

```text
FIFO/Interrupt/Ring runtime
LPUART1 exact IRQ/vector
UART DMA runtime
RX/TX exact DMAMUX source
RIDMAE EOP eDMA behavior
Stage 13 parser Target integration
Register snapshot
measurement/fault test
```

Current Revision/RTD closure는 `OPEN-009`로 추적한다.

---

### Phase 4 독립 검수 반영

- 기존 Dictionary 항목의 `Tracking origin=baseline-import` 유지
- `register-index.md` 상태값 고정 enum 유지
- Lab 순서를 Reference version 체계로 사용하지 않음
- Open Issue와 Runtime evidence를 분리

### 앞으로 항목을 추가할 때

신규 Register:

```text
해당 Peripheral Register Reference
raw-value-catalog.md (raw value가 있으면)
register-index.md
```

신규 일반 개념:

```text
register-access-fundamentals.md 또는 glossary.md
```

문서/버전 충돌:

```text
open-issues.md
```

### S32K344 확장 원칙

일반 MMIO/Register 개념은 재사용할 수 있지만 다음 S32K144 device-specific 값은
S32K344에 복사하지 않는다.

- Peripheral base address
- Register layout/bit position
- IRQ number
- Clock tree/divider encoding
- Pin MUX
- Reset value
- Electrical limits
- RTD Header symbol

### LPIT Interrupt 자료 연계 — 2026-08-07

- Interrupt 일반 개념을 별도 curriculum 문서로 분리
- LPIT IRQ Lab/Example/Vector Debugging 연결
- `PROJECT-001`, `OPEN-005`, `CORRECTION-001/002` 추적
