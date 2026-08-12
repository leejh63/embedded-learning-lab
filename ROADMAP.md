# Learning Roadmap

학습 순서는 실제 실습 진행 상황과 장비 가용성에 따라 조정합니다.

## Phase 1. GPIO와 하드웨어 기초

- [ ] 전압, 전류, 저항 및 전력
- [x] 디지털 입력 임계 전압
- [x] Pull-up과 Pull-down
- [ ] Push-pull과 Open-drain
- [x] S32K144 Pin Multiplexing
- [x] GPIO 입력 및 출력 레지스터
- [x] LED와 스위치 실습
- [ ] 출력 전압과 주기 측정

관련 문서:

- [GPIO Register 구조](curriculum/s32k144/gpio/gpio-registers-and-pin-control.md)
- [GPIO Polling 실습](labs/s32k144/gpio-input-output-polling.md)
- [GPIO 예제 코드](examples/s32k144/gpio-polling-edge-toggle/)

## Phase 2. Clock와 Interrupt

- [ ] Clock Source
- [ ] PLL과 Divider
- [ ] Peripheral Clock
- [ ] NVIC
- [ ] Interrupt Flag
- [ ] ISR 작성
- [ ] Interrupt Latency 측정

## Phase 3. Timer, PWM 및 ADC

- [ ] Counter와 Prescaler
- [ ] Output Compare
- [ ] PWM
- [ ] ADC 기준 전압과 분해능
- [ ] Sampling Time
- [ ] 측정 오차 분석

## Phase 4. UART, SPI 및 CAN

- [x] UART Frame, 8-N-1, Baud Rate와 Oversampling
- [x] S32K144 LPUART1 Polling 기반 한 글자 Board Control
- [ ] UART Non-blocking / Interrupt / Ring Buffer Target 구현
- [ ] UART DMA Target 구현
- [ ] UART Line Command Target 통합
- [ ] SPI CPOL과 CPHA
- [ ] Logic Analyzer 분석
- [ ] CAN Bit Timing
- [ ] CAN Transceiver와 종단 저항
- [ ] Error Frame과 Bus-off

UART 관련 문서:

- [UART Document Index](references/s32k144-uart-document-index.md)
- [UART Command Board Control Lab](labs/s32k144/uart-command-board-control.md)
- [UART Command Board Control Example](examples/s32k144/uart-command-board-control/)

`Logic Analyzer 분석`, UART IRQ/DMA Target Runtime, line-command Target integration은
현재 완료 처리하지 않는다.

## Phase 5. DMA, Memory 및 Boot

- [ ] DMA
- [ ] Startup Code
- [ ] Vector Table
- [ ] Flash와 SRAM
- [ ] Stack과 Heap
- [ ] Linker Script
- [ ] Reset과 Watchdog

## Phase 6. FreeRTOS와 동시성

- [ ] Task Scheduling
- [ ] Queue
- [ ] Semaphore와 Mutex
- [ ] ISR과 Task 역할 분리
- [ ] Race Condition
- [ ] Stack과 CPU 부하

## Phase 7. 진단과 Fail-Safe

- [ ] Timeout
- [ ] Heartbeat와 Alive Counter
- [ ] CRC와 E2E Protection
- [ ] Fail-Safe와 Fail-Silent
- [ ] Degraded Mode
- [ ] Fault Injection

## Phase 8. S32K344 확장

- [ ] S32K144와 Clock 구조 비교
- [ ] S32K1 RTD와 S32K3 RTD 비교
- [ ] Cortex-M4와 Cortex-M7 비교
- [ ] Cache와 MPU
- [ ] CAN FD
- [ ] 기존 실습 이식
