/*
 * serial_telemetry.h - KISS 115200 baud telemetry via SERCOM1 USART + DMAC
 */

#ifndef MCU_MC00_INC_SERIAL_TELEMETRY_H_
#define MCU_MC00_INC_SERIAL_TELEMETRY_H_

#include "main.h"

void telem_UART_Init(void);
void enable_telem_UART(void);
void send_telem_DMA(uint8_t bytes);

#endif /* MCU_MC00_INC_SERIAL_TELEMETRY_H_ */
