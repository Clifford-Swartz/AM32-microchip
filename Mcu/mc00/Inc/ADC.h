/*
 * ADC.h - ADC0 voltage, current, and temperature sensing via DMAC
 */

#ifndef MCU_MC00_INC_ADC_H_
#define MCU_MC00_INC_ADC_H_

#include "main.h"

void initADC(void);
void enableADC(void);
void startADCConversion(void);
void ADC_DMA_Callback(void);
int16_t getConvertedDegrees(uint16_t adcrawtemp);

#endif /* MCU_MC00_INC_ADC_H_ */
