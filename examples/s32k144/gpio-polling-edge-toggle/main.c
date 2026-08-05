#include <stdint.h>

#include <S32K144_GPIO.h>
#include <S32K144_PCC.h>
#include <S32K144_PORT.h>

/*
 * S32K144EVB-Q100
 *   SW2: PTC12, active-high
 *   SW3: PTC13, active-high
 *   Blue LED: PTD0, active-low
 *   Red LED: PTD15, active-low
 *
 * Implementation:
 *   - Bare-metal register access through RTD register definition headers
 *   - Polling
 *   - Software rising-edge detection
 *   - No software debounce
 */

#define BLUE_LED_PIN    (0u)
#define RED_LED_PIN     (15u)
#define SW2_PIN         (12u)
#define SW3_PIN         (13u)

#define BLUE_LED_MASK   (1UL << BLUE_LED_PIN)
#define RED_LED_MASK    (1UL << RED_LED_PIN)
#define SW2_MASK        (1UL << SW2_PIN)
#define SW3_MASK        (1UL << SW3_PIN)

/*
 * PORT_PCRn fields used by this example:
 *   MUX[10:8] = 001b: GPIO
 *   PFE[4]    = 1b: Passive input filter enabled
 *
 * Replace these local constants with the equivalent RTD field macros after
 * confirming their exact names in the installed header package.
 */
#define PORT_PCR_MUX_GPIO       (1UL << 8u)
#define PORT_PCR_PFE_ENABLE     (1UL << 4u)

int main(void)
{
    uint32_t input_state;
    uint32_t sw3_now;
    uint32_t sw3_prev;

    /* Enable PORTC and PORTD pin-control clocks. */
    IP_PCC->PCCn[PCC_PORTC_INDEX] |= PCC_PCCn_CGC_MASK;
    IP_PCC->PCCn[PCC_PORTD_INDEX] |= PCC_PCCn_CGC_MASK;

    /* Configure PTC12 and PTC13 as GPIO inputs with passive filtering. */
    IP_PTC->PDDR &= ~(SW2_MASK | SW3_MASK);
    IP_PORTC->PCR[SW2_PIN] = PORT_PCR_MUX_GPIO | PORT_PCR_PFE_ENABLE;
    IP_PORTC->PCR[SW3_PIN] = PORT_PCR_MUX_GPIO | PORT_PCR_PFE_ENABLE;

    /*
     * Preload the active-low LED output latches to High before enabling the
     * GPIO output drivers. This reduces unintended LED turn-on at startup.
     */
    IP_PTD->PSOR = BLUE_LED_MASK | RED_LED_MASK;

    /* Select GPIO function while the pins are still inputs. */
    IP_PORTD->PCR[BLUE_LED_PIN] = PORT_PCR_MUX_GPIO;
    IP_PORTD->PCR[RED_LED_PIN] = PORT_PCR_MUX_GPIO;

    /* Enable the PTD0 and PTD15 output drivers. */
    IP_PTD->PDDR |= BLUE_LED_MASK | RED_LED_MASK;

    /*
     * Initialize the previous state from the real input. A button held during
     * boot must not be interpreted as a synthetic rising edge.
     */
    sw3_prev = ((IP_PTC->PDIR & SW3_MASK) != 0u) ? 1u : 0u;

    for (;;)
    {
        /*
         * Read PDIR once so SW2 and SW3 are evaluated from the same snapshot.
         */
        input_state = IP_PTC->PDIR;

        /* SW2 level control: active-high button, active-low Blue LED. */
        if ((input_state & SW2_MASK) != 0u)
        {
            IP_PTD->PCOR = BLUE_LED_MASK;
        }
        else
        {
            IP_PTD->PSOR = BLUE_LED_MASK;
        }

        /* SW3 edge control: toggle Red LED only on 0 -> 1 transition. */
        sw3_now = ((input_state & SW3_MASK) != 0u) ? 1u : 0u;

        if ((sw3_prev == 0u) && (sw3_now == 1u))
        {
            IP_PTD->PTOR = RED_LED_MASK;
        }

        sw3_prev = sw3_now;
    }
}
