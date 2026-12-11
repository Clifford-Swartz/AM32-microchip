/*
 * phaseouts.c - Glitch-free 6-step BLDC commutation via TCC0 Pattern Generator (PATT)
 *
 * TCC0 Output Mapping (OTMX = 0 with WEXCTRL DTI enabled):
 *   Phase A: High = WO[0] (bit 0), Low = WO[4] (bit 4)
 *   Phase B: High = WO[1] (bit 1), Low = WO[5] (bit 5)
 *   Phase C: High = WO[2] (bit 2), Low = WO[6] (bit 6)
 *
 * TCC_PATT Register (16-bit):
 *   Bits [7:0]  = PGE (1 = override output with PGV, 0 = normal complementary PWM w/ DTI)
 *   Bits [15:8] = PGV (override output level: 0 = LOW, 1 = HIGH)
 *
 * Every commutation step is ONE atomic 16-bit register write with zero shoot-through window.
 */

#include "phaseouts.h"

extern char prop_brake_active;

#define WO_A_HI  (1U << 0)
#define WO_B_HI  (1U << 1)
#define WO_C_HI  (1U << 2)
#define WO_A_LO  (1U << 4)
#define WO_B_LO  (1U << 5)
#define WO_C_LO  (1U << 6)

#define PATT_MAKE(pge, pgv)  ((uint16_t)(((uint16_t)(pgv) << 8) | ((uint16_t)(pge) & 0xFFU)))

/* Phase state building blocks */
#define PH_A_FLOAT     PATT_MAKE(WO_A_HI | WO_A_LO, 0U)
#define PH_B_FLOAT     PATT_MAKE(WO_B_HI | WO_B_LO, 0U)
#define PH_C_FLOAT     PATT_MAKE(WO_C_HI | WO_C_LO, 0U)

#define PH_A_LOW       PATT_MAKE(WO_A_HI | WO_A_LO, WO_A_LO)
#define PH_B_LOW       PATT_MAKE(WO_B_HI | WO_B_LO, WO_B_LO)
#define PH_C_LOW       PATT_MAKE(WO_C_HI | WO_C_LO, WO_C_LO)

#define PH_A_COMP_PWM  PATT_MAKE(0U, 0U)
#define PH_B_COMP_PWM  PATT_MAKE(0U, 0U)
#define PH_C_COMP_PWM  PATT_MAKE(0U, 0U)

#define PH_A_HI_PWM    PATT_MAKE(WO_A_LO, 0U)
#define PH_B_HI_PWM    PATT_MAKE(WO_B_LO, 0U)
#define PH_C_HI_PWM    PATT_MAKE(WO_C_LO, 0U)

static inline void applyPhasePattern(uint16_t patt)
{
    TCC0_REGS->TCC_PATT = patt;
    tcc_wait_sync(TCC0_REGS, TCC_SYNCBUSY_PATT_Msk);
}

void comStep(char newStep)
{
    uint16_t patt = PH_A_FLOAT | PH_B_FLOAT | PH_C_FLOAT;

    switch (newStep) {
    case 1: /* A-B: A PWM, B LOW, C FLOAT */
        patt = (temp_comp_pwm ? PH_A_COMP_PWM : PH_A_HI_PWM) | PH_B_LOW | PH_C_FLOAT;
        break;
    case 2: /* C-B: A FLOAT, B LOW, C PWM */
        patt = PH_A_FLOAT | PH_B_LOW | (temp_comp_pwm ? PH_C_COMP_PWM : PH_C_HI_PWM);
        break;
    case 3: /* C-A: A LOW, B FLOAT, C PWM */
        patt = PH_A_LOW | PH_B_FLOAT | (temp_comp_pwm ? PH_C_COMP_PWM : PH_C_HI_PWM);
        break;
    case 4: /* B-A: A LOW, B PWM, C FLOAT */
        patt = PH_A_LOW | (temp_comp_pwm ? PH_B_COMP_PWM : PH_B_HI_PWM) | PH_C_FLOAT;
        break;
    case 5: /* B-C: A FLOAT, B PWM, C LOW */
        patt = PH_A_FLOAT | (temp_comp_pwm ? PH_B_COMP_PWM : PH_B_HI_PWM) | PH_C_LOW;
        break;
    case 6: /* A-C: A PWM, B FLOAT, C LOW */
        patt = (temp_comp_pwm ? PH_A_COMP_PWM : PH_A_HI_PWM) | PH_B_FLOAT | PH_C_LOW;
        break;
    default:
        break;
    }

    applyPhasePattern(patt);
}

void allOff(void)
{
    applyPhasePattern(PH_A_FLOAT | PH_B_FLOAT | PH_C_FLOAT);
}

void fullBrake(void)
{
    applyPhasePattern(PH_A_LOW | PH_B_LOW | PH_C_LOW);
}

void allpwm(void)
{
    /* All 3 phases driven with complementary PWM (used for sine startup) */
    applyPhasePattern(PH_A_COMP_PWM | PH_B_COMP_PWM | PH_C_COMP_PWM);
}

void proportionalBrake(void)
{
    /* Low-side FETs modulated via complementary PWM while high-side FETs are masked OFF */
    uint16_t patt = PATT_MAKE(WO_A_HI | WO_B_HI | WO_C_HI, 0U);
    applyPhasePattern(patt);
}

void twoChannelForward(void)
{
    /* Brushed forward: Phase A PWM, Phase B LOW, Phase C FLOAT */
    applyPhasePattern(PH_A_HI_PWM | PH_B_LOW | PH_C_FLOAT);
}

void twoChannelReverse(void)
{
    /* Brushed reverse: Phase A LOW, Phase B PWM, Phase C FLOAT */
    applyPhasePattern(PH_A_LOW | PH_B_HI_PWM | PH_C_FLOAT);
}
