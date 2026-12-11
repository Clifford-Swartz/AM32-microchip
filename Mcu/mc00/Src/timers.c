/*
 * timers.c - TC0..TC3, TCC2 (DShot/Servo IC via EIC+EVSYS), and WDT on PIC32CM MC00
 */

#include "timers.h"

void MX_IWDG_Init(void)
{
    WDT_REGS->WDT_CTRLA = 0U;
    while ((WDT_REGS->WDT_SYNCBUSY & WDT_SYNCBUSY_ENABLE_Msk) != 0U) {
    }
    /* ~2 second timeout (2048 cycles of 1.024 kHz OSCULP32K) */
    WDT_REGS->WDT_CONFIG = WDT_CONFIG_PER_CYC2048;
    WDT_REGS->WDT_CTRLA = WDT_CTRLA_ENABLE_Msk;
    while ((WDT_REGS->WDT_SYNCBUSY & WDT_SYNCBUSY_ENABLE_Msk) != 0U) {
    }
}

/*
 * COM_TIMER = TC0 (16-bit, GCLK2 = 2.0 MHz -> 0.5 us/tick)
 * Match Frequency mode: resets on CC0 match and triggers TC0_Handler -> PeriodElapsedCallback()
 */
void initComTimer(void)
{
    TC0_REGS->COUNT16.TC_CTRLA = TC_CTRLA_SWRST_Msk;
    tc_wait_sync(TC0_REGS, TC_SYNCBUSY_SWRST_Msk);

    TC0_REGS->COUNT16.TC_CTRLA =
        TC_CTRLA_MODE_COUNT16 |
        TC_CTRLA_PRESCALER_DIV1;
    TC0_REGS->COUNT16.TC_WAVE = TC_WAVE_WAVEGEN_MFRQ;
    TC0_REGS->COUNT16.TC_CC[0] = 0xFFFFU;
    tc_wait_sync(TC0_REGS, TC_SYNCBUSY_CC0_Msk);

    TC0_REGS->COUNT16.TC_INTENCLR = 0xFFU;
    TC0_REGS->COUNT16.TC_INTFLAG = 0xFFU;

    TC0_REGS->COUNT16.TC_CTRLA |= TC_CTRLA_ENABLE_Msk;
    tc_wait_sync(TC0_REGS, TC_SYNCBUSY_ENABLE_Msk);

    NVIC_SetPriority(TC0_IRQn, 0U);
    NVIC_EnableIRQ(TC0_IRQn);
}

/*
 * INTERVAL_TIMER = TC1 (16-bit, GCLK2 = 2.0 MHz -> 0.5 us/tick, free-running)
 */
void initIntervalTimer(void)
{
    TC1_REGS->COUNT16.TC_CTRLA = TC_CTRLA_SWRST_Msk;
    tc_wait_sync(TC1_REGS, TC_SYNCBUSY_SWRST_Msk);

    TC1_REGS->COUNT16.TC_CTRLA =
        TC_CTRLA_MODE_COUNT16 |
        TC_CTRLA_PRESCALER_DIV1;
    TC1_REGS->COUNT16.TC_WAVE = TC_WAVE_WAVEGEN_NFRQ;
    TC1_REGS->COUNT16.TC_CTRLA |= TC_CTRLA_ENABLE_Msk;
    tc_wait_sync(TC1_REGS, TC_SYNCBUSY_ENABLE_Msk);
}

/*
 * UTILITY_TIMER = TC2 (16-bit, GCLK3 = 1.0 MHz -> 1.0 us/tick, free-running)
 */
void initUtilityTimer(void)
{
    TC2_REGS->COUNT16.TC_CTRLA = TC_CTRLA_SWRST_Msk;
    tc_wait_sync(TC2_REGS, TC_SYNCBUSY_SWRST_Msk);

    TC2_REGS->COUNT16.TC_CTRLA =
        TC_CTRLA_MODE_COUNT16 |
        TC_CTRLA_PRESCALER_DIV1;
    TC2_REGS->COUNT16.TC_WAVE = TC_WAVE_WAVEGEN_NFRQ;
    TC2_REGS->COUNT16.TC_CTRLA |= TC_CTRLA_ENABLE_Msk;
    tc_wait_sync(TC2_REGS, TC_SYNCBUSY_ENABLE_Msk);
}

/*
 * TEN_KHZ_TIMER = TC3 (16-bit, GCLK3 = 1.0 MHz, MFRQ CC0 = 99 -> exact 10.000 kHz)
 */
void initTenKHzTimer(void)
{
    TC3_REGS->COUNT16.TC_CTRLA = TC_CTRLA_SWRST_Msk;
    tc_wait_sync(TC3_REGS, TC_SYNCBUSY_SWRST_Msk);

    TC3_REGS->COUNT16.TC_CTRLA =
        TC_CTRLA_MODE_COUNT16 |
        TC_CTRLA_PRESCALER_DIV1;
    TC3_REGS->COUNT16.TC_WAVE = TC_WAVE_WAVEGEN_MFRQ;
    TC3_REGS->COUNT16.TC_CC[0] = 99U;
    tc_wait_sync(TC3_REGS, TC_SYNCBUSY_CC0_Msk);

    TC3_REGS->COUNT16.TC_INTFLAG = 0xFFU;
    TC3_REGS->COUNT16.TC_INTENSET = TC_INTENSET_MC0_Msk;

    TC3_REGS->COUNT16.TC_CTRLA |= TC_CTRLA_ENABLE_Msk;
    tc_wait_sync(TC3_REGS, TC_SYNCBUSY_ENABLE_Msk);

    NVIC_SetPriority(TC3_IRQn, 2U);
    NVIC_EnableIRQ(TC3_IRQn);
}

/*
 * DShot / Servo Input Capture chain:
 *   PA22 (EIC/EXTINT[6], SENSE_BOTH) -> EVSYS CH0 (async) -> TCC2_MC_0 capture -> DMAC CH0
 *
 * Captures every rising & falling edge timestamp directly into dma_buffer[0..31],
 * matching AM32's native edge-timestamp buffer format with zero CPU overhead.
 */
void initDshotPWMTimer(void)
{
    /* 1. Configure EIC EXTINT[6] (PA22) for BOTH-edge event generation (no CPU IRQ) */
    EIC_REGS->EIC_CTRLA = EIC_CTRLA_SWRST_Msk;
    while ((EIC_REGS->EIC_SYNCBUSY & EIC_SYNCBUSY_SWRST_Msk) != 0U) {
    }
    EIC_REGS->EIC_ASYNCH = (1UL << INPUT_PIN_EXTINT);
    /* EXTINT6 lives in EIC_CONFIG0 bits [27:24] */
    EIC_REGS->EIC_CONFIG0 = EIC_CONFIG0_SENSE6_BOTH;
    EIC_REGS->EIC_EVCTRL = (1UL << INPUT_PIN_EXTINT);
    EIC_REGS->EIC_INTENCLR = 0xFFFFU;
    EIC_REGS->EIC_INTFLAG = 0xFFFFU;
    EIC_REGS->EIC_CTRLA = EIC_CTRLA_ENABLE_Msk;
    while ((EIC_REGS->EIC_SYNCBUSY & EIC_SYNCBUSY_ENABLE_Msk) != 0U) {
    }

    /* 2. Route EIC_EXTINT_6 -> TCC2_MC_0 via EVSYS Channel 0 (asynchronous path) */
    EVSYS_REGS->EVSYS_CTRLA = EVSYS_CTRLA_SWRST_Msk;
    EVSYS_REGS->EVSYS_CHANNEL[0] =
        EVSYS_CHANNEL_EVGEN(INPUT_PIN_EVSYS_GEN) |
        EVSYS_CHANNEL_PATH_ASYNCHRONOUS |
        EVSYS_CHANNEL_EDGSEL_NO_EVT_OUTPUT;
    /* EVSYS_USER[n] takes channel index + 1 (0 = disabled) */
    EVSYS_REGS->EVSYS_USER[EVENT_ID_USER_TCC2_MC_0] = EVSYS_USER_CHANNEL(1U);

    /* 3. Configure TCC2 (16-bit) in Capture mode on Channel 0 */
    TCC2_REGS->TCC_CTRLA = TCC_CTRLA_SWRST_Msk;
    tcc_wait_sync(TCC2_REGS, TCC_SYNCBUSY_SWRST_Msk);

    TCC2_REGS->TCC_CTRLA =
        TCC_CTRLA_PRESCALER_DIV1 |
        TCC_CTRLA_CPTEN0_Msk;

    TCC2_REGS->TCC_EVCTRL = TCC_EVCTRL_MCEI0_Msk;
    TCC2_REGS->TCC_PER = 0xFFFFU;
    tcc_wait_sync(TCC2_REGS, TCC_SYNCBUSY_PER_Msk);

    TCC2_REGS->TCC_INTENCLR = 0xFFFFFFFFU;
    TCC2_REGS->TCC_INTFLAG = 0xFFFFFFFFU;

    TCC2_REGS->TCC_CTRLA |= TCC_CTRLA_ENABLE_Msk;
    tcc_wait_sync(TCC2_REGS, TCC_SYNCBUSY_ENABLE_Msk);
}

void resetInputCaptureTimer(void)
{
    TCC2_REGS->TCC_COUNT = 0U;
    tcc_wait_sync(TCC2_REGS, TCC_SYNCBUSY_COUNT_Msk);
    TCC2_REGS->TCC_INTFLAG = TCC_INTFLAG_MC0_Msk | TCC_INTFLAG_OVF_Msk;
}
