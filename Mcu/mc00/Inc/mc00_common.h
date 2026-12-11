/*
 * mc00_common.h - Shared register & pin-mux helpers for Microchip PIC32CM / SAM
 */

#ifndef MCU_MC00_INC_MC00_COMMON_H_
#define MCU_MC00_INC_MC00_COMMON_H_

#include <stdint.h>
#include "pic32cm1216mc00032.h"

/* Configure a PORT group 0 (PAxx) pin to peripheral mux function (0=A .. 9=J) */
static inline void port_set_pin_mux(uint8_t pin, uint8_t mux_func, uint8_t pull_en, uint8_t pull_up)
{
    uint8_t reg_idx = pin >> 1;
    uint8_t pmux = PORT_REGS->GROUP[0].PORT_PMUX[reg_idx];
    if (pin & 1U) {
        pmux = (uint8_t)((pmux & ~PORT_PMUX_PMUXO_Msk) | PORT_PMUX_PMUXO(mux_func));
    } else {
        pmux = (uint8_t)((pmux & ~PORT_PMUX_PMUXE_Msk) | PORT_PMUX_PMUXE(mux_func));
    }
    PORT_REGS->GROUP[0].PORT_PMUX[reg_idx] = pmux;

    if (pull_en) {
        if (pull_up) {
            PORT_REGS->GROUP[0].PORT_OUTSET = (1UL << pin);
        } else {
            PORT_REGS->GROUP[0].PORT_OUTCLR = (1UL << pin);
        }
    }
    PORT_REGS->GROUP[0].PORT_PINCFG[pin] =
        (uint8_t)(PORT_PINCFG_PMUXEN_Msk | PORT_PINCFG_INEN_Msk |
                  (pull_en ? PORT_PINCFG_PULLEN_Msk : 0U));
}

/* Configure a PORT group 0 (PAxx) pin as analog input (PMUX=B, input buffer off) */
static inline void port_set_pin_analog(uint8_t pin)
{
    uint8_t reg_idx = pin >> 1;
    uint8_t pmux = PORT_REGS->GROUP[0].PORT_PMUX[reg_idx];
    if (pin & 1U) {
        pmux = (uint8_t)((pmux & ~PORT_PMUX_PMUXO_Msk) | PORT_PMUX_PMUXO(1U));
    } else {
        pmux = (uint8_t)((pmux & ~PORT_PMUX_PMUXE_Msk) | PORT_PMUX_PMUXE(1U));
    }
    PORT_REGS->GROUP[0].PORT_PMUX[reg_idx] = pmux;
    PORT_REGS->GROUP[0].PORT_DIRCLR = (1UL << pin);
    PORT_REGS->GROUP[0].PORT_PINCFG[pin] = (uint8_t)PORT_PINCFG_PMUXEN_Msk;
}

/* Configure a PORT group 0 (PAxx) pin as plain GPIO input */
static inline void port_set_pin_gpio_input(uint8_t pin, uint8_t pull_en, uint8_t pull_up)
{
    PORT_REGS->GROUP[0].PORT_DIRCLR = (1UL << pin);
    if (pull_en) {
        if (pull_up) {
            PORT_REGS->GROUP[0].PORT_OUTSET = (1UL << pin);
        } else {
            PORT_REGS->GROUP[0].PORT_OUTCLR = (1UL << pin);
        }
    }
    PORT_REGS->GROUP[0].PORT_PINCFG[pin] =
        (uint8_t)(PORT_PINCFG_INEN_Msk | (pull_en ? PORT_PINCFG_PULLEN_Msk : 0U));
}

/* Configure a PORT group 0 (PAxx) pin as plain GPIO output */
static inline void port_set_pin_gpio_output(uint8_t pin, uint8_t level)
{
    if (level) {
        PORT_REGS->GROUP[0].PORT_OUTSET = (1UL << pin);
    } else {
        PORT_REGS->GROUP[0].PORT_OUTCLR = (1UL << pin);
    }
    PORT_REGS->GROUP[0].PORT_DIRSET = (1UL << pin);
    PORT_REGS->GROUP[0].PORT_PINCFG[pin] = 0U;
}

static inline void tcc_wait_sync(tcc_registers_t *tcc, uint32_t mask)
{
    while ((tcc->TCC_SYNCBUSY & mask) != 0U) {
    }
}

static inline void tc_wait_sync(tc_registers_t *tc, uint32_t mask)
{
    while ((tc->COUNT16.TC_SYNCBUSY & mask) != 0U) {
    }
}

#endif /* MCU_MC00_INC_MC00_COMMON_H_ */
