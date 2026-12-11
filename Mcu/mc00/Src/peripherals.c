/*
 * peripherals.c - System clock, bus enables, GPIO, and SPI init for PIC32CM1216MC00032
 *
 * Clock Tree:
 *   OSC48M (DIV=0)  -> 48.000 MHz
 *   GCLK0 = OSC48M / 1  = 48.000 MHz -> CPU (MCLK), TCC2 (DShot600/300), SERCOM1, SERCOM3, AC, ADC0, EIC, EVSYS
 *   GCLK2 = OSC48M / 24 =  2.000 MHz -> FDPLL96M ref, TC0 (COM_TIMER 0.5us), TC1 (INTERVAL_TIMER 0.5us)
 *   GCLK3 = OSC48M / 48 =  1.000 MHz -> TC2 (UTILITY_TIMER 1.0us), TC3 (TEN_KHZ_TIMER), TCC2 (Servo PWM 1.0us)
 *   GCLK4 = OSC48M / 10 =  4.800 MHz -> TCC2 (Auto-detect input capture)
 *   FDPLL96M = GCLK2 * 48 = 96.000 MHz -> GCLK1 -> TCC0 (3-phase complementary PWM)
 */

#include "peripherals.h"

extern uint32_t _sfixed;

void initAfterJump(void)
{
    SCB->VTOR = ((uint32_t)&_sfixed) & SCB_VTOR_TBLOFF_Msk;
    __enable_irq();
}

void SystemInit(void)
{
    SCB->VTOR = ((uint32_t)&_sfixed) & SCB_VTOR_TBLOFF_Msk;
}

static void gclk_configure_gen(uint8_t gen, uint32_t src, uint16_t div)
{
    GCLK_REGS->GCLK_GENCTRL[gen] =
        src |
        GCLK_GENCTRL_DIV(div) |
        GCLK_GENCTRL_GENEN_Msk;
    while ((GCLK_REGS->GCLK_SYNCBUSY & (GCLK_SYNCBUSY_GENCTRL0_Msk << gen)) != 0U) {
    }
}

static void gclk_enable_periph(uint8_t pch, uint8_t gen)
{
    GCLK_REGS->GCLK_PCHCTRL[pch] = 0U;
    while ((GCLK_REGS->GCLK_PCHCTRL[pch] & GCLK_PCHCTRL_CHEN_Msk) != 0U) {
    }
    GCLK_REGS->GCLK_PCHCTRL[pch] = GCLK_PCHCTRL_GEN(gen) | GCLK_PCHCTRL_CHEN_Msk;
    while ((GCLK_REGS->GCLK_PCHCTRL[pch] & GCLK_PCHCTRL_CHEN_Msk) == 0U) {
    }
}

void SystemClock_Config(void)
{
    /* 1. Flash wait states for 48 MHz operation + manual write mode for Data Flash EEPROM */
    NVMCTRL_REGS->NVMCTRL_CTRLB =
        NVMCTRL_CTRLB_RWS(2U) |
        NVMCTRL_CTRLB_MANW_Msk;

    /* 2. Switch OSC48M to full 48 MHz (DIV = 0 => divide by 1) */
    OSCCTRL_REGS->OSCCTRL_OSC48MDIV = OSCCTRL_OSC48MDIV_DIV(0U);
    while ((OSCCTRL_REGS->OSCCTRL_OSC48MSYNCBUSY & OSCCTRL_OSC48MSYNCBUSY_OSC48MDIV_Msk) != 0U) {
    }
    OSCCTRL_REGS->OSCCTRL_OSC48MCTRL = OSCCTRL_OSC48MCTRL_ENABLE_Msk;
    while ((OSCCTRL_REGS->OSCCTRL_STATUS & OSCCTRL_STATUS_OSC48MRDY_Msk) == 0U) {
    }

    /* 3. Configure GCLK generators */
    /* GCLK0: 48 MHz (CPU + main peripherals) */
    gclk_configure_gen(0U, GCLK_GENCTRL_SRC_OSC48M, 1U);
    /* GCLK2: 2 MHz (FDPLL96M ref + TC0/TC1 at 0.5 us/tick) */
    gclk_configure_gen(2U, GCLK_GENCTRL_SRC_OSC48M, 24U);
    /* GCLK3: 1 MHz (TC2 utility us + TC3 10 kHz + TCC2 servo capture) */
    gclk_configure_gen(3U, GCLK_GENCTRL_SRC_OSC48M, 48U);
    /* GCLK4: 4.8 MHz (TCC2 input auto-detect) */
    gclk_configure_gen(4U, GCLK_GENCTRL_SRC_OSC48M, 10U);

    /* 4. Configure FDPLL96M: 2 MHz (GCLK2) * (47 + 1) = 96 MHz */
    gclk_enable_periph(OSCCTRL_GCLK_ID_FDPLL, 2U);
    OSCCTRL_REGS->OSCCTRL_DPLLCTRLA = 0U;
    while ((OSCCTRL_REGS->OSCCTRL_DPLLSYNCBUSY & OSCCTRL_DPLLSYNCBUSY_ENABLE_Msk) != 0U) {
    }
    OSCCTRL_REGS->OSCCTRL_DPLLRATIO = OSCCTRL_DPLLRATIO_LDR(47U) | OSCCTRL_DPLLRATIO_LDRFRAC(0U);
    while ((OSCCTRL_REGS->OSCCTRL_DPLLSYNCBUSY & OSCCTRL_DPLLSYNCBUSY_DPLLRATIO_Msk) != 0U) {
    }
    OSCCTRL_REGS->OSCCTRL_DPLLCTRLB =
        OSCCTRL_DPLLCTRLB_REFCLK_GCLK |
        OSCCTRL_DPLLCTRLB_LBYPASS_Msk;
    OSCCTRL_REGS->OSCCTRL_DPLLPRESC = OSCCTRL_DPLLPRESC_PRESC_DIV1;
    while ((OSCCTRL_REGS->OSCCTRL_DPLLSYNCBUSY & OSCCTRL_DPLLSYNCBUSY_DPLLPRESC_Msk) != 0U) {
    }
    OSCCTRL_REGS->OSCCTRL_DPLLCTRLA = OSCCTRL_DPLLCTRLA_ENABLE_Msk;
    while ((OSCCTRL_REGS->OSCCTRL_DPLLSYNCBUSY & OSCCTRL_DPLLSYNCBUSY_ENABLE_Msk) != 0U) {
    }
    while ((OSCCTRL_REGS->OSCCTRL_DPLLSTATUS &
            (OSCCTRL_DPLLSTATUS_LOCK_Msk | OSCCTRL_DPLLSTATUS_CLKRDY_Msk)) !=
           (OSCCTRL_DPLLSTATUS_LOCK_Msk | OSCCTRL_DPLLSTATUS_CLKRDY_Msk)) {
    }

    /* GCLK1: 96 MHz from FDPLL96M -> TCC0 3-phase motor PWM */
    gclk_configure_gen(1U, GCLK_GENCTRL_SRC_FDPLL96M, 1U);

    /* CPU clock divider = 1 (48 MHz) */
    MCLK_REGS->MCLK_CPUDIV = MCLK_CPUDIV_CPUDIV_DIV1;

    /* 5. Enable AHB / APB bus clocks for all used peripherals */
    MCLK_REGS->MCLK_AHBMASK |=
        MCLK_AHBMASK_DMAC_Msk |
        MCLK_AHBMASK_NVMCTRL_Msk |
        MCLK_AHBMASK_DIVAS_Msk;

    MCLK_REGS->MCLK_APBAMASK |=
        MCLK_APBAMASK_WDT_Msk |
        MCLK_APBAMASK_EIC_Msk;

    MCLK_REGS->MCLK_APBBMASK |=
        MCLK_APBBMASK_PORT_Msk |
        MCLK_APBBMASK_NVMCTRL_Msk;

    MCLK_REGS->MCLK_APBCMASK |=
        MCLK_APBCMASK_EVSYS_Msk |
        MCLK_APBCMASK_SERCOM1_Msk |
        MCLK_APBCMASK_SERCOM3_Msk |
        MCLK_APBCMASK_TCC0_Msk |
        MCLK_APBCMASK_TCC2_Msk |
        MCLK_APBCMASK_TC0_Msk |
        MCLK_APBCMASK_TC1_Msk |
        MCLK_APBCMASK_TC2_Msk |
        MCLK_APBCMASK_TC3_Msk |
        MCLK_APBCMASK_ADC0_Msk |
        MCLK_APBCMASK_AC_Msk;

    /* 6. Route GCLKs to peripherals */
    gclk_enable_periph(TCC0_GCLK_ID, 1U);            /* TCC0: 96 MHz */
    gclk_enable_periph(TCC2_GCLK_ID, 4U);            /* TCC2: 4.8 MHz (auto-detect default) */
    gclk_enable_periph(TC0_GCLK_ID, 2U);             /* TC0 & TC1: 2 MHz (0.5 us/tick) */
    gclk_enable_periph(TC2_GCLK_ID, 3U);             /* TC2 & TC3: 1 MHz (1.0 us/tick) */
    gclk_enable_periph(EIC_GCLK_ID, 0U);             /* EIC: 48 MHz */
    gclk_enable_periph(EVSYS_GCLK_ID_0, 0U);         /* EVSYS CH0: 48 MHz */
    gclk_enable_periph(AC_GCLK_ID, 0U);              /* AC: 48 MHz */
    gclk_enable_periph(ADC0_GCLK_ID, 0U);            /* ADC0: 48 MHz */
    gclk_enable_periph(SERCOM1_GCLK_ID_CORE, 0U);    /* SERCOM1 UART: 48 MHz */
    gclk_enable_periph(SERCOM3_GCLK_ID_CORE, 0U);    /* SERCOM3 SPI (BiDir DShot TX): 48 MHz */
}

void initGPIO(void)
{
    /* Drive all 6 phase pins LOW first before handing over to TCC0 */
    port_set_pin_gpio_output(PHASE_A_HI_PIN, 0U);
    port_set_pin_gpio_output(PHASE_A_LO_PIN, 0U);
    port_set_pin_gpio_output(PHASE_B_HI_PIN, 0U);
    port_set_pin_gpio_output(PHASE_B_LO_PIN, 0U);
    port_set_pin_gpio_output(PHASE_C_HI_PIN, 0U);
    port_set_pin_gpio_output(PHASE_C_LO_PIN, 0U);

    /* Mux 3-phase complementary outputs to TCC0 */
    port_set_pin_mux(PHASE_A_HI_PIN, PHASE_A_HI_MUX, 0U, 0U);
    port_set_pin_mux(PHASE_A_LO_PIN, PHASE_A_LO_MUX, 0U, 0U);
    port_set_pin_mux(PHASE_B_HI_PIN, PHASE_B_HI_MUX, 0U, 0U);
    port_set_pin_mux(PHASE_B_LO_PIN, PHASE_B_LO_MUX, 0U, 0U);
    port_set_pin_mux(PHASE_C_HI_PIN, PHASE_C_HI_MUX, 0U, 0U);
    port_set_pin_mux(PHASE_C_LO_PIN, PHASE_C_LO_MUX, 0U, 0U);

    /* Analog comparator BEMF inputs (PA04=Common, PA05=PhaseA, PA06=PhaseB, PA07=PhaseC) */
    port_set_pin_analog(BEMF_COMMON_PIN);
    port_set_pin_analog(BEMF_PHASE_A_PIN);
    port_set_pin_analog(BEMF_PHASE_B_PIN);
    port_set_pin_analog(BEMF_PHASE_C_PIN);

    /* ADC analog inputs (PA02=VBUS, PA03=Current, PA11=Temp/NTC) */
#ifdef USE_ADC
    port_set_pin_analog(ADC_VOLTAGE_PIN);
    port_set_pin_analog(ADC_CURRENT_PIN);
    port_set_pin_analog(ADC_TEMP_PIN);
#endif

    /* Single-wire DShot / Servo input pin (PA22 -> EIC/EXTINT[6] on MUX A) */
    port_set_pin_mux(INPUT_PIN, INPUT_PIN_EIC_MUX, 1U, 1U);

#ifdef STATUS_LED_PIN
    port_set_pin_gpio_output(STATUS_LED_PIN, 0U);
#endif
}

/*
 * Initialize SERCOM3 as SPI Master for zero-CPU BiDir DShot GCR telemetry TX.
 * Signal pin PA22 = SERCOM3/PAD[0] (MUX C), configured as MOSI (DOPO = 0).
 * CPOL=1, CPHA=0 keeps MOSI idle-high between inverted BiDir DShot frames.
 */
void initSPI(void)
{
    SERCOM3_REGS->SPIM.SERCOM_CTRLA = SERCOM_SPIM_CTRLA_SWRST_Msk;
    while ((SERCOM3_REGS->SPIM.SERCOM_SYNCBUSY & SERCOM_SPIM_SYNCBUSY_SWRST_Msk) != 0U) {
    }

    /* Master mode, DOPO=0 (PAD0=DO/MOSI, PAD1=SCK, PAD2=SS), DIPO=3 (unused), MSB first */
    SERCOM3_REGS->SPIM.SERCOM_CTRLA =
        SERCOM_SPIM_CTRLA_MODE_SPI_MASTER |
        SERCOM_SPIM_CTRLA_DOPO(0U) |
        SERCOM_SPIM_CTRLA_DIPO(3U) |
        SERCOM_SPIM_CTRLA_CPOL_IDLE_HIGH |
        SERCOM_SPIM_CTRLA_CPHA_LEADING_EDGE;

    SERCOM3_REGS->SPIM.SERCOM_CTRLB = SERCOM_SPIM_CTRLB_CHSIZE_8_BIT;
    while ((SERCOM3_REGS->SPIM.SERCOM_SYNCBUSY & SERCOM_SPIM_SYNCBUSY_CTRLB_Msk) != 0U) {
    }

    /* Default 750 kbps (5/4 * DShot600): BAUD = 48e6 / (2 * 750e3) - 1 = 31 */
    SERCOM3_REGS->SPIM.SERCOM_BAUD = 31U;

    SERCOM3_REGS->SPIM.SERCOM_INTENCLR = 0xFFU;
    SERCOM3_REGS->SPIM.SERCOM_INTFLAG = 0xFFU;

    SERCOM3_REGS->SPIM.SERCOM_CTRLA |= SERCOM_SPIM_CTRLA_ENABLE_Msk;
    while ((SERCOM3_REGS->SPIM.SERCOM_SYNCBUSY & SERCOM_SPIM_SYNCBUSY_ENABLE_Msk) != 0U) {
    }

    NVIC_SetPriority(SERCOM3_IRQn, 1U);
    NVIC_EnableIRQ(SERCOM3_IRQn);
}

void setLed(uint8_t on)
{
#ifdef STATUS_LED_PIN
    if (on) {
        PORT_REGS->GROUP[0].PORT_OUTSET = (1UL << STATUS_LED_PIN);
    } else {
        PORT_REGS->GROUP[0].PORT_OUTCLR = (1UL << STATUS_LED_PIN);
    }
#else
    (void)on;
#endif
}

void initCorePeripherals(void)
{
    SystemInit();
    SystemClock_Config();
    initGPIO();

    initDMAC();
    initTccPwm();

#ifndef USE_ADC_INPUT
    initDshotPWMTimer();
    initDMA_DshotRX();
    initSPI();
    initDMA_DshotTX();
#endif

#ifndef BRUSHED_MODE
    initComTimer();
#endif
    initIntervalTimer();
    initUtilityTimer();
    initTenKHzTimer();

#ifdef USE_ADC
    initADC();
    initDMA_ADC();
#endif

    initComparator();

#ifdef USE_SERIAL_TELEMETRY
    telem_UART_Init();
    initDMA_UART();
#endif
}

void enableCorePeripherals(void)
{
    enableTccPwm();
    enableComparator();

#ifdef USE_ADC
    enableADC();
#endif

#ifdef USE_SERIAL_TELEMETRY
    enable_telem_UART();
#endif

    NVIC_SetPriority(DMAC_IRQn, 1U);
    NVIC_EnableIRQ(DMAC_IRQn);
}
