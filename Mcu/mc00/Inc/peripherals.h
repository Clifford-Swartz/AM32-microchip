/*
 * peripherals.h - Clock, bus, GPIO, and peripheral init for PIC32CM MC00
 */

#ifndef MCU_MC00_INC_PERIPHERALS_H_
#define MCU_MC00_INC_PERIPHERALS_H_

#include "main.h"

void initAfterJump(void);
void initCorePeripherals(void);
void enableCorePeripherals(void);
void SystemInit(void);
void SystemClock_Config(void);
void initGPIO(void);
void initSPI(void);
void setLed(uint8_t on);

#endif /* MCU_MC00_INC_PERIPHERALS_H_ */
