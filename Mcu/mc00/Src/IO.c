/*
 * IO.c - Single-wire DShot300/600 RX/TX & Servo PWM for PIC32CM1216MC00032
 *
 * RX Path: PA22 -> EIC/EXTINT[6] (SENSE_BOTH) -> EVSYS CH0 -> TCC2 MC0 Capture -> DMAC CH0 -> dma_buffer[]
 * TX Path: PA22 -> SERCOM3/PAD[0] (SPI MOSI, idle-high) <- DMAC CH3 <- 4-byte BiDir GCR frame
 */

#include "IO.h"
#include "common.h"

char ic_timer_prescaler = (CPU_FREQUENCY_MHZ / 5); /* 9 -> auto-detect 4.8 MHz via GCLK4 */
uint32_t dma_buffer[64] = { 0 };
char out_put = 0;
uint8_t buffer_padding = 0;

extern volatile uint32_t gcrnumber;
extern char dshot_telemetry;

/* 1 turnaround idle-high byte (0xFF) + 3 bytes holding 21-bit inverted GCR frame + 3 idle-high stop bits */
static uint8_t dshot_tx_buf[4];
static uint8_t current_ic_gclk = 4U;

static void setInputCaptureClock(uint8_t gclk_gen, uint32_t tcc_prescaler)
{
    TCC2_REGS->TCC_CTRLA &= ~TCC_CTRLA_ENABLE_Msk;
    tcc_wait_sync(TCC2_REGS, TCC_SYNCBUSY_ENABLE_Msk);

    if (current_ic_gclk != gclk_gen) {
        GCLK_REGS->GCLK_PCHCTRL[TCC2_GCLK_ID] = 0U;
        while ((GCLK_REGS->GCLK_PCHCTRL[TCC2_GCLK_ID] & GCLK_PCHCTRL_CHEN_Msk) != 0U) {
        }
        GCLK_REGS->GCLK_PCHCTRL[TCC2_GCLK_ID] = GCLK_PCHCTRL_GEN(gclk_gen) | GCLK_PCHCTRL_CHEN_Msk;
        while ((GCLK_REGS->GCLK_PCHCTRL[TCC2_GCLK_ID] & GCLK_PCHCTRL_CHEN_Msk) == 0U) {
        }
        current_ic_gclk = gclk_gen;
    }

    uint32_t ctrla = TCC2_REGS->TCC_CTRLA & ~TCC_CTRLA_PRESCALER_Msk;
    ctrla |= tcc_prescaler;
    TCC2_REGS->TCC_CTRLA = ctrla | TCC_CTRLA_ENABLE_Msk;
    tcc_wait_sync(TCC2_REGS, TCC_SYNCBUSY_ENABLE_Msk);
}

void changeToInput(void)
{
    uint8_t pull_up = dshot_telemetry ? 1U : 0U;
    port_set_pin_mux(INPUT_PIN, INPUT_PIN_EIC_MUX, 1U, pull_up);
}

void changeToOutput(void)
{
    /* Switch PA22 to SERCOM3/PAD[0] (SPI MOSI, MUX C) with pull-up for BiDir idle-high */
    port_set_pin_mux(INPUT_PIN, INPUT_PIN_SPI_MUX, 1U, 1U);
}

void receiveDshotDma(void)
{
    out_put = 0;

    /* Disable SERCOM3 TXC IRQ and stop any active RX DMA before re-arming */
    SERCOM3_REGS->SPIM.SERCOM_INTENCLR = SERCOM_SPIM_INTENCLR_TXC_Msk;
    dmacStopDshotRX();

    /* Select exact TCC2 capture clock matching AM32's ic_timer_prescaler convention */
    if (ic_timer_prescaler == 0) {
        /* DShot600: 48.0 MHz (GCLK0 / 1) -> 80 ticks/bit */
        setInputCaptureClock(0U, TCC_CTRLA_PRESCALER_DIV1);
    } else if (ic_timer_prescaler == 1) {
        /* DShot300: 24.0 MHz (GCLK0 / 2) -> 80 ticks/bit */
        setInputCaptureClock(0U, TCC_CTRLA_PRESCALER_DIV2);
    } else if (ic_timer_prescaler >= (CPU_FREQUENCY_MHZ - 1)) {
        /* Servo PWM: 1.000 MHz (GCLK3 / 1) -> exact 1.0 us/tick */
        setInputCaptureClock(3U, TCC_CTRLA_PRESCALER_DIV1);
    } else {
        /* Auto-detect: 4.800 MHz (GCLK4 / 1) -> exact 48 MHz / 10 */
        setInputCaptureClock(4U, TCC_CTRLA_PRESCALER_DIV1);
    }

    changeToInput();
    resetInputCaptureTimer();

    /* Flush any stale capture value in TCC2 CC[0] */
    (void)TCC2_REGS->TCC_CC[0];
    TCC2_REGS->TCC_INTFLAG = TCC_INTFLAG_MC0_Msk | TCC_INTFLAG_OVF_Msk;

    /* Arm DMAC CH0 for `buffersize` edge captures into dma_buffer[] */
    dmacStartDshotRX((uint16_t)buffersize);
}

/*
 * Transmit 21-bit inverted BiDir DShot GCR telemetry frame via SERCOM3 SPI + DMAC CH3.
 *   - Frame bitrate = 5/4 * DShot bitrate:
 *       DShot600 -> 750 kbps -> BAUD = 48M / (2 * 750k) - 1 = 31
 *       DShot300 -> 375 kbps -> BAUD = 48M / (2 * 375k) - 1 = 63
 *   - dshot.c already computed 20-bit GCR value in `gcrnumber`.
 *     Here we RLL-encode 20 bits -> 21 inverted bits (start bit = 0, toggle on 1),
 *     preceded by 1 turnaround byte (0xFF = idle-high) and padded with 3 idle-high stop bits.
 */
void sendDshotDma(void)
{
    out_put = 1;
    dmacStopDshotRX();

    /* Build 21-bit inverted RLL telemetry frame (idle-high = 1, start transition = 0) */
    uint32_t gcr20 = gcrnumber & 0xFFFFFUL;
    uint8_t cur_level = 0U; /* Start bit transitions from idle-high (1) to low (0) */
    uint32_t frame24 = 0U;  /* Bits [23:3] = 21-bit frame, bits [2:0] = 0b111 idle-high stop */

    /* Bit 23 = start bit (0) */
    for (int i = 19; i >= 0; i--) {
        if ((gcr20 & (1UL << i)) != 0U) {
            cur_level ^= 1U;
        }
        frame24 |= ((uint32_t)cur_level << (uint32_t)(i + 3));
    }
    frame24 |= 0x07UL; /* Trailing idle-high bits */

    dshot_tx_buf[0] = 0xFFU; /* Turnaround idle-high delay (10.7 us @ DShot600 / 21.3 us @ DShot300) */
    dshot_tx_buf[1] = (uint8_t)((frame24 >> 16) & 0xFFU);
    dshot_tx_buf[2] = (uint8_t)((frame24 >> 8)  & 0xFFU);
    dshot_tx_buf[3] = (uint8_t)(frame24 & 0xFFU);

    /* Update SERCOM3 SPI baud rate for DShot300 vs DShot600 */
    uint8_t target_baud = (ic_timer_prescaler != 0) ? 63U : 31U;
    if (SERCOM3_REGS->SPIM.SERCOM_BAUD != target_baud) {
        SERCOM3_REGS->SPIM.SERCOM_CTRLA &= ~SERCOM_SPIM_CTRLA_ENABLE_Msk;
        while ((SERCOM3_REGS->SPIM.SERCOM_SYNCBUSY & SERCOM_SPIM_SYNCBUSY_ENABLE_Msk) != 0U) {
        }
        SERCOM3_REGS->SPIM.SERCOM_BAUD = target_baud;
        SERCOM3_REGS->SPIM.SERCOM_CTRLA |= SERCOM_SPIM_CTRLA_ENABLE_Msk;
        while ((SERCOM3_REGS->SPIM.SERCOM_SYNCBUSY & SERCOM_SPIM_SYNCBUSY_ENABLE_Msk) != 0U) {
        }
    }

    changeToOutput();

    SERCOM3_REGS->SPIM.SERCOM_INTFLAG = SERCOM_SPIM_INTFLAG_TXC_Msk;
    dmacStartDshotTX(dshot_tx_buf, 4U);
    SERCOM3_REGS->SPIM.SERCOM_INTENSET = SERCOM_SPIM_INTENSET_TXC_Msk;
}

void doDshotCorrection(void)
{
    /*
     * TCC2 captures free-running 16-bit timestamps directly into dma_buffer[0..31],
     * matching AM32's native edge-timestamp convention—no post-processing needed.
     */
}

uint8_t getInputPinState(void)
{
    return (uint8_t)((PORT_REGS->GROUP[0].PORT_IN & (1UL << INPUT_PIN)) != 0U ? 1U : 0U);
}

void setInputPullDown(void)
{
    PORT_REGS->GROUP[0].PORT_OUTCLR = (1UL << INPUT_PIN);
    PORT_REGS->GROUP[0].PORT_PINCFG[INPUT_PIN] |= (uint8_t)PORT_PINCFG_PULLEN_Msk;
}

void setInputPullUp(void)
{
    PORT_REGS->GROUP[0].PORT_OUTSET = (1UL << INPUT_PIN);
    PORT_REGS->GROUP[0].PORT_PINCFG[INPUT_PIN] |= (uint8_t)PORT_PINCFG_PULLEN_Msk;
}

void setInputPullNone(void)
{
    PORT_REGS->GROUP[0].PORT_PINCFG[INPUT_PIN] &= (uint8_t)(~PORT_PINCFG_PULLEN_Msk);
}
