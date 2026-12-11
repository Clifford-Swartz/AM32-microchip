/*
 * eeprom.c - Flash/EEPROM persistence for PIC32CM1216MC00032
 *
 * Supports both Main Flash (0x00000000..0x0001FFFF, CMD_ER/CMD_WP) and
 * dedicated Data Flash / RWWEE (0x00400000..0x00400FFF, CMD_DFER/CMD_DFWP).
 * Both regions have 64-byte pages and 256-byte erase rows.
 */

#include "eeprom.h"
#include "main.h"
#include <string.h>

#define NVM_PAGE_SIZE  64U
#define NVM_ROW_SIZE   256U

static inline void nvm_wait_ready(void)
{
    while ((NVMCTRL_REGS->NVMCTRL_INTFLAG & NVMCTRL_INTFLAG_READY_Msk) == 0U) {
    }
}

static void nvm_exec_cmd(uint16_t cmd, uint32_t byte_addr)
{
    nvm_wait_ready();
    NVMCTRL_REGS->NVMCTRL_STATUS =
        NVMCTRL_STATUS_PROGE_Msk | NVMCTRL_STATUS_LOCKE_Msk | NVMCTRL_STATUS_NVME_Msk;
    NVMCTRL_REGS->NVMCTRL_ADDR = byte_addr >> 1;
    NVMCTRL_REGS->NVMCTRL_CTRLA = (uint16_t)(NVMCTRL_CTRLA_CMDEX_KEY | cmd);
    nvm_wait_ready();
}

void save_flash_nolib(uint8_t *data, int length, uint32_t add)
{
    if (length <= 0) {
        return;
    }

    uint16_t cmd_er, cmd_wp;
    if (add >= DATAFLASH_ADDR && (add + (uint32_t)length) <= (DATAFLASH_ADDR + DATAFLASH_SIZE)) {
        cmd_er = NVMCTRL_CTRLA_CMD_DFER;
        cmd_wp = NVMCTRL_CTRLA_CMD_DFWP;
    } else if (add >= APPLICATION_ADDRESS && (add + (uint32_t)length) <= FLASH_SIZE) {
        cmd_er = NVMCTRL_CTRLA_CMD_ER;
        cmd_wp = NVMCTRL_CTRLA_CMD_WP;
    } else {
        return;
    }

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    NVMCTRL_REGS->NVMCTRL_CTRLB |= NVMCTRL_CTRLB_MANW_Msk;

    /* 1. Erase required 256-byte rows */
    uint32_t start_row = add & ~(NVM_ROW_SIZE - 1U);
    uint32_t end_addr  = add + (uint32_t)length;
    for (uint32_t row = start_row; row < end_addr; row += NVM_ROW_SIZE) {
        nvm_exec_cmd(cmd_er, row);
    }

    /* 2. Program 64-byte pages */
    uint32_t offset = 0U;
    while (offset < (uint32_t)length) {
        uint32_t page_addr = (add + offset) & ~(NVM_PAGE_SIZE - 1U);
        uint32_t page_buf[NVM_PAGE_SIZE / 4U];
        memset(page_buf, 0xFF, sizeof(page_buf));

        uint32_t chunk = (uint32_t)length - offset;
        if (chunk > NVM_PAGE_SIZE) {
            chunk = NVM_PAGE_SIZE;
        }
        memcpy(page_buf, data + offset, chunk);

        nvm_exec_cmd(NVMCTRL_CTRLA_CMD_PBC, page_addr);

        volatile uint32_t *dst = (volatile uint32_t *)page_addr;
        for (uint32_t i = 0U; i < (NVM_PAGE_SIZE / 4U); i++) {
            dst[i] = page_buf[i];
        }

        nvm_exec_cmd(cmd_wp, page_addr);
        offset += chunk;
    }

    if (primask == 0U) {
        __enable_irq();
    }
}

void read_flash_bin(uint8_t *data, uint32_t add, int out_buff_len)
{
    if (out_buff_len <= 0) {
        return;
    }
    memcpy(data, (const void *)add, (size_t)out_buff_len);
}
