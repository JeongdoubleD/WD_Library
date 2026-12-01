/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_iflash_l4.c
 * @brief   Internal flash port : STM32L4 / L4+ (2 KB or 4 KB pages, 64-bit double words, dual bank)
 *          WD Library 2.2.0
 *
 *  - erase unit = page (FLASH_PAGE_SIZE). The driver sector (RTE_BLOCK_DEVICE_I_FLASH_ERASE_SECTOR_SIZE,
 *    default one page) may span several pages of the same bank.
 *  - program unit = double word (8 bytes), the double word must be erased.
 *  - ECC : a corrected single error (ECCC) does not block erase / program on L4, a double error (ECCD)
 *    raises the NMI. Nothing to prepare before an operation.
 *  - bank swap (SYSCFG_MEMRMP.FB_MODE) is taken into account for the bank of an address.
 ******************************************************************************/
#include "_wd_iflash_port.h"

#if (RTE_COMPONENT_FLASH_INTERNAL) && (WD_MCU_FAMILY_L4)

_Static_assert((RTE_BLOCK_DEVICE_I_FLASH_ERASE_SECTOR_SIZE % FLASH_PAGE_SIZE) == 0U,
               "L4 : the driver sector must be a whole number of pages");

static uint32_t l4_bank(uint32_t addr) {
#if defined(FLASH_OPTR_DUALBANK) || defined(FLASH_OPTR_DBANK) || defined(SYSCFG_MEMRMP_FB_MODE)
    const bool first_half = (addr < (FLASH_BASE + FLASH_BANK_SIZE));

    if (READ_BIT(SYSCFG->MEMRMP, SYSCFG_MEMRMP_FB_MODE) == 0U) {
        return first_half ? FLASH_BANK_1 : FLASH_BANK_2;
    }
    return first_half ? FLASH_BANK_2 : FLASH_BANK_1; /* banks swapped */
#else
    UNUSED(addr);
    return FLASH_BANK_1;
#endif
}

static uint32_t l4_page(uint32_t addr) {
    uint32_t offset = addr - FLASH_BASE;

    if (offset >= FLASH_BANK_SIZE) {
        offset -= FLASH_BANK_SIZE;
    }
    return offset / FLASH_PAGE_SIZE;
}

bool wd_iflash_port_address_valid(uint32_t addr) {
    return (IS_FLASH_MAIN_MEM_ADDRESS(addr)) ? true : false;
}

void wd_iflash_port_clear_flags(void) {
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ECCC);
}

void wd_iflash_port_wait_idle(void) {
    while (__HAL_FLASH_GET_FLAG(FLASH_FLAG_BSY)) {
    }
}

int32_t wd_iflash_port_erase(uint32_t sector_base) {
    FLASH_EraseInitTypeDef ei = {0};
    uint32_t page_error = 0;

    ei.TypeErase = FLASH_TYPEERASE_PAGES;
    ei.Banks = l4_bank(sector_base);
    ei.Page = l4_page(sector_base);
    ei.NbPages = RTE_BLOCK_DEVICE_I_FLASH_ERASE_SECTOR_SIZE / FLASH_PAGE_SIZE;
    if (HAL_FLASHEx_Erase(&ei, &page_error) != HAL_OK) {
        WD_LOG_ERROR("erase 0x%08lX failed (page %lu, error 0x%08lX)", sector_base, page_error,
                     HAL_FLASH_GetError());
        return WD_CODE_ERROR;
    }
    return WD_CODE_OK;
}

int32_t wd_iflash_port_program(uint32_t addr, const uint8_t *src) {
    uint64_t double_word;

    memcpy(&double_word, src, sizeof(double_word));
    if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr, double_word) != HAL_OK) {
        return WD_CODE_ERROR;
    }
    return WD_CODE_OK;
}

#endif /* RTE_COMPONENT_FLASH_INTERNAL && WD_MCU_FAMILY_L4 */
