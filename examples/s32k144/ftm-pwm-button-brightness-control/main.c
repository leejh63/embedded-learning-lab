/*
 * Day 5 - FTM PWM LED Brightness Control
 *
 * MCU   : S32K144
 * Board : S32K144EVB-Q100
 *
 * SW2       : PTC12
 * Green LED : PTD16 / FTM0_CH1
 *
 * PWM Clock:
 *
 * SOSC_DIV1 = 8 MHz
 *       ↓
 * FTM0
 *       ↓
 * Prescaler /8
 *       ↓
 * Counter Clock = 1 MHz
 *
 * MOD = 999
 *
 * Period:
 * 1000 count × 1 us
 * = 1 ms
 *
 * PWM frequency = 1 kHz
 *
 * Green LED is Active-Low.
 *
 * Brightness:
 *
 *   LED 0%   -> CnV = 1000
 *   LED 25%  -> CnV = 750
 *   LED 50%  -> CnV = 500
 *   LED 75%  -> CnV = 250
 *   LED 100% -> CnV = 0
 */

#include <stdint.h>

#include <S32K144_GPIO.h>
#include <S32K144_PORT.h>
#include <S32K144_PCC.h>
#include <S32K144_SCG.h>
#include <S32K144_FTM.h>
#include <S32K144_WDOG.h>


/* =========================================================
 * PCC FTM0 Index
 *
 * 현재 프로젝트 Build는 아래 호환 분기 중 하나를 사용해 성공했다.
 * 실제 선택된 Preprocessor branch는 아직 별도 기록하지 않았다.
 * ========================================================= */
#if defined(PCC_FTM0_INDEX)

    #define FTM0_PCC_INDEX    PCC_FTM0_INDEX

#elif defined(PCC_FLEXTMR0_INDEX)

    #define FTM0_PCC_INDEX    PCC_FLEXTMR0_INDEX

#else

    #error "FTM0 PCC index macro is not defined."

#endif


/* =========================================================
 * Pin
 * ========================================================= */

#define SW2_PIN                 (12u)
#define GREEN_LED_PWM_PIN       (16u)

#define SW2_MASK                (1UL << SW2_PIN)


/* =========================================================
 * PWM
 * ========================================================= */

#define PWM_MOD                 (999u)
#define PWM_PERIOD_COUNTS       (1000u)

#define BRIGHTNESS_LEVEL_COUNT  (5u)


/* =========================================================
 * FTM0 Channel 1 Register
 *
 * FTM0 register map:
 *
 * offset 0x14 : C1SC
 * offset 0x18 : C1V
 *
 * 현재 프로젝트에서는 Channel struct member 이름에 의존하지 않고
 * 검증된 Register offset으로 직접 접근한다.
 * 정식 RTD Channel member 이름은 별도 Header 검증 대상으로 남긴다.
 * ========================================================= */

#define FTM0_C1SC_OFFSET        (0x14u)
#define FTM0_C1V_OFFSET         (0x18u)

#define FTM0_C1SC_REG \
    (*(volatile uint32_t *)((uintptr_t)IP_FTM0 + FTM0_C1SC_OFFSET))

#define FTM0_C1V_REG \
    (*(volatile uint32_t *)((uintptr_t)IP_FTM0 + FTM0_C1V_OFFSET))


/* =========================================================
 * FTM Channel PWM Mode
 *
 * MSB  = 1
 * MSA  = 0
 *
 * ELSB = 1
 * ELSA = 0
 *
 * raw = 0x28
 *
 * Header가 FTM_CSC_xxx Mask를 제공하면 이를 사용하고,
 * 그렇지 않으면 동일 의미의 raw 0x28을 사용한다.
 * 실제 선택된 branch는 아직 별도 기록하지 않았다.
 * ========================================================= */

#if defined(FTM_CSC_MSB_MASK) && defined(FTM_CSC_ELSB_MASK)

    #define FTM_CH1_PWM_CONFIG \
        (FTM_CSC_MSB_MASK | FTM_CSC_ELSB_MASK)

#else

    #define FTM_CH1_PWM_CONFIG    (0x00000028u)

#endif


/* =========================================================
 * Debug Variables
 * ========================================================= */

volatile uint8_t  g_brightnessLevel = 0u;
volatile uint16_t g_currentCnv      = PWM_PERIOD_COUNTS;
volatile uint32_t g_buttonPressCount = 0u;


/* =========================================================
 * Brightness Table
 *
 * Green LED = Active-Low
 *
 * FTM High → LED OFF
 * FTM Low  → LED ON
 * ========================================================= */

static const uint16_t g_cnvTable[BRIGHTNESS_LEVEL_COUNT] =
{
    1000u,     /* level 0 : LED   0% */
     750u,     /* level 1 : LED  25% */
     500u,     /* level 2 : LED  50% */
     250u,     /* level 3 : LED  75% */
       0u      /* level 4 : LED 100% */
};


/* =========================================================
 * Watchdog Disable
 * ========================================================= */

static void WDOG_Disable(void)
{
    /*
     * Unlock WDOG
     */
    IP_WDOG->CNT = 0xD928C520u;

    /*
     * Maximum timeout
     */
    IP_WDOG->TOVAL = 0x0000FFFFu;

    /*
     * Disable WDOG
     */
    IP_WDOG->CS = 0x00002100u;
}


/* =========================================================
 * SOSC = 8 MHz
 *
 * Day 2에서 사용한 Clock 설정 재사용
 * ========================================================= */

static void SOSC_Init_8MHz(void)
{
    /*
     * SOSCDIV1 = /1
     * SOSCDIV2 = /1
     *
     * SOSCDIV1_CLK = 8 MHz
     */
    IP_SCG->SOSCDIV = 0x00000101u;

    /*
     * RANGE = 2
     * HGO   = 0
     * EREFS = 1
     *
     * 기존 Day 2 설정을 그대로 재사용한다.
     */
    IP_SCG->SOSCCFG = 0x00000024u;


    /*
     * SOSCCSR가 Unlock 상태인지 확인
     */
    while ((IP_SCG->SOSCCSR &
            SCG_SOSCCSR_LK_MASK) != 0u)
    {
    }


    /*
     * SOSC Enable
     */
    IP_SCG->SOSCCSR =
        SCG_SOSCCSR_SOSCEN_MASK;


    /*
     * SOSC Valid 대기
     */
    while ((IP_SCG->SOSCCSR &
            SCG_SOSCCSR_SOSCVLD_MASK) == 0u)
    {
    }
}


/* =========================================================
 * SPLL = 160 MHz
 * ========================================================= */

static void SPLL_Init_160MHz(void)
{
    /*
     * SPLL register Unlock 확인
     */
    while ((IP_SCG->SPLLCSR &
            SCG_SPLLCSR_LK_MASK) != 0u)
    {
    }


    /*
     * 설정 전에 SPLL Disable
     */
    IP_SCG->SPLLCSR = 0x00000000u;


    /*
     * SPLLDIV1 = /2
     * SPLLDIV2 = /4
     */
    IP_SCG->SPLLDIV = 0x00000302u;


    /*
     * PREDIV = 0 → /1
     * MULT   = 24 → x40
     *
     * 8 MHz × 40 = VCO 320 MHz
     * 320 MHz / 2 = SPLL 160 MHz
     */
    IP_SCG->SPLLCFG = 0x00180000u;


    /*
     * SPLL Enable
     */
    IP_SCG->SPLLCSR =
        SCG_SPLLCSR_SPLLEN_MASK;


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
 *
 * SPLL 160 MHz
 *
 * Core = 80 MHz
 * Bus  = 40 MHz
 * Slow = 약 26.67 MHz
 * ========================================================= */

static void NormalRUNMode_Init_80MHz(void)
{
    IP_SCG->RCCR =
          SCG_RCCR_SCS(6u)
        | SCG_RCCR_DIVCORE(1u)
        | SCG_RCCR_DIVBUS(1u)
        | SCG_RCCR_DIVSLOW(2u);


    /*
     * 실제 System Clock Source가
     * SPLL로 바뀔 때까지 대기
     */
    while (((IP_SCG->CSR &
             SCG_CSR_SCS_MASK)
            >> SCG_CSR_SCS_SHIFT) != 6u)
    {
    }
}


/* =========================================================
 * PORT Initialization
 * ========================================================= */

static void PORT_Init(void)
{
    /* -----------------------------------------------------
     * PORTC
     *
     * SW2 = PTC12
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_PORTC_INDEX] |=
        PCC_PCCn_CGC_MASK;


    /*
     * PTC12 = GPIO
     *
     * MUX = ALT1 GPIO
     * PFE = Passive Filter Enable
     */
    IP_PORTC->PCR[SW2_PIN] =
          PORT_PCR_MUX(1u)
        | PORT_PCR_PFE_MASK;


    /*
     * PDDR bit12 = 0
     *
     * PTC12 Input
     */
    IP_PTC->PDDR &= ~SW2_MASK;



    /* -----------------------------------------------------
     * PORTD
     *
     * Green LED = PTD16
     * PTD16 ALT2 = FTM0_CH1
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_PORTD_INDEX] |=
        PCC_PCCn_CGC_MASK;


    /*
     * 중요:
     *
     * PTD16을 GPIO Output으로 사용하는 것이 아니다.
     *
     * MUX = ALT2
     * → FTM0_CH1 Hardware가 Pin을 제어
     */
    IP_PORTD->PCR[GREEN_LED_PWM_PIN] =
        PORT_PCR_MUX(2u);
}


/* =========================================================
 * FTM0 PWM Initialization
 * ========================================================= */

static void FTM0_PWM_Init(void)
{
    /* -----------------------------------------------------
     * 1. PCC FTM0 Clock Disable
     *
     * PCS 변경 전에 CGC=0
     * ----------------------------------------------------- */

    IP_PCC->PCCn[FTM0_PCC_INDEX] &=
        ~PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * 2. FTM0 Functional Clock
     *
     * PCS = 1
     * → SOSCDIV1_CLK = 8 MHz
     *
     * CGC = 1
     * → Clock Gate Enable
     * ----------------------------------------------------- */

    IP_PCC->PCCn[FTM0_PCC_INDEX] =
          PCC_PCCn_PCS(1u)
        | PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * 3. Write Protection Disable
     * ----------------------------------------------------- */

    IP_FTM0->MODE |=
        FTM_MODE_WPDIS_MASK;


    /* -----------------------------------------------------
     * 4. SC 설정
     *
     * PWMEN1 = 1
     * → CH1 PWM Output Enable
     *
     * CPWMS = 0
     * → Edge-Aligned / Up Counter
     *
     * CLKS = 0
     * → 아직 Counter Stop
     *
     * PS = 3
     * → /8
     *
     * 8 MHz / 8
     * = 1 MHz
     * ----------------------------------------------------- */

    IP_FTM0->SC =
          FTM_SC_PWMEN1_MASK
        | FTM_SC_PS(3u);


    /* -----------------------------------------------------
     * 5. MOD
     *
     * CNT = 0 ~ 999
     *
     * 총 1000 count
     *
     * Counter Clock = 1 MHz
     * 1 count = 1 us
     *
     * Period = 1000 us
     *        = 1 ms
     *
     * Frequency = 1 kHz
     * ----------------------------------------------------- */

    IP_FTM0->MOD = PWM_MOD;


    /* -----------------------------------------------------
     * 6. Channel 1 PWM Mode
     *
     * MSB:MSA   = 10
     * ELSB:ELSA = 10
     *
     * raw = 0x28
     * ----------------------------------------------------- */

    FTM0_C1SC_REG =
        FTM_CH1_PWM_CONFIG;


    /* -----------------------------------------------------
     * 7. 초기 밝기 = 0%
     *
     * CnV > MOD
     * → PWM High 100%
     *
     * Active-Low Green LED이므로
     * → LED OFF
     * ----------------------------------------------------- */

    FTM0_C1V_REG =
        PWM_PERIOD_COUNTS;


    g_currentCnv =
        PWM_PERIOD_COUNTS;


    /* -----------------------------------------------------
     * 8. Counter Reset
     *
     * CNT write로 Counter를 초기화한다.
     * ----------------------------------------------------- */

    IP_FTM0->CNT = 0u;


    /* -----------------------------------------------------
     * 9. Counter START
     *
     * CLKS = 3
     *
     * PCC에서 선택한 External Functional Clock
     * SOSCDIV1_CLK 사용
     * ----------------------------------------------------- */

    IP_FTM0->SC |=
        FTM_SC_CLKS(3u);
}


/* =========================================================
 * SW2 Raw Read
 *
 * S32K144EVB:
 *
 * Released = 0
 * Pressed  = 1
 * ========================================================= */

static uint8_t SW2_Read(void)
{
    if ((IP_PTC->PDIR & SW2_MASK) != 0u)
    {
        return 1u;
    }

    return 0u;
}


/* =========================================================
 * Simple Software Debounce Delay
 *
 * 정확한 20 ms Timer가 아니다.
 *
 * 기본 PWM 실습에서 Button Bounce를 줄이기 위한
 * 간단한 Software Delay.
 *
 * 이후 Long Press 과제에서는
 * LPIT/SysTick 등 실제 Time Base로 변경한다.
 * ========================================================= */

static void Button_DebounceDelay(void)
{
    volatile uint32_t i;

    for (i = 0u; i < 200000u; i++)
    {
        __asm volatile ("nop");
    }
}


/* =========================================================
 * PWM Brightness Change
 * ========================================================= */

static void PWM_SetBrightness(uint8_t level)
{
    uint16_t newCnv;


    /*
     * 잘못된 level 방지
     */
    if (level >= BRIGHTNESS_LEVEL_COUNT)
    {
        return;
    }


    newCnv = g_cnvTable[level];


    /*
     * CPU가 PWM High/Low를 직접 만들지 않는다.
     *
     * CPU는 C1V 값만 변경한다.
     */
    FTM0_C1V_REG = newCnv;


    /*
     * Debugger 확인용
     */
    g_currentCnv = newCnv;
}


/* =========================================================
 * MAIN
 * ========================================================= */

int main(void)
{
    uint8_t nextLevel;


    /* -----------------------------------------------------
     * System Clock
     * ----------------------------------------------------- */

    WDOG_Disable();

    SOSC_Init_8MHz();

    SPLL_Init_160MHz();

    NormalRUNMode_Init_80MHz();


    /* -----------------------------------------------------
     * Pin MUX
     * ----------------------------------------------------- */

    PORT_Init();


    /* -----------------------------------------------------
     * FTM PWM
     * ----------------------------------------------------- */

    FTM0_PWM_Init();


    /*
     * 초기 밝기
     *
     * level 0
     * → LED 0%
     */
    g_brightnessLevel = 0u;

    PWM_SetBrightness(g_brightnessLevel);


    /* =====================================================
     * Main Loop
     * ===================================================== */

    for (;;)
    {
        /*
         * SW2 pressed?
         *
         * Released = 0
         * Pressed  = 1
         */
        if (SW2_Read() != 0u)
        {
            /*
             * 첫 번째 Bounce 제거
             */
            Button_DebounceDelay();


            /*
             * Delay 뒤에도 눌려 있다면
             * 실제 Button Press로 인정
             */
            if (SW2_Read() != 0u)
            {
                /* -----------------------------------------
                 * 다음 밝기 단계 계산
                 *
                 * 0 → 1 → 2 → 3 → 4 → 0
                 * ----------------------------------------- */

                nextLevel =
                    (uint8_t)(g_brightnessLevel + 1u);


                if (nextLevel >= BRIGHTNESS_LEVEL_COUNT)
                {
                    nextLevel = 0u;
                }


                g_brightnessLevel =
                    nextLevel;


                /*
                 * CnV 변경
                 */
                PWM_SetBrightness(
                    g_brightnessLevel);


                /*
                 * Debug 확인용
                 */
                g_buttonPressCount++;


                /* -----------------------------------------
                 * 버튼을 계속 누르고 있어도
                 * 한 번만 처리
                 *
                 * Release까지 기다린다.
                 *
                 * 중요:
                 *
                 * CPU는 여기에서 기다리고 있지만
                 * FTM Hardware는 계속 PWM을 생성한다.
                 * ----------------------------------------- */

                while (SW2_Read() != 0u)
                {
                }


                /*
                 * Release Bounce 제거
                 */
                Button_DebounceDelay();
            }
        }
    }
}