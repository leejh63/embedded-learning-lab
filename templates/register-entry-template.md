---
title: Register Reference Entry Template
document_type: template
status: draft
target_mcu:
  - S32K144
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
last_verified: 2026-08-07
---
# Register Reference Entry Template

새 Register/Field를 Living Reference에 추가할 때 사용하는 표준 템플릿이다. `Coverage`와 `Verification`을 분리하고, Reference에 추가된 시점과 근거 출처를 추적한다. Lab은 관련성이 있을 때만 별도로 연결하며 Reference의 출처와 동일시하지 않는다.

아래 양식을 복사하여 ADC/UART/SPI/CAN/FTM/DMA 등 새로운 Register를 추가한다.

---

## `[MODULE]_[REGISTER]`

### 1. 한 줄 정의

> 이 Register는 ______ 모듈에서 ______ 기능을 설정/상태 확인하기 위해 사용한다.

---

### 2. Module

| 항목 | 내용 |
|---|---|
| Module 정식 이름 | |
| 약어 | |
| 하드웨어 역할 | |
| 현재 Instance | |
| 현재 RTD Symbol | `IP_...` |
| Base Address | |
| Clock source | |
| Interface Clock | |
| Functional Clock | |

---

### 3. Register

| 항목 | 내용 |
|---|---|
| Register 정식 이름 | |
| Member 이름 | |
| Offset | |
| Width | |
| Access | |
| Reset Value | |
| 설정 가능 조건 | |

---

### 4. Field Table

| Bits | Field | Access | Reset | 0 의미 | 1/Encoding 의미 |
|---:|---|---|---:|---|---|
| | | | | | |

---

### 5. Field 상세

#### `[FIELD_A]`

- 존재 이유:
- 0일 때:
- 1일 때:
- 다른 Field와 의존 관계:
- Enable 중 변경 가능 여부:
- 잘못 설정 시 증상:

---

### 6. 현재 코드

```c

```

---

### 7. Raw Value Decode

```text
raw = 0x........
```

```text
Field A =
Field B =
```

Encoding 적용:

```text

```

---

### 8. 실제 Hardware 동작

```text
CPU write
   ↓
Register
   ↓
Field
   ↓
Hardware block
   ↓
실제 signal/state
```

---

### 9. 초기화 순서

```text
1.
2.
3.
```

---

### 10. Access Type 주의

- RW/RO/W1C/WORZ 등:
- RMW 사용 가능 여부:
- Reserved bit:
- Read-after-write 필요 여부:

---

### 11. Debugger 확인

```text
Register View:
Watch:
예상값:
```

---

### 12. 실패 조건

| 잘못된 설정 | 예상 현상 | 확인 Register |
|---|---|---|
| | | |

---

### 13. 근거

- Reference Manual Revision / Chapter / Section:
- Data Sheet Section:
- Errata:
- RTD Header:
- Cookbook:
- Schematic:

---

### 14. 확인 상태

```text
Coverage:
Document:
Header:
Runtime:
Scope:
tracking_origin:
```

```text
[ ] 최신 RM 확인
[ ] Data Sheet 확인
[ ] Errata 확인
[ ] RTD Header 확인
[ ] 실제 debugger 확인
[ ] 실제 측정 확인
```

---

### 15. 관련 문서

- Concept:
- Lab/Example:
- Debugging:

---

### 16. Open Issue

- 없음 / ISSUE-ID:
