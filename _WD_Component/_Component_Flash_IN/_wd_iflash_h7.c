/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_iflash_h7.c
 * @brief   Internal flash port : STM32H7 (128 KB sectors, 32-byte flash words, ECC, dual bank)
 *          Moved unchanged from _wd_iflash.c (WD Library 2.2.0)
 ******************************************************************************/
#include "_wd_iflash_port.h"

#if (RTE_COMPONENT_FLASH_INTERNAL) && (WD_MCU_FAMILY_H7)

static uint32_t GetSector(uint32_t Address) {
#define ADDR_FLASH_SECTOR_0_BANK1 ((uint32_t)0x08000000)
#define ADDR_FLASH_SECTOR_1_BANK1 ((uint32_t)0x08020000)
#define ADDR_FLASH_SECTOR_2_BANK1 ((uint32_t)0x08040000)
#define ADDR_FLASH_SECTOR_3_BANK1 ((uint32_t)0x08060000)
#define ADDR_FLASH_SECTOR_4_BANK1 ((uint32_t)0x08080000)
#define ADDR_FLASH_SECTOR_5_BANK1 ((uint32_t)0x080A0000)
#define ADDR_FLASH_SECTOR_6_BANK1 ((uint32_t)0x080C0000)
#define ADDR_FLASH_SECTOR_7_BANK1 ((uint32_t)0x080E0000)
#define ADDR_FLASH_SECTOR_0_BANK2 ((uint32_t)0x08100000)
#define ADDR_FLASH_SECTOR_1_BANK2 ((uint32_t)0x08120000)
#define ADDR_FLASH_SECTOR_2_BANK2 ((uint32_t)0x08140000)
#define ADDR_FLASH_SECTOR_3_BANK2 ((uint32_t)0x08160000)
#define ADDR_FLASH_SECTOR_4_BANK2 ((uint32_t)0x08180000)
#define ADDR_FLASH_SECTOR_5_BANK2 ((uint32_t)0x081A0000)
#define ADDR_FLASH_SECTOR_6_BANK2 ((uint32_t)0x081C0000)
#define ADDR_FLASH_SECTOR_7_BANK2 ((uint32_t)0x081E0000)

    if (((Address < ADDR_FLASH_SECTOR_1_BANK1) && (Address >= ADDR_FLASH_SECTOR_0_BANK1)) ||
        ((Address < ADDR_FLASH_SECTOR_1_BANK2) && (Address >= ADDR_FLASH_SECTOR_0_BANK2))) {
        return FLASH_SECTOR_0;
    }
    if (((Address < ADDR_FLASH_SECTOR_2_BANK1) && (Address >= ADDR_FLASH_SECTOR_1_BANK1)) ||
        ((Address < ADDR_FLASH_SECTOR_2_BANK2) && (Address >= ADDR_FLASH_SECTOR_1_BANK2))) {
        return FLASH_SECTOR_1;
    }
    if (((Address < ADDR_FLASH_SECTOR_3_BANK1) && (Address >= ADDR_FLASH_SECTOR_2_BANK1)) ||
        ((Address < ADDR_FLASH_SECTOR_3_BANK2) && (Address >= ADDR_FLASH_SECTOR_2_BANK2))) {
        return FLASH_SECTOR_2;
    }
    if (((Address < ADDR_FLASH_SECTOR_4_BANK1) && (Address >= ADDR_FLASH_SECTOR_3_BANK1)) ||
        ((Address < ADDR_FLASH_SECTOR_4_BANK2) && (Address >= ADDR_FLASH_SECTOR_3_BANK2))) {
        return FLASH_SECTOR_3;
    }
    if (((Address < ADDR_FLASH_SECTOR_5_BANK1) && (Address >= ADDR_FLASH_SECTOR_4_BANK1)) ||
        ((Address < ADDR_FLASH_SECTOR_5_BANK2) && (Address >= ADDR_FLASH_SECTOR_4_BANK2))) {
        return FLASH_SECTOR_4;
    }
    if (((Address < ADDR_FLASH_SECTOR_6_BANK1) && (Address >= ADDR_FLASH_SECTOR_5_BANK1)) ||
        ((Address < ADDR_FLASH_SECTOR_6_BANK2) && (Address >= ADDR_FLASH_SECTOR_5_BANK2))) {
        return FLASH_SECTOR_5;
    }
    if (((Address < ADDR_FLASH_SECTOR_7_BANK1) && (Address >= ADDR_FLASH_SECTOR_6_BANK1)) ||
        ((Address < ADDR_FLASH_SECTOR_7_BANK2) && (Address >= ADDR_FLASH_SECTOR_6_BANK2))) {
        return FLASH_SECTOR_6;
    }
    if (((Address < ADDR_FLASH_SECTOR_0_BANK2) && (Address >= ADDR_FLASH_SECTOR_7_BANK1)) ||
        ((Address < FLASH_END) && (Address >= ADDR_FLASH_SECTOR_7_BANK2))) {
        return FLASH_SECTOR_7;
    }

    WD_LOG_ERROR();
    return FLASH_SECTOR_7;
}

static uint32_t GetBank(uint32_t Addr) {
    if (IS_FLASH_PROGRAM_ADDRESS_BANK1(Addr)) {
        return FLASH_BANK_1;
    }
    if (IS_FLASH_PROGRAM_ADDRESS_BANK2(Addr)) {
        return FLASH_BANK_2;
    }
    WD_LOG_ERROR();
    return FLASH_BANK_1;
}

/* Reading a flash word whose single-bit error was corrected sets SNECCERR of that bank, and the HAL
 * refuses to start an erase / program while an error flag of the bank is set (HAL_FLASH_GetError
 * 0x82000000 on bank 2). The data that was read is already corrected, so the flag is cleared right
 * before the operation. A double error (DBECCERR) means the data read is wrong : stays a failure.
 * (WD Library 2.0.1, request #1) */
static int32_t flash_clear_read_ecc(uint32_t addr) {
#if defined(DUAL_BANK)
    if (GetBank(addr) == FLASH_BANK_2) {
        if (__HAL_FLASH_GET_FLAG_BANK2(FLASH_FLAG_DBECCERR_BANK2)) {
            WD_LOG_ERROR("double ECC error in bank 2 (0x%08lX)", addr);
            return WD_CODE_ERROR;
        }
        __HAL_FLASH_CLEAR_FLAG_BANK2(FLASH_FLAG_SNECCERR_BANK2);
        return WD_CODE_OK;
    }
#endif
    if (__HAL_FLASH_GET_FLAG_BANK1(FLASH_FLAG_DBECCERR_BANK1)) {
        WD_LOG_ERROR("double ECC error in bank 1 (0x%08lX)", addr);
        return WD_CODE_ERROR;
    }
    __HAL_FLASH_CLEAR_FLAG_BANK1(FLASH_FLAG_SNECCERR_BANK1);
    return WD_CODE_OK;
}

bool wd_iflash_port_address_valid(uint32_t addr) {
    return (IS_FLASH_PROGRAM_ADDRESS_BANK1(addr) || IS_FLASH_PROGRAM_ADDRESS_BANK2(addr));
}

void wd_iflash_port_clear_flags(void) {
#ifdef FLASH_FLAG_ALL_BANK1
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_BANK1);
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_BANK2);
#else
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPERR | FLASH_FLAG_PROGERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_SIZERR | FLASH_FLAG_PGSERR |
                           FLASH_FLAG_MISERR | FLASH_FLAG_FASTERR | FLASH_FLAG_RDERR |
                           FLASH_FLAG_OPTVERR | FLASH_FLAG_ECCC1 | FLASH_FLAG_ECCD1);
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_OPERR | FLASH_FLAG_PROGERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_SIZERR | FLASH_FLAG_PGSERR |
                           FLASH_FLAG_MISERR | FLASH_FLAG_FASTERR | FLASH_FLAG_RDERR |
                           FLASH_FLAG_OPTVERR | FLASH_FLAG_ECCC2 | FLASH_FLAG_ECCD2);
#endif
}

void wd_iflash_port_wait_idle(void) {
    while (FLASH->SR1 & FLASH_SR_BSY) {
    }
#if defined(DUAL_BANK)
    while (FLASH->SR2 & FLASH_SR_BSY) {
    }
#endif
}

int32_t wd_iflash_port_erase(uint32_t sector_base) {
    FLASH_EraseInitTypeDef ei = {0};
    uint32_t se = 0;

    ei.TypeErase = FLASH_TYPEERASE_SECTORS;
    ei.VoltageRange = FLASH_VOLTAGE_RANGE_3;
    ei.Banks = GetBank(sector_base);
    ei.Sector = GetSector(sector_base);
    ei.NbSectors = RTE_BLOCK_DEVICE_I_FLASH_ERASE_SECTOR_SIZE / FLASH_SECTOR_SIZE;
    if (flash_clear_read_ecc(sector_base) != WD_CODE_OK) {
        return WD_CODE_ERROR;
    }
    if (HAL_FLASHEx_Erase(&ei, &se) != HAL_OK) {
        return WD_CODE_ERROR;
    }
    return WD_CODE_OK;
}

int32_t wd_iflash_port_program(uint32_t addr, const uint8_t *src) {
    /* instruction fetch / other reads of the same bank may set SNECCERR again */
    if (flash_clear_read_ecc(addr) != WD_CODE_OK) {
        return WD_CODE_ERROR;
    }
    if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD, addr, (uint32_t)(uintptr_t)src) != HAL_OK) {
        return WD_CODE_ERROR;
    }
    return WD_CODE_OK;
}

#endif /* RTE_COMPONENT_FLASH_INTERNAL && WD_MCU_FAMILY_H7 */
