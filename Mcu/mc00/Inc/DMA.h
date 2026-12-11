/*
 * DMA.h - DMAC channels & descriptor tables for PIC32CM MC00
 */

#ifndef MCU_MC00_INC_DMA_H_
#define MCU_MC00_INC_DMA_H_

#include "main.h"

void initDMAC(void);
void initDMA_DshotRX(void);
void initDMA_ADC(void);
void initDMA_UART(void);
void initDMA_DshotTX(void);

void dmacStartDshotRX(uint16_t count);
void dmacStopDshotRX(void);
void dmacStartDshotTX(const uint8_t *buf, uint16_t count);
void dmacStartADC(void);
void dmacStartUART(uint16_t bytes);

#endif /* MCU_MC00_INC_DMA_H_ */
