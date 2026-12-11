/*
 * ADC.c - ADC0 12-bit hardware sequence scan via DMAC CH1 on PIC32CM1216MC00032
 *
 * Channel scan order (ascending AIN index per ADC0 SEQCTRL):
 *   ADCDataDMA[0] = AIN0  (PA02) -> Battery Voltage
 *   ADCDataDMA[1] = AIN1  (PA03) -> Current Sense
 *   ADCDataDMA[2] = AIN11 (PA11) -> External NTC / Board Temp
 */

#include "ADC.h"

uint16_t ADCDataDMA[ADCDataDMA_size];

extern uint16_t ADC_raw_temp;
extern uint16_t ADC_raw_volts;
extern uint16_t ADC_raw_current;
extern uint16_t ADC_raw_input;

static inline void adc_wait_sync(uint16_t mask)
{
    while ((ADC0_REGS->ADC_SYNCBUSY & mask) != 0U) {
    }
}

void initADC(void)
{
    ADC0_REGS->ADC_CTRLA = ADC_CTRLA_SWRST_Msk;
    adc_wait_sync(ADC_SYNCBUSY_SWRST_Msk);

    /* Load factory bias calibration from OTP5 fuses */
    uint32_t otp = *(volatile const uint32_t *)OTP5_ADDR;
    uint16_t biascomp = (uint16_t)(otp & 0x07U);
    uint16_t biasref  = (uint16_t)((otp >> 3) & 0x07U);
    ADC0_REGS->ADC_CALIB = ADC_CALIB_BIASCOMP(biascomp) | ADC_CALIB_BIASREFBUF(biasref);

    /* 48 MHz / 16 = 3.0 MHz ADC clock (~12-bit @ ~200 ksps, well within 16 MHz max) */
    ADC0_REGS->ADC_CTRLB = ADC_CTRLB_PRESCALER_DIV16;

    /* Reference = INTVCC2 (VDDANA), 12-bit resolution, single-ended against GND */
    ADC0_REGS->ADC_REFCTRL = ADC_REFCTRL_REFSEL_INTVCC2;
    ADC0_REGS->ADC_CTRLC = ADC_CTRLC_RESSEL_12BIT;
    adc_wait_sync(ADC_SYNCBUSY_CTRLC_Msk);

    ADC0_REGS->ADC_SAMPCTRL = ADC_SAMPCTRL_SAMPLEN(5U);
    ADC0_REGS->ADC_INPUTCTRL = ADC_INPUTCTRL_MUXNEG_GND | ADC_INPUTCTRL_MUXPOS_AIN0;
    adc_wait_sync(ADC_SYNCBUSY_INPUTCTRL_Msk);

    /* Hardware scan sequence: AIN0 (VBUS), AIN1 (Current), AIN11 (Temp/NTC) */
    ADC0_REGS->ADC_SEQCTRL =
        (1UL << ADC_VOLTAGE_AIN) |
        (1UL << ADC_CURRENT_AIN) |
        (1UL << ADC_TEMP_AIN);

    ADC0_REGS->ADC_INTFLAG = 0xFFU;
}

void enableADC(void)
{
    ADC0_REGS->ADC_CTRLA |= ADC_CTRLA_ENABLE_Msk;
    adc_wait_sync(ADC_SYNCBUSY_ENABLE_Msk);
    startADCConversion();
}

void startADCConversion(void)
{
    dmacStartADC();
    ADC0_REGS->ADC_SWTRIG = ADC_SWTRIG_START_Msk;
    adc_wait_sync(ADC_SYNCBUSY_SWTRIG_Msk);
}

void ADC_DMA_Callback(void)
{
    ADC_raw_volts   = ADCDataDMA[0];
    ADC_raw_current = ADCDataDMA[1];
    ADC_raw_temp    = ADCDataDMA[2];
#ifdef USE_ADC_INPUT
    ADC_raw_input   = ADCDataDMA[3];
#endif
}

/*
 * Convert 12-bit NTC/temperature ADC count to degrees Celsius.
 * Uses simple linear approximation for default 10k NTC divider (override with target NTC table if needed).
 */
int16_t getConvertedDegrees(uint16_t adcrawtemp)
{
    /* Fallback safe room-temperature estimate when no NTC is populated on Curiosity Nano */
    if (adcrawtemp < 50U || adcrawtemp > 4045U) {
        return 25;
    }
    /* Approximate 10k/10k NTC curve centered around 25 C at mid-scale (2048) */
    int32_t deg = 25 + ((2048 - (int32_t)adcrawtemp) * 45) / 1024;
    if (deg < -40) {
        deg = -40;
    } else if (deg > 150) {
        deg = 150;
    }
    return (int16_t)deg;
}
