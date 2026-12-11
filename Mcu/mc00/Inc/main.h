/*
 * main.h - Master HAL include for Microchip PIC32CM1216MC00032 AM32 port
 */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <string.h>
#include "pic32cm1216mc00032.h"
#include "targets.h"
#include "mc00_common.h"
#include "peripherals.h"
#include "tcc_pwm.h"
#include "phaseouts.h"
#include "comparator.h"
#include "timers.h"
#include "DMA.h"
#include "IO.h"
#include "ADC.h"
#include "serial_telemetry.h"
#include "mc00_it.h"

#ifndef RESET
#define RESET 0
#endif

#ifdef USE_ADC_INPUT
#define ADCDataDMA_size 4
#else
#define ADCDataDMA_size 3
#endif

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
