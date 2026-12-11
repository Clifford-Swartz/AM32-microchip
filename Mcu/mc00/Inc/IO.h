/*
 * IO.h - Single-wire DShot RX/TX and Servo PWM interface for PIC32CM MC00
 */

#ifndef MCU_MC00_INC_IO_H_
#define MCU_MC00_INC_IO_H_

#include "main.h"

void changeToOutput(void);
void changeToInput(void);
void receiveDshotDma(void);
void sendDshotDma(void);
void doDshotCorrection(void);

uint8_t getInputPinState(void);
void setInputPullDown(void);
void setInputPullUp(void);
void setInputPullNone(void);

extern volatile char send_telemetry;
extern volatile int16_t degrees_celsius;

extern uint16_t ADC_raw_volts;
extern uint16_t servo_low_threshold;
extern uint16_t servo_high_threshold;
extern uint16_t servo_neutral;
extern uint8_t servo_dead_band;

#endif /* MCU_MC00_INC_IO_H_ */
