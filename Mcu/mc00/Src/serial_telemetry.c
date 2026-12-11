/*
 * serial_telemetry.c - 115200 baud KISS ESC telemetry via SERCOM1 USART + DMAC CH2
 *
 * TX Pin: PA00 = SERCOM1/PAD[0] (MUX D, TXPO = 0)
 */

#include "serial_telemetry.h"

static inline void sercom1_wait_sync(uint32_t mask)
{
    while ((SERCOM1_REGS->USART_INT.SERCOM_SYNCBUSY & mask) != 0U) {
    }
}

void telem_UART_Init(void)
{
    port_set_pin_mux(SERIAL_TELEMETRY_TX_PIN, SERIAL_TELEMETRY_TX_MUX, 1U, 1U);

    SERCOM1_REGS->USART_INT.SERCOM_CTRLA = SERCOM_USART_INT_CTRLA_SWRST_Msk;
    sercom1_wait_sync(SERCOM_USART_INT_SYNCBUSY_SWRST_Msk);

    /* Internal clock, LSB first, 16x arithmetic oversampling, TX on PAD0 (TXPO=0) */
    SERCOM1_REGS->USART_INT.SERCOM_CTRLA =
        SERCOM_USART_INT_CTRLA_MODE_USART_INT_CLK |
        SERCOM_USART_INT_CTRLA_DORD_LSB |
        SERCOM_USART_INT_CTRLA_CMODE_ASYNC |
        SERCOM_USART_INT_CTRLA_TXPO(0U) |
        SERCOM_USART_INT_CTRLA_RXPO(1U) |
        SERCOM_USART_INT_CTRLA_SAMPR_16X_ARITHMETIC;

    /*
     * Arithmetic baud formula:
     *   BAUD = 65536 * (1 - 16 * f_baud / f_ref)
     *   f_ref = 48,000,000 Hz, f_baud = 115,200 Hz => BAUD = 63019 (0.002% error)
     */
    SERCOM1_REGS->USART_INT.SERCOM_BAUD = 63019U;

    SERCOM1_REGS->USART_INT.SERCOM_CTRLB =
        SERCOM_USART_INT_CTRLB_CHSIZE_8_BIT |
        SERCOM_USART_INT_CTRLB_SBMODE_1_BIT;
    sercom1_wait_sync(SERCOM_USART_INT_SYNCBUSY_CTRLB_Msk);
}

void enable_telem_UART(void)
{
    SERCOM1_REGS->USART_INT.SERCOM_CTRLB |= SERCOM_USART_INT_CTRLB_TXEN_Msk;
    sercom1_wait_sync(SERCOM_USART_INT_SYNCBUSY_CTRLB_Msk);

    SERCOM1_REGS->USART_INT.SERCOM_CTRLA |= SERCOM_USART_INT_CTRLA_ENABLE_Msk;
    sercom1_wait_sync(SERCOM_USART_INT_SYNCBUSY_ENABLE_Msk);
}

void send_telem_DMA(uint8_t bytes)
{
    dmacStartUART((uint16_t)bytes);
}
