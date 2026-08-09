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
last_verified: 2026-08-09
---
# S32K144 Register Reference Change Log

Git commit history가 파일 변경의 정본이며, 이 문서는 **의미가 바뀌는 기술적 변경**만 요약한다. ZIP 배포용 SHA Manifest는 GitHub Living Reference에 이관하지 않는다.

### Version policy

이 문서는 한 번 만들고 끝나는 문서가 아니라 **학습과 검증이 누적될수록 증가하는 Living Document**다.

버전 규칙:

```text
v1.0  기존 Dictionary를 GitHub Living Reference의 초기 기준선으로 이관
v1.1  기존 Register 설명 보강 또는 오류 수정
v1.x  ADC/UART/SPI/CAN 등 새 Peripheral 추가
v2.0  문서 구조 자체의 큰 변경 또는 S32K344 비교 체계 통합
```

기존 내용을 덮어쓰면서 근거를 잃지 않는다. 의미가 바뀐 항목은 `open-issues.md`와 이 Change Log에 변경 이유를 남긴다.

---

### v1.0 — 2026-08-07

초기 기준선을 작성했다.

포함 범위:

- Register와 memory-mapped I/O의 기본 개념
- RTD `IP_` peripheral symbol의 의미
- `->`, pointer, base address, offset
- hexadecimal/binary literal, `u`, `UL`
- bit, field, mask, shift, encoding
- RW/RO/WO/WORZ
- W1C 및 W0C/W1S/W0S/W1T/W0T 일반 semantic
- Read-Modify-Write와 command register 주의사항
- `volatile`, reserved, reset value
- GPIO / PORT / PCC
- WDOG
- SCG / SOSC / SPLL / RUN clock
- LPIT
- NVIC / SCB / VTOR / Vector Table
- startup assembly symbol과 SIM_CHIPCTL
- 초기 기준선에 포함된 raw value decode catalog
- Register master index

#### v1.0에서 발견한 중요 이슈

`SOSCCFG=0x24`의 `RANGE=2` 설정은 Cookbook과 현재 기준선 코드에 존재한다. 최신 Data Sheet Rev.15에서는 8 MHz가 RANGE 경계에 걸리고, Rev.13의 SPLL guideline은 high-range 사용을 지시하는 내용이 있어 `0x34`가 correction candidate다.

따라서 `0x24`를 오류로 단정하거나 자동 수정하지 않고 `OPEN-001`로 남겼다.

---

### v1.1 — 2026-08-08

Day 4 eDMA 학습 자료에서 처음 등장한 eDMA/DMAMUX 범위를 Living Reference에 추가했다.

추가:

- `edma-dmamux-registers.md`
- eDMA Controller command/status 항목
- Channel TCD `SADDR`~`BITER`
- `START/ACTIVE/DONE`
- `CITER/BITER`
- `SMOD/DMOD`
- `DLASTSGA`와 Scatter-Gather
- `BWC`
- DMAMUX `SOURCE/TRIG/ENBL`
- eDMA 관련 Raw Value Decode
- eDMA/DMAMUX Glossary
- `OPEN-006`

추적 시작점:

```text
2026-08-08 / Day 4 eDMA source
```

기존 Dictionary 항목과 달리 `baseline-import`로 소급하지 않는다.

현재 Day 4 문서에 기록된 문자열 전송 및 `uint8_t[16]` 배열 복사 성공은 `Runtime=supplied`로 보존했다. 최신 S32K1xx RM Rev.14.2, 실제 RTD Header, GitHub 후보본 Target 재실행을 아직 수행하지 않았으므로 Document/Header/Runtime을 `verified/observed`로 과승격하지 않았다.

---

### v1.2 — 2026-08-09

Day 5 FTM/PWM 학습 자료에서 FTM Register 범위를 Living Reference에 추가했다.

추가:

- `ftm-core-registers.md`
- `ftm-pwm-sync-output-registers.md`
- `ftm-fault-filter-config-registers.md`
- FTM Core `SC/CNT/MOD/CnSC/CnV/CNTIN/STATUS/MODE`
- Synchronization / Write Buffer / Output Control / Complementary PWM / Deadtime
- Fault / Input Filter / Quadrature / Debug / Global Time Base
- FTM 관련 Raw Value Decode
- Register Master Index FTM coverage
- `OPEN-007`

추적 시작점:

```text
2026-08-09 / Day 5 FTM source
```

현재 검증된 Runtime evidence:

```text
Build PASS
Board functional run PASS
IP_FTM0 symbol usable
C1SC offset 0x14 / C1V offset 0x18 access usable in the verified code
FTM0_CH1 / PTD16 PWM brightness control functional
```

하지만 다음은 별도 검증으로 유지한다.

```text
Rev.14.2 FTM field-level direct comparison
actual MCU Mask Set / Errata
exact selected PCC/CSC preprocessor branch
Debugger register snapshot
PWM frequency/duty waveform measurement
advanced synchronization/fault/filter/quadrature runtime tests
```

따라서 Core 항목에는 Runtime evidence를 연결하되 Advanced Register의 상세 설명을 Runtime verified로 과승격하지 않는다.

통합 검수에서 FTM Concept/Core Reference의 문서 전체 Front Matter는 보수적으로 미검증 상태를 유지하도록 정리했다. 실제 Build/Board 성공은 Lab/Example과 `register-index.md`의 항목별 `Runtime` evidence로 추적한다. 또한 현재 검증 코드에서 직접 사용하지 않은 `CNTIN`, Advanced `SC/CnSC/MODE` Field는 `not-used`로 분리했다.

---

### Phase 4 독립 검수 반영

- 기존 Dictionary 항목의 추적 시작점을 과거 과제/실습 번호가 아닌 `baseline-import`로 통일했다.
- `register-index.md` 상태값을 고정 enum으로 정리했다.
- LPIT 최신 Revision access semantic 재검증을 `OPEN-005`로 분리했다.
- README에 Register 최소 기록 단위와 자료 적용 원칙을 복원했다.
- Dictionary는 Lab과 연결될 수 있지만 Lab 순서에 종속되지 않는다는 원칙을 명시했다.

### 앞으로 항목을 추가할 때

새로운 Register가 처음 등장하면 다음 세 파일은 반드시 같이 갱신한다.

```text
해당 Peripheral Register Reference
raw-value-catalog.md                  (raw value가 있으면)
register-index.md                     (항상)
```

새로운 일반 개념이 등장하면:

```text
register-access-fundamentals.md 또는 glossary.md
```

문서/버전 충돌이 생기면:

```text
open-issues.md
```

에 추가한다.

---

### S32K344 확장 원칙

이 문서의 일반 개념은 S32K344에도 재사용할 수 있다.

재사용 가능한 부분 예:

- memory-mapped I/O
- register / field / mask / encoding
- RW/RO/W1C 등 access semantic
- RMW 위험
- `volatile`
- interrupt / vector / priority 기본 구조
- clock source / divider / mux / gate 개념

그러나 다음은 **S32K144 값을 S32K344에 복사해서는 안 된다.**

- Peripheral base address
- Register layout와 bit position
- IRQ number
- Clock tree와 divider encoding
- Pin MUX
- Reset value
- Electrical limits
- RTD Header symbol

따라서 S32K344 실습에 들어갈 때는 같은 문서 양식을 사용하되 `S32K344 device-specific` 항목을 별도 확인하여 비교표로 추가한다.

### LPIT Interrupt 자료 연계 — 2026-08-07

- Interrupt 일반 개념을 `curriculum/s32k144/interrupts/`로 분리했다.
- LPIT IRQ 실습, 예제 코드, Vector Table Debugging, Interrupt Reference Index를 별도 문서로 구성했다.
- 기존 Register 항목의 `Tracking origin=baseline-import`는 변경하지 않았다.
- Day/과제 번호를 Register Reference 버전 체계로 사용하지 않는다.
- `PROJECT-001`, `OPEN-005`, `CORRECTION-001/002`를 관련 문서에 연결했다.
- Cookbook의 40 MHz LPIT 설명과 Interrupt example `TVAL=80,000,000`의 불일치를 `SOURCE-CONFLICT-001`로 Reference Index에 기록했다.
