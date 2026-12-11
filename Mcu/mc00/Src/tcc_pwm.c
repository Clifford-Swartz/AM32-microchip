/*
 * tcc_pwm.c - TCC0 3-phase complementary PWM with hardware dead-time & PATT
 *
 * Clocked from GCLK1 (96 MHz via FDPLL96M):
 *   - Default mode (PRESCALER_DIV2 -> 48 MHz): TIM1_AUTORELOAD = 1999 -> 24.000 kHz
 *     (matches AM32's 48 MHz STM32F051 scaling verbatim for sounds, variable PWM, and dead-time)
 *   - High-res mode (#define MC00_TCC0_96MHZ, PRESCALER_DIV1 -> 96 MHz):
 *     TIM1_AUTORELOAD = 3999 -> 24.000 kHz at 10.4 ns resolution
 */

#include "tcc_pwm.h"

#ifdef MC00_TCC0_96MHZ
#define TCC0_BASE_PRESCALER  TCC_CTRLA_PRESCALER_DIV1
#define TCC0_SOUND_SCALE     2U
#else
#define TCC0_BASE_PRESCALER  TCC_CTRLA_PRESCALER_DIV2
#define TCC0_SOUND_SCALE     1U
#endif

static uint8_t tcc0_running = 0U;

void initTccPwm(void)
{
    TCC0_REGS->TCC_CTRLA = TCC_CTRLA_SWRST_Msk;
    tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_SWRST_Msk);

    /* Normal PWM (single-slope up-counting, reload on PER) */
    TCC0_REGS->TCC_WAVE = TCC_WAVE_WAVEGEN_NPWM;
    tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_WAVE_Msk);

    /*
     * Waveform Extension Control:
     *   OTMX = 0 : CC[0] -> WO[0]/WO[4], CC[1] -> WO[1]/WO[5], CC[2] -> WO[2]/WO[6]
     *   DTIEN0..2: Hardware dead-time insertion on all 3 complementary phase pairs
     *   DTLS/DTHS: Dead-time counts in GCLK_TCC0 cycles (at 96 MHz, 1 count = 10.4 ns)
     */
    TCC0_REGS->TCC_WEXCTRL =
        TCC_WEXCTRL_OTMX(0U) |
        TCC_WEXCTRL_DTIEN0_Msk |
        TCC_WEXCTRL_DTIEN1_Msk |
        TCC_WEXCTRL_DTIEN2_Msk |
        TCC_WEXCTRL_DTLS(DEAD_TIME) |
        TCC_WEXCTRL_DTHS(DEAD_TIME);

#ifdef INVERT_PWM
    TCC0_REGS->TCC_DRVCTRL =
        TCC_DRVCTRL_INVEN0_Msk | TCC_DRVCTRL_INVEN1_Msk | TCC_DRVCTRL_INVEN2_Msk |
        TCC_DRVCTRL_INVEN4_Msk | TCC_DRVCTRL_INVEN5_Msk | TCC_DRVCTRL_INVEN6_Msk;
#else
    TCC0_REGS->TCC_DRVCTRL = 0U;
#endif

    /* Safe startup: override all 6 outputs (WO[0..2], WO[4..6]) to LOW */
    TCC0_REGS->TCC_PATT = 0x0077U;
    tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_PATT_Msk);

    TCC0_REGS->TCC_PER = TIM1_AUTORELOAD;
    tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_PER_Msk);

    TCC0_REGS->TCC_CC[0] = 0U;
    TCC0_REGS->TCC_CC[1] = 0U;
    TCC0_REGS->TCC_CC[2] = 0U;
    tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_CC0_Msk | TCC_SYNCBUSY_CC1_Msk | TCC_SYNCBUSY_CC2_Msk);

    TCC0_REGS->TCC_CTRLA = TCC0_BASE_PRESCALER;
    tcc0_running = 0U;
}

void enableTccPwm(void)
{
    TCC0_REGS->TCC_CTRLA |= TCC_CTRLA_ENABLE_Msk;
    tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_ENABLE_Msk);
    tcc0_running = 1U;
}

void setTccDeadTime(uint8_t dt_counts)
{
    uint32_t was_enabled = TCC0_REGS->TCC_CTRLA & TCC_CTRLA_ENABLE_Msk;
    if (was_enabled != 0U) {
        TCC0_REGS->TCC_CTRLA &= ~TCC_CTRLA_ENABLE_Msk;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_ENABLE_Msk);
    }

    uint32_t wex = TCC0_REGS->TCC_WEXCTRL;
    wex &= ~(TCC_WEXCTRL_DTLS_Msk | TCC_WEXCTRL_DTHS_Msk);
    wex |= TCC_WEXCTRL_DTLS(dt_counts) | TCC_WEXCTRL_DTHS(dt_counts);
    TCC0_REGS->TCC_WEXCTRL = wex;

    if (was_enabled != 0U) {
        TCC0_REGS->TCC_CTRLA |= TCC_CTRLA_ENABLE_Msk;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_ENABLE_Msk);
    }
}

/*
 * AM32 sounds.c calls SET_PRESCALER_PWM(presc) expecting STM32 TIM1->PSC = presc
 * (i.e. frequency = 48 MHz / ((presc + 1) * (ARR + 1))).
 * Since TCC0 has power-of-2 prescalers only, we map:
 *   presc == 0 -> normal motor run clock (TCC0_BASE_PRESCALER, PER = TIM1_AUTORELOAD)
 *   presc >  0 -> DIV64 (1.5 MHz from 96 MHz) and scale PER so tone pitch matches STM32F051!
 */
void setTccPrescalerForSound(uint16_t presc)
{
    uint32_t was_enabled = TCC0_REGS->TCC_CTRLA & TCC_CTRLA_ENABLE_Msk;
    if (was_enabled != 0U) {
        TCC0_REGS->TCC_CTRLA &= ~TCC_CTRLA_ENABLE_Msk;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_ENABLE_Msk);
    }

    uint32_t ctrla = TCC0_REGS->TCC_CTRLA & ~TCC_CTRLA_PRESCALER_Msk;
    if (presc == 0U) {
        ctrla |= TCC0_BASE_PRESCALER;
        TCC0_REGS->TCC_CTRLA = ctrla;
        TCC0_REGS->TCC_PER = TIM1_AUTORELOAD;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_PER_Msk);
    } else {
        /* 96 MHz / 64 = 1.5 MHz; STM32 48 MHz / (presc + 1) with ARR=1000 =>
         * PER = 1500000 / (48000000 / ((presc + 1) * 1000)) = (presc + 1) * 31.25 */
        ctrla |= TCC_CTRLA_PRESCALER_DIV64;
        TCC0_REGS->TCC_CTRLA = ctrla;
        uint32_t scaled_per = ((uint32_t)(presc + 1U) * 125U) >> 2;
        if (scaled_per < 50U) {
            scaled_per = 50U;
        }
        TCC0_REGS->TCC_PER = scaled_per * TCC0_SOUND_SCALE;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_PER_Msk);
    }

    if (was_enabled != 0U) {
        TCC0_REGS->TCC_CTRLA |= TCC_CTRLA_ENABLE_Msk;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_ENABLE_Msk);
    }
}

void setTccAutoReload(uint32_t relval)
{
    if (tcc0_running) {
        TCC0_REGS->TCC_PERBUF = relval;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_PER_Msk);
    } else {
        TCC0_REGS->TCC_PER = relval;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_PER_Msk);
    }
}

void setTccDutyCycleAll(uint32_t newdc)
{
    if (tcc0_running) {
        TCC0_REGS->TCC_CCBUF[0] = newdc;
        TCC0_REGS->TCC_CCBUF[1] = newdc;
        TCC0_REGS->TCC_CCBUF[2] = newdc;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_CC0_Msk | TCC_SYNCBUSY_CC1_Msk | TCC_SYNCBUSY_CC2_Msk);
    } else {
        TCC0_REGS->TCC_CC[0] = newdc;
        TCC0_REGS->TCC_CC[1] = newdc;
        TCC0_REGS->TCC_CC[2] = newdc;
        tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_CC0_Msk | TCC_SYNCBUSY_CC1_Msk | TCC_SYNCBUSY_CC2_Msk);
    }
}

void setPWMCompare1(uint16_t compareone)
{
    TCC0_REGS->TCC_CCBUF[0] = compareone;
}

void setPWMCompare2(uint16_t comparetwo)
{
    TCC0_REGS->TCC_CCBUF[1] = comparetwo;
}

void setPWMCompare3(uint16_t comparethree)
{
    TCC0_REGS->TCC_CCBUF[2] = comparethree;
}

void generatePwmTimerEvent(void)
{
    TCC0_REGS->TCC_CTRLBSET = TCC_CTRLBSET_CMD_UPDATE;
    tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_CTRLB_Msk);
}
