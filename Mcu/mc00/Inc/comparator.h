/*
 * comparator.h - Sensorless BEMF zero-crossing comparator (AC peripheral)
 */

#ifndef MCU_MC00_INC_COMPARATOR_H_
#define MCU_MC00_INC_COMPARATOR_H_

#include "main.h"

void initComparator(void);
void enableComparator(void);
void disableComparators(void);
uint8_t getCompOutputLevel(void);
void maskPhaseInterrupts(void);
void enableCompInterrupts(void);
void changeCompInput(void);

extern volatile char rising;
extern char step;

#endif /* MCU_MC00_INC_COMPARATOR_H_ */
