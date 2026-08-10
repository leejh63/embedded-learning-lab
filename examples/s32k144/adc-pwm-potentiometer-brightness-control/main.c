#include <stdint.h>

#include <S32K144_ADC.h>
#include <S32K144_PORT.h>
#include <S32K144_PCC.h>
#include <S32K144_SCG.h>
#include <S32K144_FTM.h>
#include <S32K144_WDOG.h>


/* =========================================================
 * S32K144EVB-Q100
 *
 * POT:
 *   PTC14 / ADC0_SE12
 *
 * PWM LED:
 *   PTD16 / FTM0_CH1
 *
 * 동작:
 *
 *   POT
 *    ↓
 *   ADC0 Channel 12
 *    ↓
 *   12-bit ADC Raw 0 ~ 4095
 *    ↓
 *   Integer Scaling
 *    ↓
 *   PWM LED Duty 0 ~ 100 %
 *    ↓
 *   FTM0_CH1
 *    ↓
 *   PTD16 Green LED
 * ========================================================= */


/* =========================================================
 * ADC
 * ========================================================= */

#define ADC_POT_CHANNEL              (12u)

/*
 * 12-bit ADC
 *
 * 가능한 코드 개수:
 * 2^12 = 4096
 *
 * 실제 Raw 범위:
 * 0 ~ 4095
 */
#define ADC_CODE_COUNT               (4096u)
#define ADC_MAX_CODE                 (4095u)

/*
 * 현재 EVB가 VREFH = 5 V로 사용되는 조건.
 *
 * 실제 VREFH가 3.3 V라면 3300으로 변경해야 한다.
 */
#define ADC_VREF_MV                  (5000u)


/*
 * FIRC:
 * 48 MHz
 *
 * FIRCDIV2 encoding = 4
 * -> /8
 *
 * ADC functional clock:
 * 48 MHz / 8
 * = 6 MHz
 */
#define ADC_FIRCDIV2_DIV8            (4u)

/*
 * ADC PCC PCS = 3
 * -> FIRCDIV2
 */
#define ADC_PCC_CLOCK_SOURCE         (3u)

/*
 * CFG1.MODE = 1
 * -> 12-bit conversion
 */
#define ADC_MODE_12BIT               (1u)

/*
 * CFG1.ADIV = 0
 * -> ADC input clock / 1
 */
#define ADC_ADIV_DIV1                (0u)

/*
 * CFG2.SMPLTS = 12
 *
 * 실제 Sampling:
 * SMPLTS + 1
 * = 13 ADCK cycles
 */
#define ADC_SAMPLE_TIME              (12u)

/*
 * Calibration Hardware Average:
 *
 * AVGS = 3
 * -> 32 conversions
 */
#define ADC_CAL_AVGS_32              (3u)


/* =========================================================
 * PWM
 * ========================================================= */

/*
 * Green LED:
 *
 * PTD16
 * ALT2
 * FTM0_CH1
 */
#define GREEN_LED_PWM_PIN            (16u)


/*
 * FTM Counter Clock:
 *
 * SOSC = 8 MHz
 * Prescaler = /8
 *
 * 8 MHz / 8
 * = 1 MHz
 *
 * 1 counter tick
 * = 1 us
 *
 * MOD = 999
 *
 * 0 ~ 999
 * = 1000 counts
 *
 * PWM Period:
 *
 * 1000 × 1 us
 * = 1 ms
 *
 * PWM Frequency:
 *
 * 1 / 1 ms
 * = 1 kHz
 */
#define PWM_MOD                      (999u)
#define PWM_PERIOD_COUNTS            (PWM_MOD + 1u)


/*
 * FTM Prescaler:
 *
 * PS = 3
 * -> /8
 */
#define FTM_PRESCALER_DIV8           (3u)

/*
 * FTM SC.CLKS = 3
 *
 * FTM_CLK 입력 경로 사용.
 *
 * PCC에서 SOSCDIV1을 FTM0 functional clock으로 공급한다.
 */
#define FTM_CLOCK_INPUT_SELECT       (3u)

/*
 * PCC PCS = 1
 * -> SOSCDIV1
 */
#define FTM_PCC_CLOCK_SOURCE         (1u)


/* =========================================================
 * SOSC
 * ========================================================= */

/*
 * S32K144EVB-Q100:
 *
 * External Crystal Y3 = 8 MHz
 *
 * RANGE = 3:
 * High frequency crystal range.
 *
 * 8 MHz는 해당 범위에 포함된다.
 */
#define SOSC_RANGE_8MHZ              (3u)

/*
 * SOSCDIV1 = 1
 * -> /1
 *
 * 8 MHz / 1
 * = 8 MHz
 */
#define SOSC_DIV1_DIV1               (1u)


/* =========================================================
 * FTM0 CH1 Register Access
 *
 * 현재 프로젝트의 RTD Header에서는 FTM Channel register
 * struct 접근 대신 실제 FTM0 register offset으로 접근한다.
 *
 * FTM0:
 *
 * C1SC = Base + 0x14
 * C1V  = Base + 0x18
 * ========================================================= */

#define FTM0_C1SC_OFFSET             (0x14u)
#define FTM0_C1V_OFFSET              (0x18u)

#define FTM0_C1SC_REG \
    (*(volatile uint32_t *)((uintptr_t)IP_FTM0 + FTM0_C1SC_OFFSET))

#define FTM0_C1V_REG \
    (*(volatile uint32_t *)((uintptr_t)IP_FTM0 + FTM0_C1V_OFFSET))


/* =========================================================
 * FTM CnSC Channel Mode Bits
 *
 * bit 5 = MSB
 * bit 4 = MSA
 * bit 3 = ELSB
 * bit 2 = ELSA
 *
 * 현재 설정:
 *
 * MSB:MSA
 * = 10
 *
 * ELSB:ELSA
 * = 10
 *
 * -> Edge-Aligned PWM
 * -> High-True PWM
 *
 * FTM Output:
 *
 * Period 시작
 *     ↓
 * HIGH
 *
 * CNT == C1V
 *     ↓
 * LOW
 *
 * 단, EVB Green LED는 Active-Low이므로
 * LOW 구간에서 LED가 켜진다.
 * ========================================================= */

#define FTM_CNSC_MSB_BIT             (5u)
#define FTM_CNSC_ELSB_BIT            (3u)

#define FTM_CNSC_MSB_MASK_LOCAL \
    (1UL << FTM_CNSC_MSB_BIT)

#define FTM_CNSC_ELSB_MASK_LOCAL \
    (1UL << FTM_CNSC_ELSB_BIT)

#define FTM_CH1_EDGE_PWM_HIGH_TRUE \
    (FTM_CNSC_MSB_MASK_LOCAL | FTM_CNSC_ELSB_MASK_LOCAL)


/* =========================================================
 * Watch Variables
 * ========================================================= */

/*
 * 실제 POT ADC Raw
 *
 * 0 ~ 4095
 */
volatile uint32_t adc_raw_pot = 0u;


/*
 * ADC Raw를 mV로 환산한 값.
 *
 * ADC_VREF_MV가 실제 VREFH와 일치해야
 * 실제 전압과 일치한다.
 */
volatile uint32_t adc_mv_pot = 0u;


/*
 * LED가 실제 켜지는 비율.
 *
 * 0 ~ 100 %
 */
volatile uint32_t pwm_duty_percent = 0u;


/*
 * 한 PWM Period 안에서
 * LED가 ON되어야 하는 Count.
 *
 * 0 ~ 1000
 */
volatile uint32_t pwm_led_on_counts = 0u;


/*
 * 실제 FTM0 C1V에 기록되는 값.
 *
 * LED Active-Low 때문에:
 *
 * LED Duty 0%
 * -> C1V = 1000
 *
 * LED Duty 50%
 * -> C1V = 500
 *
 * LED Duty 100%
 * -> C1V = 0
 */
volatile uint32_t pwm_compare = PWM_PERIOD_COUNTS;


/*
 * 실제 Application ADC conversion 횟수.
 *
 * Calibration 내부 변환은 제외한다.
 */
volatile uint32_t adc_conversion_count = 0u;


/* =========================================================
 * Watchdog Disable
 * ========================================================= */

static void WDOG_Disable(void)
{
    /*
     * WDOG unlock command.
     */
    IP_WDOG->CNT = 0xD928C520u;

    /*
     * Timeout maximum.
     */
    IP_WDOG->TOVAL = 0x0000FFFFu;

    /*
     * Watchdog Disable configuration.
     */
    IP_WDOG->CS = 0x00002100u;
}


/* =========================================================
 * SOSC Initialization
 *
 * EVB external crystal:
 * Y3 = 8 MHz
 *
 * FTM0의 functional clock으로 사용한다.
 * ========================================================= */

static void SOSC_Init_8MHz(void)
{
    /*
     * SOSCDIV1 = /1
     *
     * FTM0에 8 MHz를 그대로 공급.
     *
     * SOSCDIV2는 이번 실습에서 사용하지 않는다.
     */
    IP_SCG->SOSCDIV =
        SCG_SOSCDIV_SOSCDIV1(
            SOSC_DIV1_DIV1);


    /*
     * RANGE = 3
     * EREFS = 1
     *
     * EREFS = 1:
     * 외부 Clock 신호가 직접 들어오는 방식이 아니라
     * 외부 Crystal/Resonator를 사용하는 oscillator mode.
     *
     * HGO는 설정하지 않으므로 Low-Power Gain Mode.
     */
    IP_SCG->SOSCCFG =
          SCG_SOSCCFG_RANGE(
              SOSC_RANGE_8MHZ)

        | SCG_SOSCCFG_EREFS_MASK;


    /*
     * SOSC Control Register가 Lock 상태인지 확인.
     */
    while ((IP_SCG->SOSCCSR &
            SCG_SOSCCSR_LK_MASK) != 0u)
    {
    }


    /*
     * SOSC Enable Request.
     */
    IP_SCG->SOSCCSR =
        SCG_SOSCCSR_SOSCEN_MASK;


    /*
     * 단순히 Enable bit를 썼다고 바로 사용하지 않는다.
     *
     * Hardware가 oscillator가 안정되었다고 판단하여
     * SOSCVLD를 Set할 때까지 기다린다.
     */
    while ((IP_SCG->SOSCCSR &
            SCG_SOSCCSR_SOSCVLD_MASK) == 0u)
    {
    }
}


/* =========================================================
 * ADC0 Initialization
 *
 * ADC functional clock:
 *
 * FIRC
 * 48 MHz
 *    ↓
 * FIRCDIV2 /8
 *    ↓
 * 6 MHz
 *    ↓
 * PCC_ADC0 PCS=3
 *    ↓
 * ADC0
 *
 * ADC:
 *
 * 12-bit
 * Software Trigger
 * One-shot
 * Polling
 * 13 ADCK Sampling
 * Startup Calibration
 * ========================================================= */

static void ADC0_Init(void)
{
    /* -----------------------------------------------------
     * 1. ADC Functional Clock
     *
     * FIRC = 48 MHz
     *
     * FIRCDIV2 = /8
     *
     * 48 / 8
     * = 6 MHz
     * ----------------------------------------------------- */

    IP_SCG->FIRCDIV =
        SCG_FIRCDIV_FIRCDIV2(
            ADC_FIRCDIV2_DIV8);


    /* -----------------------------------------------------
     * 2. ADC0 PCC Clock
     *
     * PCS 변경 전 Clock Gate OFF.
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_ADC0_INDEX] &=
        ~PCC_PCCn_CGC_MASK;


    /*
     * 기존 PCS field만 clear 후
     * FIRCDIV2 선택.
     */
    IP_PCC->PCCn[PCC_ADC0_INDEX] =
        (IP_PCC->PCCn[PCC_ADC0_INDEX]
         & ~PCC_PCCn_PCS_MASK)

        | PCC_PCCn_PCS(
              ADC_PCC_CLOCK_SOURCE);


    /*
     * ADC0 Clock Gate Enable.
     */
    IP_PCC->PCCn[PCC_ADC0_INDEX] |=
        PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * 3. ADC Calibration
     *
     * CAL  = 1
     * AVGE = 1
     * AVGS = 3
     *
     * -> Hardware 32-sample averaging을 사용하여
     *    ADC calibration sequence 실행.
     * ----------------------------------------------------- */

    IP_ADC0->SC3 =
          ADC_SC3_CAL_MASK

        | ADC_SC3_AVGE_MASK

        | ADC_SC3_AVGS(
              ADC_CAL_AVGS_32);


    /*
     * Calibration 완료 대기.
     */
    while ((IP_ADC0->SC1[0] &
            ADC_SC1_COCO_MASK) == 0u)
    {
    }


    /* -----------------------------------------------------
     * 4. 실제 ADC 설정
     *
     * ADCH = Disable value.
     *
     * 설정 도중 실제 Channel Conversion을 시작하지 않는다.
     * ----------------------------------------------------- */

    IP_ADC0->SC1[0] =
        ADC_SC1_ADCH_MASK;


    /* -----------------------------------------------------
     * CFG1
     *
     * MODE = 1
     * -> 12-bit
     *
     * ADIV = 0
     * -> /1
     *
     * ADCK:
     *
     * 6 MHz / 1
     * = 6 MHz
     * ----------------------------------------------------- */

    IP_ADC0->CFG1 =
          ADC_CFG1_MODE(
              ADC_MODE_12BIT)

        | ADC_CFG1_ADIV(
              ADC_ADIV_DIV1);


    /* -----------------------------------------------------
     * CFG2
     *
     * SMPLTS = 12
     *
     * 실제 Sampling:
     *
     * 13 ADCK
     *
     * ADCK = 6 MHz
     *
     * 1 ADCK:
     *
     * 1 / 6 MHz
     * ≈ 166.67 ns
     *
     * Sampling:
     *
     * 13 × 166.67 ns
     * ≈ 2.17 us
     * ----------------------------------------------------- */

    IP_ADC0->CFG2 =
        ADC_CFG2_SMPLTS(
            ADC_SAMPLE_TIME);


    /* -----------------------------------------------------
     * SC2
     *
     * ADTRG = 0
     * -> Software Trigger
     *
     * Compare OFF
     * DMA OFF
     * ----------------------------------------------------- */

    IP_ADC0->SC2 =
        ADC_SC2_ADTRG(0u);


    /* -----------------------------------------------------
     * SC3
     *
     * Calibration 종료.
     *
     * ADCO = 0
     * -> One-shot
     *
     * AVGE = 0
     * -> 일반 Conversion에서는 Hardware Average 사용 안 함.
     * ----------------------------------------------------- */

    IP_ADC0->SC3 = 0u;
}


/* =========================================================
 * ADC Software Trigger Conversion
 * ========================================================= */

static uint32_t ADC0_ReadChannel(uint32_t channel)
{
    uint32_t result;


    /*
     * Software Trigger Mode:
     *
     * SC1.ADCH에 Channel 번호를 쓰는 동작 자체가
     * Conversion 시작 명령이다.
     */
    IP_ADC0->SC1[0] =
        ADC_SC1_ADCH(channel);


    /*
     * COCO:
     *
     * 0 -> Conversion 진행 중
     * 1 -> Conversion 완료
     *
     * CPU는 Polling 방식으로 기다린다.
     */
    while ((IP_ADC0->SC1[0] &
            ADC_SC1_COCO_MASK) == 0u)
    {
    }


    /*
     * ADC Hardware가 생성한 결과를 읽는다.
     *
     * 12-bit:
     * 0 ~ 4095
     */
    result =
        IP_ADC0->R[0];


    adc_conversion_count++;


    return result;
}


/* =========================================================
 * ADC Raw -> mV
 *
 * 12-bit ADC는 4096개의 Quantization Level을 가진다.
 *
 *             Raw × VREF
 * Voltage = ----------------
 *                 4096
 *
 * 예:
 *
 * VREF = 5000 mV
 *
 * Raw ≈ 2048
 *
 * -> 약 2500 mV
 *
 * Raw = 4095에서는 약 4998 mV가 된다.
 *
 * 이는 4095가 4096번째 Code이기 때문이다.
 * ========================================================= */

static uint32_t ADC_RawToMv(uint32_t raw)
{
    return ((uint32_t)raw *
            ADC_VREF_MV)
           / ADC_CODE_COUNT;
}


/* =========================================================
 * PTD16 -> FTM0_CH1
 * ========================================================= */

static void PORT_PWM_Init(void)
{
    /*
     * PORTD Register Interface Clock Enable.
     */
    IP_PCC->PCCn[PCC_PORTD_INDEX] |=
        PCC_PCCn_CGC_MASK;


    /*
     * PTD16:
     *
     * MUX = ALT2
     * -> FTM0_CH1
     *
     * GPIO PDDR는 사용하지 않는다.
     * FTM Hardware가 Pin을 직접 구동한다.
     */
    IP_PORTD->PCR[GREEN_LED_PWM_PIN] =
        PORT_PCR_MUX(2u);
}


/* =========================================================
 * FTM0 CH1 PWM
 *
 * SOSC = 8 MHz
 *
 * SOSCDIV1 = /1
 * -> 8 MHz
 *
 * FTM Prescaler = /8
 * -> 1 MHz
 *
 * MOD = 999
 *
 * -> 1000 Count
 *
 * PWM = 1 kHz
 * ========================================================= */

static void FTM0_PWM_Init(void)
{
    /* -----------------------------------------------------
     * 1. PCC Clock Gate OFF
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_FTM0_INDEX] &=
        ~PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * 2. FTM0 Functional Clock
     *
     * PCS = 1
     * -> SOSCDIV1
     * -> 8 MHz
     * ----------------------------------------------------- */

    IP_PCC->PCCn[PCC_FTM0_INDEX] =
        (IP_PCC->PCCn[PCC_FTM0_INDEX]
         & ~PCC_PCCn_PCS_MASK)

        | PCC_PCCn_PCS(
              FTM_PCC_CLOCK_SOURCE);


    IP_PCC->PCCn[PCC_FTM0_INDEX] |=
        PCC_PCCn_CGC_MASK;


    /* -----------------------------------------------------
     * 3. Register Write Protection Disable
     * ----------------------------------------------------- */

    IP_FTM0->MODE |=
        FTM_MODE_WPDIS_MASK;


    /* -----------------------------------------------------
     * 4. Counter Configuration
     *
     * PWMEN1 = 1
     * -> Channel 1 PWM Output Enable
     *
     * PS = 3
     * -> /8
     *
     * CLKS = 0
     * -> 설정 중 Counter 정지
     * ----------------------------------------------------- */

    IP_FTM0->SC =
          FTM_SC_PWMEN1_MASK

        | FTM_SC_PS(
              FTM_PRESCALER_DIV8);


    /*
     * Up Counter 시작값.
     */
    IP_FTM0->CNTIN = 0u;


    /*
     * Counter:
     *
     * 0 ~ 999
     */
    IP_FTM0->MOD =
        PWM_MOD;


    /*
     * Channel polarity inversion 기능은 사용하지 않는다.
     */
    IP_FTM0->POL = 0u;


    /* -----------------------------------------------------
     * 5. FTM0 Channel 1
     *
     * Edge-Aligned
     * High-True PWM
     * ----------------------------------------------------- */

    FTM0_C1SC_REG =
        FTM_CH1_EDGE_PWM_HIGH_TRUE;


    /* -----------------------------------------------------
     * 6. Initial Duty
     *
     * C1V = 1000
     * MOD = 999
     *
     * C1V > MOD
     *
     * FTM Output:
     * HIGH 유지
     *
     * Green LED:
     * Active-Low이므로 OFF.
     * ----------------------------------------------------- */

    FTM0_C1V_REG =
        PWM_PERIOD_COUNTS;


    /*
     * Counter 초기화.
     */
    IP_FTM0->CNT = 0u;


    /* -----------------------------------------------------
     * 7. Counter Start
     * ----------------------------------------------------- */

    IP_FTM0->SC |=
        FTM_SC_CLKS(
            FTM_CLOCK_INPUT_SELECT);
}


/* =========================================================
 * ADC -> PWM
 * ========================================================= */

static void PWM_SetFromADC(uint32_t adc_raw)
{
    /*
     * 혹시 잘못된 값이 들어오더라도
     * 12-bit 최대값으로 제한.
     */
    if (adc_raw > ADC_MAX_CODE)
    {
        adc_raw = ADC_MAX_CODE;
    }


    /* -----------------------------------------------------
     * ADC:
     *
     * 0 ---------------------- 4095
     *
     * LED ON Count:
     *
     * 0 ---------------------- 1000
     * ----------------------------------------------------- */

    pwm_led_on_counts =
        ((uint32_t)adc_raw *
         PWM_PERIOD_COUNTS)
        / ADC_MAX_CODE;


    /*
     * 사람이 보기 위한 LED Duty.
     *
     * FTM HIGH Duty가 아니다.
     *
     * 실제 LED가 켜지는 비율이다.
     */
    pwm_duty_percent =
        ((uint32_t)adc_raw * 100u)
        / ADC_MAX_CODE;


    /* -----------------------------------------------------
     * Active-Low LED 보상
     *
     * ADC = 0
     *
     * LED ON = 0
     * C1V = 1000
     * -> LED OFF
     *
     *
     * ADC ≈ 2048
     *
     * LED ON ≈ 500
     * C1V ≈ 500
     * -> LED 약 50 %
     *
     *
     * ADC = 4095
     *
     * LED ON = 1000
     * C1V = 0
     * -> LED 100 %
     * ----------------------------------------------------- */

    pwm_compare =
        PWM_PERIOD_COUNTS -
        pwm_led_on_counts;


    /*
     * CPU는 Compare 값만 변경한다.
     *
     * 실제 1 kHz PWM 파형 생성은
     * FTM0 Hardware가 수행한다.
     */
    FTM0_C1V_REG =
        pwm_compare;
}


/* =========================================================
 * MAIN
 * ========================================================= */

int main(void)
{
    /* Watchdog Disable */
    WDOG_Disable();


    /*
     * FTM0용 8 MHz external oscillator.
     */
    SOSC_Init_8MHz();


    /*
     * ADC0:
     *
     * FIRC 48 MHz
     * -> FIRCDIV2 /8
     * -> 6 MHz
     */
    ADC0_Init();


    /*
     * PTD16:
     *
     * ALT2
     * -> FTM0_CH1
     */
    PORT_PWM_Init();


    /*
     * 1 kHz PWM 시작.
     */
    FTM0_PWM_Init();


    for (;;)
    {
        /* ---------------------------------------------
         * 1. POT ADC Conversion
         *
         * R13
         *  ↓
         * PTC14
         *  ↓
         * ADC0_SE12
         * --------------------------------------------- */

        adc_raw_pot =
            ADC0_ReadChannel(
                ADC_POT_CHANNEL);


        /* ---------------------------------------------
         * 2. Raw -> mV
         *
         * Debug / Watch용.
         * --------------------------------------------- */

        adc_mv_pot =
            ADC_RawToMv(
                adc_raw_pot);


        /* ---------------------------------------------
         * 3. Raw -> PWM Duty
         *
         * 실제 LED 밝기 제어.
         * --------------------------------------------- */

        PWM_SetFromADC(
            adc_raw_pot);
    }
}