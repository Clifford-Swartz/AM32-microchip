/*
 * mc00_it.c - Interrupt handlers for PIC32CM1216MC00032 AM32 HAL
 */

#include "mc00_it.h"
#include "common.h"

extern void transfercomplete(void);
extern void PeriodElapsedCallback(void);
extern void interruptRoutine(void);
extern void tenKhzRoutine(void);

extern volatile char input_ready;

/*
 * Analog Comparator 0 ISR - BEMF zero-crossing detection
 */
void AC_Handler(void)
{
    if ((AC_REGS->AC_INTFLAG & AC_INTFLAG_COMP0_Msk) != 0U) {
        AC_REGS->AC_INTFLAG = AC_INTFLAG_COMP0_Msk;
        if (INTERVAL_TIMER_COUNT > (average_interval >> 1)) {
            interruptRoutine();
        }
    }
}

/*
 * TC0 ISR - Commutation Timer (COM_TIMER)
 */
void TC0_Handler(void)
{
    if ((TC0_REGS->COUNT16.TC_INTFLAG & TC_INTFLAG_MC0_Msk) != 0U) {
        TC0_REGS->COUNT16.TC_INTFLAG = TC_INTFLAG_MC0_Msk;
        PeriodElapsedCallback();
    }
}

/*
 * TC3 ISR - 10 kHz periodic control loop (TEN_KHZ_TIMER)
 */
void TC3_Handler(void)
{
    if ((TC3_REGS->COUNT16.TC_INTFLAG & TC_INTFLAG_MC0_Msk) != 0U) {
        TC3_REGS->COUNT16.TC_INTFLAG = TC_INTFLAG_MC0_Msk;
        tenKhzRoutine();
    }
}

/*
 * DMAC ISR - Dispatches completed transfers for CH0 (DShot RX), CH1 (ADC), CH2 (UART), CH3 (DShot TX)
 */
void DMAC_Handler(void)
{
    uint32_t status = DMAC_REGS->DMAC_INTSTATUS;
    uint8_t saved_chid = DMAC_REGS->DMAC_CHID;

    if ((status & (1UL << DMA_CH_DSHOT_RX)) != 0U) {
        DMAC_REGS->DMAC_CHID = DMA_CH_DSHOT_RX;
        uint8_t flags = DMAC_REGS->DMAC_CHINTFLAG;
        DMAC_REGS->DMAC_CHINTFLAG = flags;
        DMAC_REGS->DMAC_CHCTRLA = 0U;

        if ((flags & DMAC_CHINTFLAG_TCMPL_Msk) != 0U) {
            doDshotCorrection();
            transfercomplete();
            input_ready = 1;
        }
    }

    if ((status & (1UL << DMA_CH_ADC)) != 0U) {
        DMAC_REGS->DMAC_CHID = DMA_CH_ADC;
        DMAC_REGS->DMAC_CHINTFLAG = DMAC_REGS->DMAC_CHINTFLAG;
        ADC_DMA_Callback();
    }

    if ((status & (1UL << DMA_CH_UART)) != 0U) {
        DMAC_REGS->DMAC_CHID = DMA_CH_UART;
        DMAC_REGS->DMAC_CHINTFLAG = DMAC_REGS->DMAC_CHINTFLAG;
    }

    if ((status & (1UL << DMA_CH_DSHOT_TX)) != 0U) {
        DMAC_REGS->DMAC_CHID = DMA_CH_DSHOT_TX;
        DMAC_REGS->DMAC_CHINTFLAG = DMAC_REGS->DMAC_CHINTFLAG;
    }

    DMAC_REGS->DMAC_CHID = saved_chid;
}

/*
 * SERCOM3 ISR - BiDir DShot GCR telemetry TX complete -> switch pin immediately back to RX
 */
void SERCOM3_Handler(void)
{
    if ((SERCOM3_REGS->SPIM.SERCOM_INTFLAG & SERCOM_SPIM_INTFLAG_TXC_Msk) != 0U) {
        SERCOM3_REGS->SPIM.SERCOM_INTFLAG = SERCOM_SPIM_INTFLAG_TXC_Msk;
        SERCOM3_REGS->SPIM.SERCOM_INTENCLR = SERCOM_SPIM_INTENCLR_TXC_Msk;
        transfercomplete();
        input_ready = 1;
    }
}
