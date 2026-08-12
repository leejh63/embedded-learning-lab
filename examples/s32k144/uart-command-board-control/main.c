/*
 * Day 7 - UART One Character Command Board Control
 *
 * MCU   : S32K144
 * Board : S32K144EVB-Q100
 *
 * UART:
 *   LPUART1
 *   RX : PTC6 / ALT2
 *   TX : PTC7 / ALT2
 *
 * UART Functional Clock:
 *   SOSC 8 MHz
 *       ↓
 *   SOSCDIV2 /1
 *       ↓
 *   8 MHz
 *       ↓
 *   PCC LPUART1 PCS=1
 *       ↓
 *   LPUART1
 *
 * UART:
 *   9600 baud
 *   8 data bits
 *   No parity
 *   1 stop bit
 *   Polling
 *   No Interrupt
 *   No DMA
 *
 * Blue LED:
 *   PTD0
 *   Active-Low
 *
 * Command:
 *   1 : Blue LED ON
 *   0 : Blue LED OFF
 *   t : Blue LED Toggle
 *   s : Print LED State
 *   h : Help
 */

#include <stdint.h>

#include <S32K144_GPIO.h>
#include <S32K144_PORT.h>
#include <S32K144_PCC.h>
#include <S32K144_SCG.h>
#include <S32K144_LPUART.h>
#include <S32K144_WDOG.h>


/* =========================================================
 * Pin
 * ========================================================= */

#define UART1_RX_PIN                    (6u)
#define UART1_TX_PIN                    (7u)

#define BLUE_LED_PIN                    (0u)
#define BLUE_LED_MASK                   (1UL << BLUE_LED_PIN)


/* =========================================================
 * Pin MUX
 * ========================================================= */

/*
 * PTC6 / PTC7:
 * ALT2 = LPUART1
 */
#define UART1_PIN_MUX                   (2u)

/*
 * PTD0:
 * ALT1 = GPIO
 */
#define GPIO_PIN_MUX                    (1u)


/* =========================================================
 * SOSC
 * ========================================================= */

/*
 * S32K144EVB-Q100
 *
 * External Crystal:
 * Y3 = 8 MHz
 */

/*
 * SOSCDIV2 encoding = 1
 * -> /1
 *
 * 8 MHz / 1
 * = 8 MHz
 */
#define SOSC_DIV2_DIV1                  (1u)

/*
 * RANGE = 3
 *
 * 현재 학습 코드에서 사용하는
 * 8 MHz External Crystal 설정.
 */
#define SOSC_RANGE_8MHZ                 (3u)


/* =========================================================
 * LPUART1 Clock
 * ========================================================= */

/*
 * PCC PCS = 1
 * -> SOSCDIV2
 */
#define LPUART1_PCC_CLOCK_SOURCE        (1u)


/* =========================================================
 * LPUART1 Baud
 * ========================================================= */

/*
 * BAUD.OSR field = 15
 *
 * 실제 Oversampling Ratio:
 *
 * OSR + 1
 * = 16
 */
#define LPUART1_OSR_FIELD_VALUE         (15u)

/*
 * Baud Rate Modulo Divisor
 */
#define LPUART1_SBR_VALUE               (52u)

/*
 * 실제 Baud:
 *
 *             8,000,000
 * Baud = -------------------
 *             16 × 52
 *
 *      ≈ 9615.38 baud
 *
 * Terminal:
 * 9600 baud
 */
#define LPUART1_TARGET_BAUD             (9600u)


/* =========================================================
 * Watchdog
 *
 * Unlock value는 Register Bit Field 조합이 아니라
 * Hardware가 정의한 32-bit Unlock Command이므로
 * 의미 있는 이름을 붙여 상수로 유지한다.
 * ========================================================= */

#define WDOG_UNLOCK_COMMAND             (0xD928C520u)
#define WDOG_MAX_TIMEOUT                (0x0000FFFFu)


/* =========================================================
 * LPUART Macro Compatibility
 *
 * 현재 RTD Header에 정식 Field Macro가 존재하면
 * 그것을 우선 사용한다.
 *
 * Header Naming 차이가 있는 경우에는
 * Hardware Field 위치를 이용한 Local Macro를 사용한다.
 *
 * 즉 main 코드에서는 더 이상:
 *
 *     BAUD = 0x0F000034
 *     CTRL = 0x000C0000
 *
 * 같은 Magic Number를 사용하지 않는다.
 * ========================================================= */


/* ---------------------------------------------------------
 * BAUD.OSR [28:24]
 * --------------------------------------------------------- */

#if defined(LPUART_BAUD_OSR)

    #define UART_BAUD_OSR(value) \
        LPUART_BAUD_OSR(value)

#else

    #define UART_BAUD_OSR_SHIFT_LOCAL     (24u)
    #define UART_BAUD_OSR_WIDTH_MASK      (0x1Fu)

    #define UART_BAUD_OSR(value) \
        ((((uint32_t)(value)) & UART_BAUD_OSR_WIDTH_MASK) \
         << UART_BAUD_OSR_SHIFT_LOCAL)

#endif


/* ---------------------------------------------------------
 * BAUD.SBR [12:0]
 * --------------------------------------------------------- */

#if defined(LPUART_BAUD_SBR)

    #define UART_BAUD_SBR(value) \
        LPUART_BAUD_SBR(value)

#else

    #define UART_BAUD_SBR_WIDTH_MASK      (0x1FFFu)

    #define UART_BAUD_SBR(value) \
        (((uint32_t)(value)) & UART_BAUD_SBR_WIDTH_MASK)

#endif


/* ---------------------------------------------------------
 * CTRL.TE
 * --------------------------------------------------------- */

#if defined(LPUART_CTRL_TE_MASK)

    #define UART_CTRL_TE_MASK \
        LPUART_CTRL_TE_MASK

#else

    #define UART_CTRL_TE_BIT_LOCAL        (19u)
    #define UART_CTRL_TE_MASK \
        (1UL << UART_CTRL_TE_BIT_LOCAL)

#endif


/* ---------------------------------------------------------
 * CTRL.RE
 * --------------------------------------------------------- */

#if defined(LPUART_CTRL_RE_MASK)

    #define UART_CTRL_RE_MASK \
        LPUART_CTRL_RE_MASK

#else

    #define UART_CTRL_RE_BIT_LOCAL        (18u)
    #define UART_CTRL_RE_MASK \
        (1UL << UART_CTRL_RE_BIT_LOCAL)

#endif


/* ---------------------------------------------------------
 * STAT.TDRE
 * --------------------------------------------------------- */

#if defined(LPUART_STAT_TDRE_MASK)

    #define UART_STAT_TDRE_MASK \
        LPUART_STAT_TDRE_MASK

#else

    #define UART_STAT_TDRE_BIT_LOCAL      (23u)
    #define UART_STAT_TDRE_MASK \
        (1UL << UART_STAT_TDRE_BIT_LOCAL)

#endif


/* ---------------------------------------------------------
 * STAT.RDRF
 * --------------------------------------------------------- */

#if defined(LPUART_STAT_RDRF_MASK)

    #define UART_STAT_RDRF_MASK \
        LPUART_STAT_RDRF_MASK

#else

    #define UART_STAT_RDRF_BIT_LOCAL      (21u)
    #define UART_STAT_RDRF_MASK \
        (1UL << UART_STAT_RDRF_BIT_LOCAL)

#endif


/* ---------------------------------------------------------
 * STAT.OR
 *
 * Receiver Overrun
 * --------------------------------------------------------- */

#if defined(LPUART_STAT_OR_MASK)

    #define UART_STAT_OR_MASK \
        LPUART_STAT_OR_MASK

#else

    #define UART_STAT_OR_BIT_LOCAL        (19u)
    #define UART_STAT_OR_MASK \
        (1UL << UART_STAT_OR_BIT_LOCAL)

#endif


/* =========================================================
 * Debug / Watch Variables
 * ========================================================= */

/*
 * 마지막으로 정상 처리한 명령.
 */
volatile uint8_t g_lastCommand = 0u;


/*
 * 실제 처리한 명령 개수.
 *
 * CR / LF는 제외한다.
 */
volatile uint32_t g_commandCount = 0u;


/*
 * 마지막으로 읽은 LPUART STAT Snapshot.
 *
 * DATA Register를 Watch에 직접 올리는 대신
 * Software 변수로 상태를 확인하기 위한 값.
 */
volatile uint32_t g_lastUartStatus = 0u;


/* =========================================================
 * Watchdog Disable
 * ========================================================= */

static void WDOG_Disable(void)
{
    /*
     * 32-bit Unlock Command.
     */
    IP_WDOG->CNT =
        WDOG_UNLOCK_COMMAND;


    /*
     * Timeout 값.
     */
    IP_WDOG->TOVAL =
        WDOG_MAX_TIMEOUT;


    /*
     * EN = 0
     *
     * Watchdog Disable.
     *
     * 0x00002100 같은 전체 Register Magic Number 대신
     * 현재 CS Register에서 EN field만 Clear한다.
     */
    IP_WDOG->CS &=
        ~WDOG_CS_EN_MASK;
}


/* =========================================================
 * SOSC = 8 MHz
 *
 * UART에서는 CPU Core Clock 자체보다
 * LPUART Functional Clock이 Baud 생성에 직접 중요하다.
 *
 * 이번 실습:
 *
 * Y3 8 MHz
 *   ↓
 * SOSC
 *   ↓
 * SOSCDIV2 /1
 *   ↓
 * 8 MHz
 *   ↓
 * LPUART1
 *
 * 따라서 UART 실습 자체에는 SPLL 160 MHz /
 * Core 80 MHz 전환이 필수는 아니다.
 * ========================================================= */

static void SOSC_Init_8MHz(void)
{
    /*
     * SOSCDIV2 = /1
     *
     * SOSC 8 MHz
     * -> SOSCDIV2 8 MHz
     */
    IP_SCG->SOSCDIV =
        SCG_SOSCDIV_SOSCDIV2(
            SOSC_DIV2_DIV1);


    /*
     * RANGE = 3
     *
     * EREFS = 1
     * -> External Crystal / Resonator Mode
     *
     * HGO는 Set하지 않음.
     */
    IP_SCG->SOSCCFG =
          SCG_SOSCCFG_RANGE(
              SOSC_RANGE_8MHZ)

        | SCG_SOSCCFG_EREFS_MASK;


    /*
     * SOSCCSR가 Lock 상태이면 기다림.
     */
    while ((IP_SCG->SOSCCSR &
            SCG_SOSCCSR_LK_MASK) != 0u)
    {
    }


    /*
     * SOSC Enable.
     */
    IP_SCG->SOSCCSR =
        SCG_SOSCCSR_SOSCEN_MASK;


    /*
     * Oscillator가 실제 Valid 상태가 될 때까지 대기.
     */
    while ((IP_SCG->SOSCCSR &
            SCG_SOSCCSR_SOSCVLD_MASK) == 0u)
    {
    }
}


/* =========================================================
 * PORT / GPIO Initialization
 * ========================================================= */

static void PORT_Init(void)
{
    /* -----------------------------------------------------
     * PORTC Clock
     *
     * PTC6 / PTC7 Pin MUX 설정을 위해 필요.
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_PORTC_INDEX] |=
        PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * PORTD Clock
     *
     * PTD0 Blue LED GPIO 설정.
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_PORTD_INDEX] |=
        PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * PTC6
     *
     * ALT2
     * -> LPUART1_RX
     * ----------------------------------------------------- */

    IP_PORTC->PCR[UART1_RX_PIN] =
        PORT_PCR_MUX(
            UART1_PIN_MUX);


    /* -----------------------------------------------------
     * PTC7
     *
     * ALT2
     * -> LPUART1_TX
     * ----------------------------------------------------- */

    IP_PORTC->PCR[UART1_TX_PIN] =
        PORT_PCR_MUX(
            UART1_PIN_MUX);


    /* -----------------------------------------------------
     * Blue LED
     *
     * S32K144EVB Blue LED:
     * Active-Low
     *
     * 출력으로 바꾸기 전에 High를 미리 넣어서
     * 부팅 순간 LED 점등을 줄인다.
     * ----------------------------------------------------- */

    IP_PTD->PSOR =
        BLUE_LED_MASK;


    /*
     * PTD0 = Output
     */
    IP_PTD->PDDR |=
        BLUE_LED_MASK;


    /*
     * PTD0:
     * ALT1 = GPIO
     */
    IP_PORTD->PCR[BLUE_LED_PIN] =
        PORT_PCR_MUX(
            GPIO_PIN_MUX);
}


/* =========================================================
 * LPUART1 Initialization
 *
 * Functional Clock:
 *
 * SOSC
 * 8 MHz
 *   ↓
 * SOSCDIV2 /1
 *   ↓
 * 8 MHz
 *   ↓
 * PCC PCS=1
 *   ↓
 * LPUART1
 *
 *
 * Baud:
 *
 * BAUD.OSR = 15
 * -> actual 16x
 *
 * BAUD.SBR = 52
 *
 * 8 MHz / (16 × 52)
 * ≈ 9615 baud
 *
 *
 * Format:
 *
 * 8 data bits
 * No parity
 * 1 stop bit
 *
 * Polling
 * No IRQ
 * No DMA
 * ========================================================= */

static void LPUART1_Init(void)
{
    /* -----------------------------------------------------
     * 1. LPUART1 Clock Gate Disable
     *
     * PCS 변경 전에 CGC를 끈다.
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_LPUART1_INDEX] &=
        ~PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * 2. Functional Clock 선택
     *
     * PCS = 1
     * -> SOSCDIV2
     *
     * CGC = 1
     * -> Clock Gate Enable
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_LPUART1_INDEX] =
          PCC_PCCn_PCS(
              LPUART1_PCC_CLOCK_SOURCE)

        | PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * 3. TX / RX Disable
     *
     * BAUD 설정 중에는 TE/RE를 끈 상태로 둔다.
     * ----------------------------------------------------- */

    IP_LPUART1->CTRL = 0u;


    /* -----------------------------------------------------
     * 4. BAUD
     *
     * BAUD.OSR = 15
     * BAUD.SBR = 52
     *
     * 나머지 field = 0
     *
     * SBNS      = 0 -> 1 Stop
     * BOTHEDGE  = 0
     * RESYNCDIS = 0 -> Resynchronization 사용 가능
     * TDMAE     = 0
     * RDMAE     = 0
     * ----------------------------------------------------- */

    IP_LPUART1->BAUD =
          UART_BAUD_OSR(
              LPUART1_OSR_FIELD_VALUE)

        | UART_BAUD_SBR(
              LPUART1_SBR_VALUE);


    /* -----------------------------------------------------
     * 5. CTRL
     *
     * TE = 1
     * RE = 1
     *
     * 나머지 = 0
     *
     * PE = 0 -> No parity
     * M  = 0
     * M7 = 0
     *
     * Interrupt Enable = 0
     * ----------------------------------------------------- */

    IP_LPUART1->CTRL =
          UART_CTRL_TE_MASK

        | UART_CTRL_RE_MASK;
}


/* =========================================================
 * UART Send Character
 *
 * Blocking Polling
 * ========================================================= */

static void UART_SendChar(char data)
{
    /*
     * TDRE:
     *
     * 0
     * -> TX Data Buffer에 아직 Data 있음
     *
     * 1
     * -> TX Data Buffer Empty
     * -> 다음 Character Write 가능
     */
    while ((IP_LPUART1->STAT &
            UART_STAT_TDRE_MASK) == 0u)
    {
    }


    /*
     * DATA Write
     *
     * -> TX Data Buffer
     */
    IP_LPUART1->DATA =
        (uint32_t)(uint8_t)data;
}


/* =========================================================
 * UART Send String
 * ========================================================= */

static void UART_SendString(const char *string)
{
    while (*string != '\0')
    {
        UART_SendChar(*string);

        string++;
    }
}


/* =========================================================
 * UART Receive Character
 *
 * Blocking Polling
 * ========================================================= */

static char UART_ReceiveChar(void)
{
    uint32_t status;
    char received;


    for (;;)
    {
        /*
         * STAT를 한 번 읽어서 Snapshot으로 사용.
         */
        status =
            IP_LPUART1->STAT;


        g_lastUartStatus =
            status;


        /* -------------------------------------------------
         * RDRF = 1
         *
         * RX Data Buffer에 Character가 있음.
         * ------------------------------------------------- */

        if ((status &
             UART_STAT_RDRF_MASK) != 0u)
        {
            /*
             * DATA Read
             *
             * -> RX Data Buffer 소비
             * -> 현재 FIFO OFF 구조에서는 RDRF Clear
             */
            received =
                (char)(uint8_t)IP_LPUART1->DATA;


            /*
             * 이 Character가 기다리는 동안
             * 추가 Byte 때문에 Overrun이 이미 발생했다면
             * Buffer를 읽은 뒤 OR도 Clear한다.
             *
             * 현재 실습에서는 STAT의 다른 R/W 설정 Field를
             * 사용하지 않으므로 OR W1C bit만 Write한다.
             */
            if ((status &
                 UART_STAT_OR_MASK) != 0u)
            {
                IP_LPUART1->STAT =
                    UART_STAT_OR_MASK;
            }


            return received;
        }


        /* -------------------------------------------------
         * OR = 1인데 RDRF는 없는 경우
         *
         * Overrun Flag 복구.
         *
         * OR는 Write-1-to-Clear.
         * ------------------------------------------------- */

        if ((status &
             UART_STAT_OR_MASK) != 0u)
        {
            IP_LPUART1->STAT =
                UART_STAT_OR_MASK;
        }
    }
}


/* =========================================================
 * Blue LED
 *
 * Active-Low
 * ========================================================= */

static void BlueLED_On(void)
{
    /*
     * PTD0 = LOW
     *
     * LED ON
     */
    IP_PTD->PCOR =
        BLUE_LED_MASK;
}


static void BlueLED_Off(void)
{
    /*
     * PTD0 = HIGH
     *
     * LED OFF
     */
    IP_PTD->PSOR =
        BLUE_LED_MASK;
}


static void BlueLED_Toggle(void)
{
    /*
     * PTD0 Output Latch Toggle.
     */
    IP_PTD->PTOR =
        BLUE_LED_MASK;
}


static uint8_t BlueLED_IsOn(void)
{
    /*
     * Active-Low
     *
     * PDOR[0] = 0
     * -> LED ON
     *
     * PDOR[0] = 1
     * -> LED OFF
     */
    if ((IP_PTD->PDOR &
         BLUE_LED_MASK) == 0u)
    {
        return 1u;
    }


    return 0u;
}


/* =========================================================
 * Help
 * ========================================================= */

static void PrintHelp(void)
{
    UART_SendString(
        "\r\n"
        "===== COMMAND HELP =====\r\n"
        "1 : Blue LED ON\r\n"
        "0 : Blue LED OFF\r\n"
        "t : Blue LED Toggle\r\n"
        "s : Show LED State\r\n"
        "h : Help\r\n"
        "========================\r\n"
    );
}


/* =========================================================
 * Command Processing
 * ========================================================= */

static void ProcessCommand(char command)
{
    switch (command)
    {
        /* -------------------------------------------------
         * 1
         *
         * Blue LED ON
         * ------------------------------------------------- */

        case '1':

            BlueLED_On();

            UART_SendString(
                "LED ON\r\n"
            );

            break;


        /* -------------------------------------------------
         * 0
         *
         * Blue LED OFF
         * ------------------------------------------------- */

        case '0':

            BlueLED_Off();

            UART_SendString(
                "LED OFF\r\n"
            );

            break;


        /* -------------------------------------------------
         * t / T
         *
         * Toggle
         * ------------------------------------------------- */

        case 't':
        case 'T':

            BlueLED_Toggle();


            if (BlueLED_IsOn() != 0u)
            {
                UART_SendString(
                    "LED ON\r\n"
                );
            }
            else
            {
                UART_SendString(
                    "LED OFF\r\n"
                );
            }

            break;


        /* -------------------------------------------------
         * s / S
         *
         * Status
         * ------------------------------------------------- */

        case 's':
        case 'S':

            if (BlueLED_IsOn() != 0u)
            {
                UART_SendString(
                    "LED STATE: ON\r\n"
                );
            }
            else
            {
                UART_SendString(
                    "LED STATE: OFF\r\n"
                );
            }

            break;


        /* -------------------------------------------------
         * h / H
         *
         * Help
         * ------------------------------------------------- */

        case 'h':
        case 'H':

            PrintHelp();

            break;


        /* -------------------------------------------------
         * Unknown
         * ------------------------------------------------- */

        default:

            UART_SendString(
                "UNKNOWN COMMAND\r\n"
                "Press 'h' for help.\r\n"
            );

            break;
    }
}


/* =========================================================
 * MAIN
 * ========================================================= */

int main(void)
{
    char command;


    /* -----------------------------------------------------
     * 1. Watchdog Disable
     * ----------------------------------------------------- */

    WDOG_Disable();


    /* -----------------------------------------------------
     * 2. SOSC 8 MHz
     *
     * LPUART1 Functional Clock용.
     * ----------------------------------------------------- */

    SOSC_Init_8MHz();


    /* -----------------------------------------------------
     * 3. Pin
     *
     * PTC6 -> LPUART1_RX
     * PTC7 -> LPUART1_TX
     * PTD0 -> Blue LED GPIO
     * ----------------------------------------------------- */

    PORT_Init();


    /* -----------------------------------------------------
     * 4. LPUART1
     *
     * 9600 / 8-N-1 / Polling
     * ----------------------------------------------------- */

    LPUART1_Init();


    /* -----------------------------------------------------
     * 5. Initial LED
     * ----------------------------------------------------- */

    BlueLED_Off();


    /* -----------------------------------------------------
     * 6. Startup Message
     * ----------------------------------------------------- */

    UART_SendString(
        "\r\n"
        "S32K144 UART COMMAND CONTROL\r\n"
    );


    PrintHelp();


    /*
     * First Prompt.
     */
    UART_SendString(
        "\r\n> "
    );


    /* =====================================================
     * Main Loop
     * ===================================================== */

    for (;;)
    {
        /*
         * RDRF = 1이 될 때까지
         * CPU는 여기서 Blocking Polling.
         */
        command =
            UART_ReceiveChar();


        /*
         * Enter를 누르면 Terminal이
         *
         * CR
         * LF
         *
         * 를 추가로 보낼 수 있다.
         *
         * 이것들은 명령으로 처리하지 않는다.
         */
        if ((command == '\r') ||
            (command == '\n'))
        {
            continue;
        }


        /*
         * Debug 변수.
         */
        g_lastCommand =
            (uint8_t)command;

        g_commandCount++;


        /*
         * Firmware Echo.
         *
         * Terminal Local Echo는 OFF 권장.
         */
        UART_SendChar(
            command);


        UART_SendString(
            "\r\n"
        );


        /*
         * 실제 명령 실행.
         */
        ProcessCommand(
            command);


        /*
         * 다음 명령 Prompt.
         */
        UART_SendString(
            "\r\n> "
        );
    }
}
