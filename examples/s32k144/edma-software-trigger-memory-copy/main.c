#include <stdint.h>

#include <S32K144_DMA.h>
#include <S32K144_WDOG.h>

/*
 * DMA peripheral instance names can differ between device/header packages.
 * Confirm the actual symbol in the current RTD project.
 */
#if defined(IP_DMA)
    #define DMA_HW    (IP_DMA)
#elif defined(IP_DMA_0)
    #define DMA_HW    (IP_DMA_0)
#elif defined(DMA)
    #define DMA_HW    (DMA)
#else
    #error "DMA peripheral instance macro not found"
#endif

#define DMA_CHANNEL    (0u)
#define ARRAY_SIZE     (16u)

/* =========================================================
 * STEP 1: Cookbook-style source -> single destination byte
 * ========================================================= */

uint8_t TCD0_Source[] = "Hello World";
volatile uint8_t TCD0_Dest = 0u;

/* =========================================================
 * STEP 2: uint8_t[16] source -> destination array
 * ========================================================= */

uint8_t source[ARRAY_SIZE] =
{
    0u,  1u,  2u,  3u,
    4u,  5u,  6u,  7u,
    8u,  9u, 10u, 11u,
    12u, 13u, 14u, 15u
};

volatile uint8_t destination[ARRAY_SIZE] = {0u};

/* Debugger observation variables. */
volatile uint32_t g_cookbookComplete = 0u;
volatile uint32_t g_arrayCopyComplete = 0u;
volatile uint32_t g_minorLoopCount = 0u;

static void WDOG_Disable(void)
{
    IP_WDOG->CNT   = 0xD928C520u;
    IP_WDOG->TOVAL = 0x0000FFFFu;
    IP_WDOG->CS    = 0x00002100u;
}

static void DMA_Channel_ResetStatus(void)
{
    /*
     * Day 4 source treats these as channel-number command registers.
     * For channel 0, writing 0 selects channel 0; it does not mean NOP.
     * Exact current-revision semantics remain tracked by OPEN-006.
     */
    DMA_HW->CDNE = DMA_CHANNEL;
    DMA_HW->CERR = DMA_CHANNEL;
}

static void DMA_TCD_Init_Cookbook(void)
{
    DMA_Channel_ResetStatus();

    DMA_HW->TCD[DMA_CHANNEL].SADDR =
        DMA_TCD_SADDR_SADDR(
            (uint32_t)(uintptr_t)&TCD0_Source[0]);

    DMA_HW->TCD[DMA_CHANNEL].SOFF =
        DMA_TCD_SOFF_SOFF(1);

    DMA_HW->TCD[DMA_CHANNEL].ATTR =
          DMA_TCD_ATTR_SMOD(0u)
        | DMA_TCD_ATTR_SSIZE(0u)
        | DMA_TCD_ATTR_DMOD(0u)
        | DMA_TCD_ATTR_DSIZE(0u);

    DMA_HW->TCD[DMA_CHANNEL].NBYTES.MLNO =
        DMA_TCD_NBYTES_MLNO_NBYTES(1u);

    DMA_HW->TCD[DMA_CHANNEL].SLAST =
        DMA_TCD_SLAST_SLAST(-11);

    DMA_HW->TCD[DMA_CHANNEL].DADDR =
        DMA_TCD_DADDR_DADDR(
            (uint32_t)(uintptr_t)&TCD0_Dest);

    DMA_HW->TCD[DMA_CHANNEL].DOFF =
        DMA_TCD_DOFF_DOFF(0);

    DMA_HW->TCD[DMA_CHANNEL].CITER.ELINKNO =
          DMA_TCD_CITER_ELINKNO_CITER(11u)
        | DMA_TCD_CITER_ELINKNO_ELINK(0u);

    DMA_HW->TCD[DMA_CHANNEL].DLASTSGA =
        DMA_TCD_DLASTSGA_DLASTSGA(0);

    DMA_HW->TCD[DMA_CHANNEL].CSR =
          DMA_TCD_CSR_START(0u)
        | DMA_TCD_CSR_INTMAJOR(0u)
        | DMA_TCD_CSR_INTHALF(0u)
        | DMA_TCD_CSR_DREQ(1u)
        | DMA_TCD_CSR_ESG(0u)
        | DMA_TCD_CSR_MAJORELINK(0u)
        | DMA_TCD_CSR_ACTIVE(0u)
        | DMA_TCD_CSR_DONE(0u)
        | DMA_TCD_CSR_MAJORLINKCH(0u)
        | DMA_TCD_CSR_BWC(0u);

    DMA_HW->TCD[DMA_CHANNEL].BITER.ELINKNO =
          DMA_TCD_BITER_ELINKNO_BITER(11u)
        | DMA_TCD_BITER_ELINKNO_ELINK(0u);
}

static void DMA_TCD_Init_ArrayCopy(void)
{
    DMA_Channel_ResetStatus();

    DMA_HW->TCD[DMA_CHANNEL].SADDR =
        DMA_TCD_SADDR_SADDR(
            (uint32_t)(uintptr_t)&source[0]);

    DMA_HW->TCD[DMA_CHANNEL].SOFF =
        DMA_TCD_SOFF_SOFF(1);

    DMA_HW->TCD[DMA_CHANNEL].ATTR =
          DMA_TCD_ATTR_SMOD(0u)
        | DMA_TCD_ATTR_SSIZE(0u)
        | DMA_TCD_ATTR_DMOD(0u)
        | DMA_TCD_ATTR_DSIZE(0u);

    DMA_HW->TCD[DMA_CHANNEL].NBYTES.MLNO =
        DMA_TCD_NBYTES_MLNO_NBYTES(1u);

    DMA_HW->TCD[DMA_CHANNEL].SLAST =
        DMA_TCD_SLAST_SLAST(-16);

    DMA_HW->TCD[DMA_CHANNEL].DADDR =
        DMA_TCD_DADDR_DADDR(
            (uint32_t)(uintptr_t)&destination[0]);

    DMA_HW->TCD[DMA_CHANNEL].DOFF =
        DMA_TCD_DOFF_DOFF(1);

    DMA_HW->TCD[DMA_CHANNEL].CITER.ELINKNO =
          DMA_TCD_CITER_ELINKNO_CITER(16u)
        | DMA_TCD_CITER_ELINKNO_ELINK(0u);

    DMA_HW->TCD[DMA_CHANNEL].DLASTSGA =
        DMA_TCD_DLASTSGA_DLASTSGA(-16);

    DMA_HW->TCD[DMA_CHANNEL].CSR =
          DMA_TCD_CSR_START(0u)
        | DMA_TCD_CSR_INTMAJOR(0u)
        | DMA_TCD_CSR_INTHALF(0u)
        | DMA_TCD_CSR_DREQ(1u)
        | DMA_TCD_CSR_ESG(0u)
        | DMA_TCD_CSR_MAJORELINK(0u)
        | DMA_TCD_CSR_ACTIVE(0u)
        | DMA_TCD_CSR_DONE(0u)
        | DMA_TCD_CSR_MAJORLINKCH(0u)
        | DMA_TCD_CSR_BWC(0u);

    DMA_HW->TCD[DMA_CHANNEL].BITER.ELINKNO =
          DMA_TCD_BITER_ELINKNO_BITER(16u)
        | DMA_TCD_BITER_ELINKNO_ELINK(0u);
}

static void DMA_Run_Channel(void)
{
    while ((DMA_HW->TCD[DMA_CHANNEL].CSR &
            DMA_TCD_CSR_DONE_MASK) == 0u)
    {
        /* Software service request for DMA_CHANNEL. */
        DMA_HW->SSRT = DMA_CHANNEL;

        /*
         * Wait until this request is no longer pending/active.
         * START and ACTIVE are hardware-controlled execution states.
         */
        while ((DMA_HW->TCD[DMA_CHANNEL].CSR &
               (DMA_TCD_CSR_START_MASK |
                DMA_TCD_CSR_ACTIVE_MASK)) != 0u)
        {
        }

        /* Convenient breakpoint location for CITER observation. */
        g_minorLoopCount++;
    }
}

int main(void)
{
    WDOG_Disable();

    /* STEP 1: Cookbook-style transfer. */
    g_minorLoopCount = 0u;
    DMA_TCD_Init_Cookbook();
    DMA_Run_Channel();
    g_cookbookComplete = 1u;

    /* Breakpoint 1: inspect TCD0_Dest, CSR, CITER, ES and ERR. */
    __asm volatile ("nop");

    /* STEP 2: uint8_t[16] memory-to-memory copy. */
    g_minorLoopCount = 0u;
    DMA_TCD_Init_ArrayCopy();
    DMA_Run_Channel();
    g_arrayCopyComplete = 1u;

    /* Breakpoint 2: inspect source, destination, CSR, CITER, ES and ERR. */
    __asm volatile ("nop");

    while (1)
    {
    }
}
