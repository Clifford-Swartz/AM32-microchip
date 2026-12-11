/*
 * mc00_it.h - Interrupt handler declarations for PIC32CM1216MC00032
 */

#ifndef MCU_MC00_INC_MC00_IT_H_
#define MCU_MC00_INC_MC00_IT_H_

#include "main.h"

void AC_Handler(void);
void TC0_Handler(void);
void TC3_Handler(void);
void TCC2_Handler(void);
void DMAC_Handler(void);
void SERCOM3_Handler(void);

#endif /* MCU_MC00_INC_MC00_IT_H_ */
