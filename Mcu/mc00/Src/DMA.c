/*
 * DMA.c - DMAC controller & descriptor tables for PIC32CM1216MC00032
 *
 * Channel Allocation:
 *   CH0: DShot / Servo RX  (TCC2_DMAC_ID_MC0   -> dma_buffer[64], 32-bit beats)
 *   CH1: ADC0 Telemetry    (ADC0_DMAC_ID_RESRDY -> ADCDataDMA[],   16-bit beats)
 *   CH2: KISS UART TX      (SERCOM1_DMAC_ID_TX  <- aTxBuffer[],    8-bit beats)
 *   CH3: BiDir DShot TX    (SERCOM3_DMAC_ID_TX  <- dshotTxBuf[],   8-bit beats)
 */

#include "DMA.h"
#include "common.h"

extern uint16_t ADCDataDMA[ADCDataDMA_size];
extern uint8_t aTxBuffer[10];

/* DMAC requires 128-bit (16-byte) aligned descriptor and write-back sections in SRAM */
static dmac_descriptor_registers_t dmac_desc[4] __attribute__((aligned(16)));
static dmac_descriptor_registers_t dmac_wrb[4]  __attribute__((aligned(16)));

static inline void dmac_select_channel(uint8_t ch)
{
    DMAC_REGS->DMAC_CHID = ch;
}

void initDMAC(void)
{
    DMAC_REGS->DMAC_CTRL = 0U;
    DMAC_REGS->DMAC_CTRL = DMAC_CTRL_SWRST_Msk;
    while ((DMAC_REGS->DMAC_CTRL & DMAC_CTRL_SWRST_Msk) != 0U) {
    }

    memset(dmac_desc, 0, sizeof(dmac_desc));
    memset(dmac_wrb, 0, sizeof(dmac_wrb));

    DMAC_REGS->DMAC_BASEADDR = (uint32_t)&dmac_desc[0];
    DMAC_REGS->DMAC_WRBADDR  = (uint32_t)&dmac_wrb[0];

    /* Enable all 4 priority levels + DMAC controller */
    DMAC_REGS->DMAC_CTRL =
        DMAC_CTRL_LVLEN0_Msk |
        DMAC_CTRL_LVLEN1_Msk |
        DMAC_CTRL_LVLEN2_Msk |
        DMAC_CTRL_LVLEN3_Msk |
        DMAC_CTRL_DMAENABLE_Msk;
}

void initDMA_DshotRX(void)
{
    dmac_select_channel(DMA_CH_DSHOT_RX);
    DMAC_REGS->DMAC_CHCTRLA = DMAC_CHCTRLA_SWRST_Msk;
    while ((DMAC_REGS->DMAC_CHCTRLA & DMAC_CHCTRLA_SWRST_Msk) != 0U) {
    }

    DMAC_REGS->DMAC_CHCTRLB =
        DMAC_CHCTRLB_LVL_LVL3 |
        DMAC_CHCTRLB_TRIGSRC(TCC2_DMAC_ID_MC0) |
        DMAC_CHCTRLB_TRIGACT_BEAT;

    DMAC_REGS->DMAC_CHINTENSET = DMAC_CHINTENSET_TCMPL_Msk;
}

void dmacStopDshotRX(void)
{
    dmac_select_channel(DMA_CH_DSHOT_RX);
    DMAC_REGS->DMAC_CHCTRLA = 0U;
    DMAC_REGS->DMAC_CHINTFLAG = DMAC_CHINTFLAG_TCMPL_Msk | DMAC_CHINTFLAG_TERR_Msk;
}

void dmacStartDshotRX(uint16_t count)
{
    dmac_select_channel(DMA_CH_DSHOT_RX);
    DMAC_REGS->DMAC_CHCTRLA = 0U;
    DMAC_REGS->DMAC_CHINTFLAG = DMAC_CHINTFLAG_TCMPL_Msk | DMAC_CHINTFLAG_TERR_Msk;

    /* Copy 32-bit TCC2->CC[0] capture value into dma_buffer[0..count-1] */
    dmac_desc[DMA_CH_DSHOT_RX].DMAC_BTCTRL =
        DMAC_BTCTRL_VALID_Msk |
        DMAC_BTCTRL_BEATSIZE_WORD |
        DMAC_BTCTRL_DSTINC_Msk |
        DMAC_BTCTRL_BLOCKACT_INT;
    dmac_desc[DMA_CH_DSHOT_RX].DMAC_BTCNT    = count;
    dmac_desc[DMA_CH_DSHOT_RX].DMAC_SRCADDR  = (uint32_t)&TCC2_REGS->TCC_CC[0];
    /* SAM/PIC32CM DMAC requires DSTADDR to point to the END of the destination buffer when DSTINC=1 */
    dmac_desc[DMA_CH_DSHOT_RX].DMAC_DSTADDR  = (uint32_t)(&dma_buffer[count]);
    dmac_desc[DMA_CH_DSHOT_RX].DMAC_DESCADDR = 0U;

    DMAC_REGS->DMAC_CHCTRLA = DMAC_CHCTRLA_ENABLE_Msk;
}

void initDMA_ADC(void)
{
    dmac_select_channel(DMA_CH_ADC);
    DMAC_REGS->DMAC_CHCTRLA = DMAC_CHCTRLA_SWRST_Msk;
    while ((DMAC_REGS->DMAC_CHCTRLA & DMAC_CHCTRLA_SWRST_Msk) != 0U) {
    }

    DMAC_REGS->DMAC_CHCTRLB =
        DMAC_CHCTRLB_LVL_LVL1 |
        DMAC_CHCTRLB_TRIGSRC(ADC0_DMAC_ID_RESRDY) |
        DMAC_CHCTRLB_TRIGACT_BEAT;

    DMAC_REGS->DMAC_CHINTENSET = DMAC_CHINTENSET_TCMPL_Msk;
}

void dmacStartADC(void)
{
    dmac_select_channel(DMA_CH_ADC);
    DMAC_REGS->DMAC_CHCTRLA = 0U;
    DMAC_REGS->DMAC_CHINTFLAG = DMAC_CHINTFLAG_TCMPL_Msk | DMAC_CHINTFLAG_TERR_Msk;

    dmac_desc[DMA_CH_ADC].DMAC_BTCTRL =
        DMAC_BTCTRL_VALID_Msk |
        DMAC_BTCTRL_BEATSIZE_HWORD |
        DMAC_BTCTRL_DSTINC_Msk |
        DMAC_BTCTRL_BLOCKACT_INT;
    dmac_desc[DMA_CH_ADC].DMAC_BTCNT    = ADCDataDMA_size;
    dmac_desc[DMA_CH_ADC].DMAC_SRCADDR  = (uint32_t)&ADC0_REGS->ADC_RESULT;
    dmac_desc[DMA_CH_ADC].DMAC_DSTADDR  = (uint32_t)(&ADCDataDMA[ADCDataDMA_size]);
    dmac_desc[DMA_CH_ADC].DMAC_DESCADDR = 0U;

    DMAC_REGS->DMAC_CHCTRLA = DMAC_CHCTRLA_ENABLE_Msk;
}

void initDMA_UART(void)
{
    dmac_select_channel(DMA_CH_UART);
    DMAC_REGS->DMAC_CHCTRLA = DMAC_CHCTRLA_SWRST_Msk;
    while ((DMAC_REGS->DMAC_CHCTRLA & DMAC_CHCTRLA_SWRST_Msk) != 0U) {
    }

    DMAC_REGS->DMAC_CHCTRLB =
        DMAC_CHCTRLB_LVL_LVL0 |
        DMAC_CHCTRLB_TRIGSRC(SERCOM1_DMAC_ID_TX) |
        DMAC_CHCTRLB_TRIGACT_BEAT;

    DMAC_REGS->DMAC_CHINTENSET = DMAC_CHINTENSET_TCMPL_Msk;
}

void dmacStartUART(uint16_t bytes)
{
    dmac_select_channel(DMA_CH_UART);
    DMAC_REGS->DMAC_CHCTRLA = 0U;
    DMAC_REGS->DMAC_CHINTFLAG = DMAC_CHINTFLAG_TCMPL_Msk | DMAC_CHINTFLAG_TERR_Msk;

    dmac_desc[DMA_CH_UART].DMAC_BTCTRL =
        DMAC_BTCTRL_VALID_Msk |
        DMAC_BTCTRL_BEATSIZE_BYTE |
        DMAC_BTCTRL_SRCINC_Msk |
        DMAC_BTCTRL_BLOCKACT_INT;
    dmac_desc[DMA_CH_UART].DMAC_BTCNT    = bytes;
    dmac_desc[DMA_CH_UART].DMAC_SRCADDR  = (uint32_t)(&aTxBuffer[bytes]);
    dmac_desc[DMA_CH_UART].DMAC_DSTADDR  = (uint32_t)&SERCOM1_REGS->USART_INT.SERCOM_DATA;
    dmac_desc[DMA_CH_UART].DMAC_DESCADDR = 0U;

    DMAC_REGS->DMAC_CHCTRLA = DMAC_CHCTRLA_ENABLE_Msk;
}

void initDMA_DshotTX(void)
{
    dmac_select_channel(DMA_CH_DSHOT_TX);
    DMAC_REGS->DMAC_CHCTRLA = DMAC_CHCTRLA_SWRST_Msk;
    while ((DMAC_REGS->DMAC_CHCTRLA & DMAC_CHCTRLA_SWRST_Msk) != 0U) {
    }

    DMAC_REGS->DMAC_CHCTRLB =
        DMAC_CHCTRLB_LVL_LVL2 |
        DMAC_CHCTRLB_TRIGSRC(SERCOM3_DMAC_ID_TX) |
        DMAC_CHCTRLB_TRIGACT_BEAT;

    DMAC_REGS->DMAC_CHINTENSET = DMAC_CHINTENSET_TCMPL_Msk;
}

void dmacStartDshotTX(const uint8_t *buf, uint16_t count)
{
    dmac_select_channel(DMA_CH_DSHOT_TX);
    DMAC_REGS->DMAC_CHCTRLA = 0U;
    DMAC_REGS->DMAC_CHINTFLAG = DMAC_CHINTFLAG_TCMPL_Msk | DMAC_CHINTFLAG_TERR_Msk;

    dmac_desc[DMA_CH_DSHOT_TX].DMAC_BTCTRL =
        DMAC_BTCTRL_VALID_Msk |
        DMAC_BTCTRL_BEATSIZE_BYTE |
        DMAC_BTCTRL_SRCINC_Msk |
        DMAC_BTCTRL_BLOCKACT_INT;
    dmac_desc[DMA_CH_DSHOT_TX].DMAC_BTCNT    = count;
    dmac_desc[DMA_CH_DSHOT_TX].DMAC_SRCADDR  = (uint32_t)(buf + count);
    dmac_desc[DMA_CH_DSHOT_TX].DMAC_DSTADDR  = (uint32_t)&SERCOM3_REGS->SPIM.SERCOM_DATA;
    dmac_desc[DMA_CH_DSHOT_TX].DMAC_DESCADDR = 0U;

    DMAC_REGS->DMAC_CHCTRLA = DMAC_CHCTRLA_ENABLE_Msk;
}
