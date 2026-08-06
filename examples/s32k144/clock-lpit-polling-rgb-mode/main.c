/*
 * Day 2 - Clock and LPIT Polling
 * MCU   : S32K144
 * Board : S32K144EVB-Q100
 *
 * Clock:
 *   SOSC                8 MHz
 *   SPLL VCO          320 MHz
 *   SPLL_CLK          160 MHz
 *   CORE/SYS           80 MHz
 *   BUS                40 MHz
 *   FLASH              26.67 MHz
 *   LPIT functional    40 MHz
 *
 * LPIT CH0 : RGB LED blink period
 * LPIT CH1 : 1 ms button debounce tick
 */

#include <stdint.h>
#include <stdbool.h>

#include <S32K144_GPIO.h>
#include <S32K144_PORT.h>
#include <S32K144_PCC.h>
#include <S32K144_SCG.h>
#include <S32K144_LPIT.h>
#include <S32K144_WDOG.h>

#if defined(PCC_LPIT_INDEX)
    #define LPIT_PCC_INDEX    PCC_LPIT_INDEX
#elif defined(PCC_LPIT0_INDEX)
    #define LPIT_PCC_INDEX    PCC_LPIT0_INDEX
#else
    #error "PCC LPIT index macro is not defined."
#endif

#define SW2_PIN                 (12u)
#define BLUE_LED_PIN            (0u)
#define RED_LED_PIN             (15u)
#define GREEN_LED_PIN           (16u)

#define SW2_MASK                (1UL << SW2_PIN)
#define BLUE_LED_MASK           (1UL << BLUE_LED_PIN)
#define RED_LED_MASK            (1UL << RED_LED_PIN)
#define GREEN_LED_MASK          (1UL << GREEN_LED_PIN)
#define ALL_LED_MASK            (BLUE_LED_MASK | RED_LED_MASK | GREEN_LED_MASK)

#define LPIT_TICKS_1000MS       (40000000UL)
#define LPIT_TICKS_500MS        (20000000UL)
#define LPIT_TICKS_100MS        (4000000UL)
#define LPIT_TICKS_1MS          (40000UL)

#define BUTTON_DEBOUNCE_MS      (20u)

static const uint32_t g_blinkPeriodTable[3] =
{
    LPIT_TICKS_1000MS,
    LPIT_TICKS_500MS,
    LPIT_TICKS_100MS
};

static const uint32_t g_modeLedTable[3] =
{
    BLUE_LED_MASK,
    GREEN_LED_MASK,
    RED_LED_MASK
};

volatile uint32_t g_blinkMode = 0u;
volatile uint32_t g_currentBlinkTicks = LPIT_TICKS_1000MS;
volatile uint32_t g_lpitCh0TimeoutCount = 0u;
volatile uint32_t g_lpitCh1TimeoutCount = 0u;
volatile uint32_t g_buttonPressCount = 0u;
volatile uint32_t g_millisecondTick = 0u;
volatile uint32_t g_activeLedMask = BLUE_LED_MASK;

static uint8_t g_buttonStableState = 0u;
static uint8_t g_buttonCandidateState = 0u;
static uint8_t g_buttonSameStateCount = 0u;

static void WDOG_Disable(void)
{
    IP_WDOG->CNT = 0xD928C520u;
    IP_WDOG->TOVAL = 0x0000FFFFu;
    IP_WDOG->CS = 0x00002100u;
}

static void SOSC_Init_8MHz(void)
{
    /* SOSCDIV1=/1, SOSCDIV2=/1 */
    IP_SCG->SOSCDIV = 0x00000101u;

    /* RANGE=2, HGO=0, EREFS=1 */
    IP_SCG->SOSCCFG = 0x00000024u;

    while ((IP_SCG->SOSCCSR & SCG_SOSCCSR_LK_MASK) != 0u)
    {
    }

    IP_SCG->SOSCCSR = SCG_SOSCCSR_SOSCEN_MASK;

    while ((IP_SCG->SOSCCSR & SCG_SOSCCSR_SOSCVLD_MASK) == 0u)
    {
    }
}

static void SPLL_Init_160MHz(void)
{
    while ((IP_SCG->SPLLCSR & SCG_SPLLCSR_LK_MASK) != 0u)
    {
    }

    /* SPLL Disable before configuration */
    IP_SCG->SPLLCSR = 0x00000000u;

    /* SPLLDIV1=/2, SPLLDIV2=/4 */
    IP_SCG->SPLLDIV = 0x00000302u;

    /* PREDIV=0 -> /1, MULT=24 -> x40 */
    IP_SCG->SPLLCFG = 0x00180000u;

    IP_SCG->SPLLCSR = SCG_SPLLCSR_SPLLEN_MASK;

    while ((IP_SCG->SPLLCSR & SCG_SPLLCSR_SPLLVLD_MASK) == 0u)
    {
    }
}

static void NormalRUNMode_Init_80MHz(void)
{
    IP_SCG->RCCR =
        SCG_RCCR_SCS(6u)       |
        SCG_RCCR_DIVCORE(1u)  |
        SCG_RCCR_DIVBUS(1u)   |
        SCG_RCCR_DIVSLOW(2u);

    while (((IP_SCG->CSR & SCG_CSR_SCS_MASK) >> SCG_CSR_SCS_SHIFT) != 6u)
    {
    }
}

static void PORT_GPIO_Init(void)
{
    IP_PCC->PCCn[PCC_PORTC_INDEX] |= PCC_PCCn_CGC_MASK;
    IP_PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;

    /* SW2 PTC12 input */
    IP_PTC->PDDR &= ~SW2_MASK;
    IP_PORTC->PCR[SW2_PIN] = PORT_PCR_MUX(1u) | PORT_PCR_PFE_MASK;

    /* Active-low LEDs: preload output high before enabling output */
    IP_PTD->PSOR = ALL_LED_MASK;
    IP_PTD->PDDR |= ALL_LED_MASK;

    IP_PORTD->PCR[BLUE_LED_PIN] = PORT_PCR_MUX(1u);
    IP_PORTD->PCR[RED_LED_PIN] = PORT_PCR_MUX(1u);
    IP_PORTD->PCR[GREEN_LED_PIN] = PORT_PCR_MUX(1u);
}

static void LED_AllOff(void)
{
    IP_PTD->PSOR = ALL_LED_MASK;
}

static void LED_TurnOn(uint32_t ledMask)
{
    IP_PTD->PCOR = ledMask;
}

static void LED_Toggle(uint32_t ledMask)
{
    IP_PTD->PTOR = ledMask;
}

static void LED_ApplyMode(uint32_t mode)
{
    LED_AllOff();
    g_activeLedMask = g_modeLedTable[mode];
    LED_TurnOn(g_activeLedMask);
}

static void LPIT_SynchronizationDelay(void)
{
    /*
     * Reference Manual: after M_CEN=1, wait at least
     * 4 peripheral clock cycles for synchronization and reset de-assertion.
     * This learning example uses a conservative NOP loop.
     */
    for (volatile uint32_t i = 0u; i < 16u; i++)
    {
        __asm volatile ("nop");
    }
}

static void LPIT0_Init(void)
{
    /* PCS can be changed only while CGC=0 */
    IP_PCC->PCCn[LPIT_PCC_INDEX] &= ~PCC_PCCn_CGC_MASK;

    /* PCS=6: SPLLDIV2_CLK, CGC=1 */
    IP_PCC->PCCn[LPIT_PCC_INDEX] =
        PCC_PCCn_PCS(6u) |
        PCC_PCCn_CGC_MASK;

    /* M_CEN=1 */
    IP_LPIT0->MCR = 0x00000001u;
    LPIT_SynchronizationDelay();

    IP_LPIT0->TMR[0].TCTRL = 0x00000000u;
    IP_LPIT0->TMR[1].TCTRL = 0x00000000u;

    /* W1C: clear only CH0 and CH1 timeout flags */
    IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK | LPIT_MSR_TIF1_MASK;

    IP_LPIT0->TMR[0].TVAL = LPIT_TICKS_1000MS;
    IP_LPIT0->TMR[0].TCTRL = 0x00000001u;

    IP_LPIT0->TMR[1].TVAL = LPIT_TICKS_1MS;
    IP_LPIT0->TMR[1].TCTRL = 0x00000001u;
}

static void LPIT0_SetBlinkPeriod(uint32_t newTicks)
{
    /* Stop current period */
    IP_LPIT0->TMR[0].TCTRL = 0x00000000u;

    /* Clear stale timeout flag */
    IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;

    /* Load new period */
    IP_LPIT0->TMR[0].TVAL = newTicks;
    g_currentBlinkTicks = newTicks;

    /* Restart in 32-bit periodic mode */
    IP_LPIT0->TMR[0].TCTRL = 0x00000001u;
}

static uint8_t Button_ReadRaw(void)
{
    return ((IP_PTC->PDIR & SW2_MASK) != 0u) ? 1u : 0u;
}

static void Button_DebounceInit(void)
{
    uint8_t initialState = Button_ReadRaw();

    g_buttonStableState = initialState;
    g_buttonCandidateState = initialState;
    g_buttonSameStateCount = BUTTON_DEBOUNCE_MS;
}

static bool Button_Service1ms(void)
{
    uint8_t rawState = Button_ReadRaw();

    if (rawState == g_buttonCandidateState)
    {
        if (g_buttonSameStateCount < BUTTON_DEBOUNCE_MS)
        {
            g_buttonSameStateCount++;
        }
    }
    else
    {
        g_buttonCandidateState = rawState;
        g_buttonSameStateCount = 1u;
    }

    if ((g_buttonSameStateCount >= BUTTON_DEBOUNCE_MS) &&
        (g_buttonStableState != g_buttonCandidateState))
    {
        g_buttonStableState = g_buttonCandidateState;

        if (g_buttonStableState != 0u)
        {
            return true;
        }
    }

    return false;
}

static void BlinkMode_Next(void)
{
    g_blinkMode++;

    if (g_blinkMode >= 3u)
    {
        g_blinkMode = 0u;
    }

    LED_ApplyMode(g_blinkMode);
    LPIT0_SetBlinkPeriod(g_blinkPeriodTable[g_blinkMode]);
    g_buttonPressCount++;
}

int main(void)
{
    WDOG_Disable();

    SOSC_Init_8MHz();
    SPLL_Init_160MHz();
    NormalRUNMode_Init_80MHz();

    PORT_GPIO_Init();
    LED_ApplyMode(0u);
    Button_DebounceInit();
    LPIT0_Init();

    for (;;)
    {
        if ((IP_LPIT0->MSR & LPIT_MSR_TIF1_MASK) != 0u)
        {
            IP_LPIT0->MSR = LPIT_MSR_TIF1_MASK;

            g_lpitCh1TimeoutCount++;
            g_millisecondTick++;

            if (Button_Service1ms() == true)
            {
                BlinkMode_Next();
            }
        }

        if ((IP_LPIT0->MSR & LPIT_MSR_TIF0_MASK) != 0u)
        {
            IP_LPIT0->MSR = LPIT_MSR_TIF0_MASK;

            g_lpitCh0TimeoutCount++;
            LED_Toggle(g_activeLedMask);
        }
    }
}
