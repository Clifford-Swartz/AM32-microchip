/*
 * timers.h - Commutation, interval, utility, 10 kHz, DShot IC, and WDT timers
 *
 * Timer Allocation on PIC32CM1216MC00032:
 *   TCC0 : 3-phase complementary Motor PWM (GCLK1 = 96 MHz, DIV2 -> 48 MHz default)
 *   TCC2 : Single-wire DShot / Servo PWM input capture (GCLK0 = 48 MHz)
 *   TC0  : COM_TIMER      (GCLK2 = 2 MHz -> 0.5 us/tick)
 *   TC1  : INTERVAL_TIMER (GCLK2 = 2 MHz -> 0.5 us/tick)
 *   TC2  : UTILITY_TIMER  (GCLK3 = 1 MHz -> 1.0 us/tick, free-running)
 *   TC3  : TEN_KHZ_TIMER  (GCLK3 = 1 MHz -> MFRQ CC0=99 -> 10.000 kHz)
 *   WDT  : Watchdog timer
 */

#ifndef MCU_MC00_INC_TIMERS_H_
#define MCU_MC00_INC_TIMERS_H_

#include "main.h"

static inline uint16_t tc_read_count16(tc_registers_t *tc)
{
    tc->COUNT16.TC_CTRLBSET = (uint8_t)TC_CTRLBSET_CMD_READSYNC;
    while ((tc->COUNT16.TC_SYNCBUSY & (TC_SYNCBUSY_COUNT_Msk | TC_SYNCBUSY_CTRLB_Msk)) != 0U) {
    }
    return tc->COUNT16.TC_COUNT;
}

static inline void tc_write_count16(tc_registers_t *tc, uint16_t val)
{
    tc->COUNT16.TC_COUNT = val;
    while ((tc->COUNT16.TC_SYNCBUSY & TC_SYNCBUSY_COUNT_Msk) != 0U) {
    }
}

static inline void tc_write_cc0_16(tc_registers_t *tc, uint16_t val)
{
    tc->COUNT16.TC_CC[0] = val;
    while ((tc->COUNT16.TC_SYNCBUSY & TC_SYNCBUSY_CC0_Msk) != 0U) {
    }
}

/* Watchdog reload */
#define RELOAD_WATCHDOG_COUNTER() do { \
    if ((WDT_REGS->WDT_SYNCBUSY & WDT_SYNCBUSY_CLEAR_Msk) == 0U) { \
        WDT_REGS->WDT_CLEAR = WDT_CLEAR_CLEAR_KEY; \
    } \
} while (0)

/* Commutation timer (TC0, 0.5 us/tick) */
#define SET_AND_ENABLE_COM_INT(time) do { \
    TC0_REGS->COUNT16.TC_INTENCLR = (uint8_t)TC_INTENCLR_MC0_Msk; \
    tc_write_cc0_16(TC0_REGS, (uint16_t)(time)); \
    tc_write_count16(TC0_REGS, 0U); \
    TC0_REGS->COUNT16.TC_INTFLAG = (uint8_t)TC_INTFLAG_MC0_Msk; \
    TC0_REGS->COUNT16.TC_INTENSET = (uint8_t)TC_INTENSET_MC0_Msk; \
} while (0)

#define ENABLE_COM_TIMER_INT() do { \
    TC0_REGS->COUNT16.TC_INTENSET = (uint8_t)TC_INTENSET_MC0_Msk; \
} while (0)

#define DISABLE_COM_TIMER_INT() do { \
    TC0_REGS->COUNT16.TC_INTENCLR = (uint8_t)TC_INTENCLR_MC0_Msk; \
} while (0)

#define COM_TIMER_RELOAD_VALUE (TC0_REGS->COUNT16.TC_CC[0])

#define START_COM_TIMER_PERIODIC(time) do { \
    TC0_REGS->COUNT16.TC_INTENCLR = (uint8_t)TC_INTENCLR_MC0_Msk; \
    tc_write_cc0_16(TC0_REGS, (uint16_t)(time)); \
    tc_write_count16(TC0_REGS, 0U); \
    TC0_REGS->COUNT16.TC_INTFLAG = (uint8_t)TC_INTFLAG_MC0_Msk; \
    TC0_REGS->COUNT16.TC_INTENSET = (uint8_t)TC_INTENSET_MC0_Msk; \
} while (0)

#define STOP_COM_TIMER_PERIODIC(time) do { \
    TC0_REGS->COUNT16.TC_INTENCLR = (uint8_t)TC_INTENCLR_MC0_Msk; \
    tc_write_cc0_16(TC0_REGS, (uint16_t)(time)); \
    TC0_REGS->COUNT16.TC_INTFLAG = (uint8_t)TC_INTFLAG_MC0_Msk; \
    NVIC_ClearPendingIRQ(COM_TIMER_IRQ); \
} while (0)

/* Interval timer (TC1, 0.5 us/tick) */
#define SET_INTERVAL_TIMER_COUNT(intertime) tc_write_count16(TC1_REGS, (uint16_t)(intertime))
#define INTERVAL_TIMER_COUNT                tc_read_count16(TC1_REGS)

/* Utility timer (TC2, 1.0 us/tick) */
#define UTILITY_TIMER_US16()                tc_read_count16(TC2_REGS)

void MX_IWDG_Init(void);
void initDshotPWMTimer(void);
void initComTimer(void);
void initIntervalTimer(void);
void initUtilityTimer(void);
void initTenKHzTimer(void);
void resetInputCaptureTimer(void);

#endif /* MCU_MC00_INC_TIMERS_H_ */
