/*
 * comparator.c - Sensorless BEMF zero-crossing comparator via PIC32CM AC peripheral
 *
 * Pin Mapping (PIC32CM1216MC00032 QFN-32):
 *   PA04 = AC/AIN[0] -> MUXNEG = PIN0 (Virtual Neutral / Common Star Point)
 *   PA05 = AC/AIN[1] -> MUXPOS = PIN1 (Phase A BEMF voltage divider)
 *   PA06 = AC/AIN[2] -> MUXPOS = PIN2 (Phase B BEMF voltage divider)
 *   PA07 = AC/AIN[3] -> MUXPOS = PIN3 (Phase C BEMF voltage divider)
 */

#include "comparator.h"

static uint32_t ac_current_muxpos = AC_COMPCTRL_MUXPOS_AIN1;

static inline void ac_wait_sync(uint32_t mask)
{
    while ((AC_REGS->AC_SYNCBUSY & mask) != 0U) {
    }
}

void initComparator(void)
{
    AC_REGS->AC_CTRLA = AC_CTRLA_SWRST_Msk;
    ac_wait_sync(AC_SYNCBUSY_SWRST_Msk);

    /* Configure Comparator 0: High speed, hysteresis, 3-sample majority filter, MUXNEG=AIN0 (PA04) */
    AC_REGS->AC_COMPCTRL[0] =
        AC_COMPCTRL_MUXPOS_AIN1 |
        AC_COMPCTRL_MUXNEG_AIN0 |
        AC_COMPCTRL_INTSEL_RISING |
        AC_COMPCTRL_HYSTEN_Msk |
        AC_COMPCTRL_FLEN_MAJ3 |
        AC_COMPCTRL_SPEED_HIGH |
        AC_COMPCTRL_ENABLE_Msk;
    ac_wait_sync(AC_SYNCBUSY_COMPCTRL0_Msk);

    AC_REGS->AC_INTENCLR = AC_INTENCLR_COMP0_Msk;
    AC_REGS->AC_INTFLAG = AC_INTFLAG_COMP0_Msk;

    NVIC_SetPriority(AC_IRQn, 0U);
    NVIC_EnableIRQ(AC_IRQn);
}

void enableComparator(void)
{
    AC_REGS->AC_CTRLA = AC_CTRLA_ENABLE_Msk;
    ac_wait_sync(AC_SYNCBUSY_ENABLE_Msk);
}

void disableComparators(void)
{
    AC_REGS->AC_INTENCLR = AC_INTENCLR_COMP0_Msk;
    AC_REGS->AC_CTRLA = 0U;
    ac_wait_sync(AC_SYNCBUSY_ENABLE_Msk);
}

uint8_t getCompOutputLevel(void)
{
    return (uint8_t)((AC_REGS->AC_STATUSA & AC_STATUSA_STATE0_Msk) != 0U ? 1U : 0U);
}

void maskPhaseInterrupts(void)
{
    AC_REGS->AC_INTENCLR = AC_INTENCLR_COMP0_Msk;
    AC_REGS->AC_INTFLAG = AC_INTFLAG_COMP0_Msk;
}

void enableCompInterrupts(void)
{
    AC_REGS->AC_INTFLAG = AC_INTFLAG_COMP0_Msk;
    AC_REGS->AC_INTENSET = AC_INTENSET_COMP0_Msk;
}

void changeCompInput(void)
{
    /* Select floating phase for current commutation step */
    if (step == 1 || step == 4) {
        ac_current_muxpos = BEMF_PHASE_C_MUXPOS;
    } else if (step == 2 || step == 5) {
        ac_current_muxpos = BEMF_PHASE_A_MUXPOS;
    } else {
        ac_current_muxpos = BEMF_PHASE_B_MUXPOS;
    }

    uint32_t intsel = rising ? AC_COMPCTRL_INTSEL_RISING : AC_COMPCTRL_INTSEL_FALLING;

    /* COMPCTRL[0] is enable-protected: briefly disable COMP0, update mux/edge, re-enable */
    uint8_t was_int_enabled = (uint8_t)(AC_REGS->AC_INTENSET & AC_INTENSET_COMP0_Msk);
    AC_REGS->AC_INTENCLR = AC_INTENCLR_COMP0_Msk;

    AC_REGS->AC_COMPCTRL[0] &= ~AC_COMPCTRL_ENABLE_Msk;
    ac_wait_sync(AC_SYNCBUSY_COMPCTRL0_Msk);

    AC_REGS->AC_COMPCTRL[0] =
        ac_current_muxpos |
        BEMF_COMMON_MUXNEG |
        intsel |
        AC_COMPCTRL_HYSTEN_Msk |
        AC_COMPCTRL_FLEN_MAJ3 |
        AC_COMPCTRL_SPEED_HIGH |
        AC_COMPCTRL_ENABLE_Msk;
    ac_wait_sync(AC_SYNCBUSY_COMPCTRL0_Msk);

    AC_REGS->AC_INTFLAG = AC_INTFLAG_COMP0_Msk;
    if (was_int_enabled) {
        AC_REGS->AC_INTENSET = AC_INTENSET_COMP0_Msk;
    }
}
