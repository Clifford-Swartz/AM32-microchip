/*
 * phaseouts.h - 6-step BLDC commutation & braking via TCC0 PATT/WEXCTRL
 */

#ifndef MCU_MC00_INC_PHASEOUTS_H_
#define MCU_MC00_INC_PHASEOUTS_H_

#include "main.h"
#include "common.h"

void allOff(void);
void comStep(char newStep);
void fullBrake(void);
void allpwm(void);
void proportionalBrake(void);
void twoChannelForward(void);
void twoChannelReverse(void);

#endif /* MCU_MC00_INC_PHASEOUTS_H_ */
