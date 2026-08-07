#include <stdint.h>

#include <S32K144_GPIO.h>
#include <S32K144_PORT.h>
#include <S32K144_PCC.h>
#include <S32K144_SCG.h>
#include <S32K144_LPIT.h>
#include <S32K144_WDOG.h>
#include <S32K144_NVIC.h>

/* =========================================================
 * PCC LPIT Index
 * ========================================================= */

#if defined(PCC_LPIT_INDEX)
    #define LPIT_PCC_INDEX    PCC_LPIT_INDEX
#elif defined(PCC_LPIT0_INDEX)
    #define LPIT_PCC_INDEX    PCC_LPIT0_INDEX
#else
    #error "PCC LPIT index macro is not defined."
#endif

/* =========================================================
 * GPIO
 * ========================================================= */

#define BLUE_LED_PIN          (0u)
#define BLUE_LED_MASK         (1UL << BLUE_LED_PIN)

/* =========================================================
 * LPIT
 * ========================================================= */

/*
 * SPLL_DIV2 = 40 MHz
 *
 * 1 second:
 * 40,000,000 Hz * 1 s = 40,000,000
 *
 * 이후 100 ms 실습에서는:
 * 4,000,000
 */
#define LPIT_CH0_TICKS        (40000000UL)

/* =========================================================
 * NVIC
 * ========================================================= */

/*
 * S32K144 LPIT0 Channel 0
 *
 * IRQ    = 48
 * Vector = 48 + 16 = 64
 */

#define LPIT0_CH0_IRQ         (48u)
#define LPIT0_CH0_PRIORITY    (10u)

/*
 * Cortex-M4 NVIC Register Base Addresses
 *
 * ISER : Interrupt Set-Enable Register
 * ICPR : Interrupt Clear-Pending Register
 * IPR  : Interrupt Priority Register
 */
#define NVIC_ISER_BASE        (0xE000E100UL)
#define NVIC_ICPR_BASE        (0xE000E280UL)
#define NVIC_IPR_BASE         (0xE000E400UL)

#define NVIC_ISER             ((volatile uint32_t *)NVIC_ISER_BASE)
#define NVIC_ICPR             ((volatile uint32_t *)NVIC_ICPR_BASE)
#define NVIC_IPR              ((volatile uint32_t *)NVIC_IPR_BASE)

/* =========================================================
 * Cortex-M4 Vector Table
 * ========================================================= */

/*
 * 현재 프로젝트 startup_cm4.s의 실제 정의와 동일:
 *
 *     .set VTOR_REG, 0xE000ED08
 *
 * 주의:
 * 0xE000ED08은 Vector Table base가 아니라
 * VTOR hardware register 자체의 고정 주소다.
 *
 * startup은 이후 __RAM_INTERRUPT_START를 이 register에 기록한다.
 */
#define SCB_VTOR_REG_ADDRESS  (0xE000ED08UL)
#define SCB_VTOR_REG          (*(volatile uint32_t *)SCB_VTOR_REG_ADDRESS)

#define CORE_VECTOR_COUNT     (16u)
#define LPIT0_CH0_VECTOR      (CORE_VECTOR_COUNT + LPIT0_CH0_IRQ)

/* =========================================================
 * Debug Variables
 * ========================================================= */

volatile uint32_t g_idleCounter = 0u;
volatile uint32_t g_lpitCh0IrqCount = 0u;

void LPIT0_Ch0_IRQHandler(void);

/* =========================================================
 * Watchdog
 * ========================================================= */

static void WDOG_Disable(void)
{
    /*
     * Unlock sequence
     */
    IP_WDOG->CNT = 0xD928C520u;

    /*
     * Maximum timeout
     */
    IP_WDOG->TOVAL = 0x0000FFFFu;

    /*
     * WDOG Disable
     */
    IP_WDOG->CS = 0x00002100u;
}

/* =========================================================
 * SOSC : External 8 MHz Crystal
 * ========================================================= */

static void SOSC_Init_8MHz(void)
{
    /*
     * SOSCDIV1 = /1
     * SOSCDIV2 = /1
     */
    IP_SCG->SOSCDIV = 0x00000101u;

    /*
     * Current learning-code value: RANGE = 2, HGO = 0, EREFS = 1.
     *
     * NOTE:
     * The exact RANGE choice at the 8 MHz boundary is tracked as OPEN-001.
     * Do not treat 0x24 as fully revalidated against every current RM/RTD condition.
     */
    IP_SCG->SOSCCFG = 0x00000024u;

    /*
     * SOSCCSR가 Lock 상태이면 기다림
     */
    while ((IP_SCG->SOSCCSR & SCG_SOSCCSR_LK_MASK) != 0u)
    {
    }

    /*
     * SOSC Enable
     */
    IP_SCG->SOSCCSR = SCG_SOSCCSR_SOSCEN_MASK;

    /*
     * SOSC Valid 대기
     */
    while ((IP_SCG->SOSCCSR &
            SCG_SOSCCSR_SOSCVLD_MASK) == 0u)
    {
    }
}

/* =========================================================
 * SPLL : 160 MHz
 * ========================================================= */

static void SPLL_Init_160MHz(void)
{
    /*
     * SPLLCSR가 Lock 상태이면 기다림
     */
    while ((IP_SCG->SPLLCSR &
            SCG_SPLLCSR_LK_MASK) != 0u)
    {
    }

    /*
     * Configuration 전에 SPLL Disable
     */
    IP_SCG->SPLLCSR = 0x00000000u;

    /*
     * SPLLDIV1 = /2
     * SPLLDIV2 = /4
     *
     * SPLL_CLK  = 160 MHz
     * SPLLDIV1  = 80 MHz
     * SPLLDIV2  = 40 MHz
     */
    IP_SCG->SPLLDIV = 0x00000302u;

    /*
     * PREDIV = 0 -> /1
     * MULT   = 24 -> x40
     *
     * VCO:
     * 8 MHz * 40 = 320 MHz
     *
     * SPLL_CLK:
     * 320 MHz / 2 = 160 MHz
     */
    IP_SCG->SPLLCFG = 0x00180000u;

    /*
     * SPLL Enable
     */
    IP_SCG->SPLLCSR = SCG_SPLLCSR_SPLLEN_MASK;

    /*
     * SPLL Valid 대기
     */
    while ((IP_SCG->SPLLCSR &
            SCG_SPLLCSR_SPLLVLD_MASK) == 0u)
    {
    }
}

/* =========================================================
 * Normal RUN Mode
 * ========================================================= */

static void NormalRUNMode_Init_80MHz(void)
{
    /*
     * SCS     = 6 : SPLL
     *
     * DIVCORE = 1 : /2
     * 160 / 2 = 80 MHz
     *
     * DIVBUS  = 1 : /2
     * 80 / 2 = 40 MHz
     *
     * DIVSLOW = 2 : /3
     * 80 / 3 = 26.67 MHz
     */
    IP_SCG->RCCR =
        SCG_RCCR_SCS(6u)      |
        SCG_RCCR_DIVCORE(1u) |
        SCG_RCCR_DIVBUS(1u)  |
        SCG_RCCR_DIVSLOW(2u);

    /*
     * 실제 System Clock Source가 SPLL로
     * 변경될 때까지 대기
     */
    while (((IP_SCG->CSR & SCG_CSR_SCS_MASK)
            >> SCG_CSR_SCS_SHIFT) != 6u)
    {
    }
}

/* =========================================================
 * GPIO
 * ========================================================= */

static void PORT_GPIO_Init(void)
{
    /*
     * PORT D Clock Enable
     */
    IP_PCC->PCCn[PCC_PORTD_INDEX] |=
        PCC_PCCn_CGC_MASK;

    /*
     * EVB RGB LED는 Active-Low
     *
     * 출력 Enable 전에 High를 미리 출력해서
     * LED가 순간적으로 켜지는 것을 방지
     */
    IP_PTD->PSOR = BLUE_LED_MASK;

    /*
     * PTD0 = Output
     */
    IP_PTD->PDDR |= BLUE_LED_MASK;

    /*
     * PTD0 MUX = ALT1 = GPIO
     */
    IP_PORTD->PCR[BLUE_LED_PIN] =
        PORT_PCR_MUX(1u);
}

/* =========================================================
 * LPIT Synchronization Delay
 * ========================================================= */

static void LPIT_SynchronizationDelay(void)
{
    /*
     * Existing S32K1 learning material records a synchronization delay
     * after M_CEN = 1. The exact current-revision condition is tracked
     * as OPEN-005 in the documentation.
     *
     * This learning example keeps a conservative NOP delay.
     */
    for (volatile uint32_t i = 0u; i < 16u; i++)
    {
        __asm volatile ("nop");
    }
}

/* =========================================================
 * LPIT0 Channel 0 Vector Install
 * ========================================================= */

static void LPIT0_CH0_VectorInstall(void)
{
    volatile uint32_t *vectorTable;

    /*
     * startup_cm4.s:
     *
     *     .set VTOR_REG, 0xE000ED08
     *
     * 이후 startup이 개념적으로:
     *
     *     VTOR = __RAM_INTERRUPT_START
     *
     * 를 수행한다.
     *
     * 따라서 여기서는 특정 RAM Vector base를 하드코딩하지 않고,
     * startup이 VTOR에 실제로 설정한 현재 Vector Table base를 읽는다.
     */
    vectorTable =
        (volatile uint32_t *)(uintptr_t)SCB_VTOR_REG;

    /*
     * IRQ48은 Cortex-M Core Vector 16개 뒤에 위치한다.
     *
     * Vector Index = 16 + 48 = 64
     *
     * This project writes the RAM vector entry explicitly and keeps
     * the existing defensive bit0 setting used by the statically reviewed build.
     * Do not generalize manual "| 1UL" as a universal CMSIS rule.
     */
    vectorTable[LPIT0_CH0_VECTOR] =
        ((uint32_t)(uintptr_t)&LPIT0_Ch0_IRQHandler) | 1UL;

    /*
     * Conservative barriers retained from the current implementation.
     * They are not documented here as a universal mandatory Cortex-M4
     * sequence for every vector-table update.
     */
    __asm volatile ("dsb" ::: "memory");
    __asm volatile ("isb" ::: "memory");
}

/* =========================================================
 * NVIC
 * ========================================================= */

static void NVIC_LPIT0_CH0_Init(void)
{
    uint32_t priorityRegister;

    /*
     * -----------------------------------------------------
     * IRQ48 Pending Clear
     * -----------------------------------------------------
     *
     * IRQ48 / 32 = 1
     * IRQ48 % 32 = 16
     *
     * 따라서:
     *
     * ICPR[1] bit16
     */
    NVIC_ICPR[LPIT0_CH0_IRQ / 32u] =
        (1UL << (LPIT0_CH0_IRQ % 32u));

    /*
     * -----------------------------------------------------
     * IRQ48 Priority
     * -----------------------------------------------------
     *
     * IRQ48 / 4 = IPR[12]
     *
     * IRQ48 % 4 = 0
     *
     * 첫 번째 Priority field의 실제 위치:
     * bit [7:4]
     *
     * Logical priority = 10.
     * This direct-register example assumes the 4-bit priority layout
     * used by the current S32K144 learning code. Verify the current
     * device header (__NVIC_PRIO_BITS) before reusing elsewhere.
     */

    priorityRegister =
        NVIC_IPR[LPIT0_CH0_IRQ / 4u];

    priorityRegister &=
        ~(0xFUL <<
          ((8u * (LPIT0_CH0_IRQ % 4u)) + 4u));

    priorityRegister |=
        ((uint32_t)LPIT0_CH0_PRIORITY <<
         ((8u * (LPIT0_CH0_IRQ % 4u)) + 4u));

    NVIC_IPR[LPIT0_CH0_IRQ / 4u] =
        priorityRegister;

    /*
     * -----------------------------------------------------
     * IRQ48 Enable
     * -----------------------------------------------------
     *
     * ISER[1] bit16 = 1
     */
    NVIC_ISER[LPIT0_CH0_IRQ / 32u] =
        (1UL << (LPIT0_CH0_IRQ % 32u));
}

/* =========================================================
 * LPIT0 Channel 0
 * ========================================================= */

static void LPIT0_CH0_Init(void)
{
    /*
     * -----------------------------------------------------
     * PCC
     * -----------------------------------------------------
     *
     * Clock Source 변경 전에 CGC = 0
     */
    IP_PCC->PCCn[LPIT_PCC_INDEX] &=
        ~PCC_PCCn_CGC_MASK;

    /*
     * PCS = 6
     *
     * SPLLDIV2_CLK = 40 MHz
     *
     * CGC = 1
     */
    IP_PCC->PCCn[LPIT_PCC_INDEX] =
        PCC_PCCn_PCS(6u) |
        PCC_PCCn_CGC_MASK;

    /*
     * -----------------------------------------------------
     * LPIT Module Enable
     * -----------------------------------------------------
     *
     * M_CEN = 1
     */
    IP_LPIT0->MCR = 0x00000001u;

    /*
     * Clock synchronization /
     * reset de-assertion 대기
     */
    LPIT_SynchronizationDelay();

    /*
     * -----------------------------------------------------
     * CH0 정지 상태에서 설정
     * -----------------------------------------------------
     */
    IP_LPIT0->TMR[0].TCTRL =
        0x00000000u;

    /*
     * -----------------------------------------------------
     * 기존 Timeout Flag Clear
     * -----------------------------------------------------
     *
     * TIF0 = W1C
     */
    IP_LPIT0->MSR =
        LPIT_MSR_TIF0_MASK;

    /*
     * -----------------------------------------------------
     * Timeout
     * -----------------------------------------------------
     *
     * LPIT = 40 MHz
     *
     * 40,000,000 count
     * = 약 1 second
     */
    IP_LPIT0->TMR[0].TVAL =
        LPIT_CH0_TICKS;

    /*
     * -----------------------------------------------------
     * LPIT Interrupt Enable
     * -----------------------------------------------------
     *
     * MIER[TIE0] = 1
     */
    IP_LPIT0->MIER =
        0x00000001u;

    /*
     * -----------------------------------------------------
     * Channel Start
     * -----------------------------------------------------
     *
     * T_EN = 1
     * MODE = 00
     *
     * 32-bit periodic counter
     */
    IP_LPIT0->TMR[0].TCTRL =
        0x00000001u;
}

/* =========================================================
 * LPIT0 Channel 0 Interrupt Handler
 * ========================================================= */

void LPIT0_Ch0_IRQHandler(void)
{
    /*
     * =====================================================
     * 1. Interrupt Source Clear
     * =====================================================
     *
     * TIF0 = W1C
     *
     * 반드시 1을 써서 제거.
     */
    IP_LPIT0->MSR =
        LPIT_MSR_TIF0_MASK;

    /*
     * Read-after-write retained from the S32K learning implementation.
     * Exact current-revision applicability is tracked as OPEN-005.
     */
    (void)IP_LPIT0->MSR;

    /*
     * =====================================================
     * 2. Interrupt Count
     * =====================================================
     */
    g_lpitCh0IrqCount++;

    /*
     * =====================================================
     * 3. 최소 동작
     * =====================================================
     *
     * Blue LED Toggle
     */
    IP_PTD->PTOR =
        BLUE_LED_MASK;
}

/* =========================================================
 * MAIN
 * ========================================================= */

void Init_Modules(void)
{
	/*
	 * Watchdog Disable
	 */
	WDOG_Disable();

	/*
	 * -----------------------------------------------------
	 * Clock
	 * -----------------------------------------------------
	 *
	 * Y3 8 MHz
	 *     ↓
	 * SOSC 8 MHz
	 *     ↓
	 * SPLL 160 MHz
	 *     ↓
	 * Core 80 MHz
	 * Bus  40 MHz
	 */
	SOSC_Init_8MHz();

	SPLL_Init_160MHz();

	NormalRUNMode_Init_80MHz();

	/*
	 * GPIO
	 */
	PORT_GPIO_Init();

	/*
	 * -----------------------------------------------------
	 * LPIT0 Channel 0 ISR을 RAM Vector Table에 등록
	 * -----------------------------------------------------
	 */
	LPIT0_CH0_VectorInstall();

	/*
	 * -----------------------------------------------------
	 * NVIC 먼저 준비
	 * -----------------------------------------------------
	 */
	NVIC_LPIT0_CH0_Init();

	/*
	 * -----------------------------------------------------
	 * LPIT 시작
	 * -----------------------------------------------------
	 */
	LPIT0_CH0_Init();
}

int main(void)
{

	Init_Modules();

    /*
     * =====================================================
     * Main Loop
     * =====================================================
     *
     * 여기에는 LPIT Polling이 없다.
     */
    for (;;)
    {
        /*
         * main()이 Interrupt 사이에서도
         * 계속 실행되는지 확인하기 위한 변수
         */
        g_idleCounter++;

    }
}
