/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_nor.h
 *
 *  Created on: Jan 15, 2025
 *      Author: doubled
 */

#ifndef WD_COMPONENT_WD_NOR_H
#define WD_COMPONENT_WD_NOR_H

#include "wd_core.h"
#include "_wd_blockdev.h"

/* board HAL mapping : default CubeMX names, override in wd_board.h */
#ifndef RTE_COMPONENT_NVM_NOR_FLASH_DRIVER_HANDLE
#define RTE_COMPONENT_NVM_NOR_FLASH_DRIVER_HANDLE (&hqspi)
#endif
/* QSPI IO2 (WP#) pin : driven high while the status register is written (board, 2.2.0).
 * Default : CubeMX user label QSPI_FLASH_DQ2 and the alternate function of the reference board. */
#ifndef RTE_COMPONENT_NVM_NOR_FLASH_DQ2_GPIO_PORT
#define RTE_COMPONENT_NVM_NOR_FLASH_DQ2_GPIO_PORT QSPI_FLASH_DQ2_GPIO_Port
#endif
#ifndef RTE_COMPONENT_NVM_NOR_FLASH_DQ2_PIN
#define RTE_COMPONENT_NVM_NOR_FLASH_DQ2_PIN QSPI_FLASH_DQ2_Pin
#endif
#ifndef RTE_COMPONENT_NVM_NOR_FLASH_DQ2_AF
#define RTE_COMPONENT_NVM_NOR_FLASH_DQ2_AF GPIO_AF9_QUADSPI
#endif

#if 1 // 토글


/***************************************************************************************************************************************************************
 **********  NVM NOR Flash
 **************************************************************************************************************************************************************/
/*--------------- chip table (3.0.0) : RTE_COMPONENT_NVM_NOR_FLASH_CHIP in wd_config.h ---------------
 * Every value that differs between QSPI NOR chips. The JEDEC id read at power on must match.
 * Status : register 1 = RDSR (05h), register 2 = WD_NOR_CMD_RDREG2; both written together with WRSR (01h, 2 bytes).
 * Power on : when (reg1 & REG1_SET) != REG1_SET, reg1 & REG1_CLR or (reg2 & REG2_NEED) != REG2_NEED, the registers
 * are written with reg1 = (reg1 & ~REG1_CLR) | REG1_SET, reg2 = (reg2 & ~REG2_CLR) | REG2_SET (DQ2 / WP# held high).
 * After EN4B (4-byte chips) the check is (reg2 & REG2_VERIFY) == REG2_VERIFY. */
#define WD_NOR_CHIP_MX66L2G45G 1 /* Macronix 256 MB, 4-byte address, QE in SR bit 6 (reference board) */
#define WD_NOR_CHIP_XT25F16B   2 /* XTX 2 MB, 3-byte address, QE in SR2 bit 1 (102 MCZ) */

#if (RTE_COMPONENT_NVM_NOR_FLASH)
#if !defined(RTE_COMPONENT_NVM_NOR_FLASH_CHIP)
#error "RTE_COMPONENT_NVM_NOR_FLASH : define RTE_COMPONENT_NVM_NOR_FLASH_CHIP (WD_NOR_CHIP_xxx) in wd_config.h"
#endif
#if (RTE_COMPONENT_NVM_NOR_FLASH_CHIP == WD_NOR_CHIP_MX66L2G45G)
#define WD_NOR_CHIP_NAME          "MX66L2G45G"
#define WD_NOR_JEDEC_ID           {0xC2U, 0x20U, 0x1CU}
#define WD_NOR_SIZE               ((uint32_t)(256UL * 1024UL * 1024UL))
#define WD_NOR_QSPI_FLASH_SIZE    27U /* QSPI Init.FlashSize : 2^(n + 1) bytes */
#define WD_NOR_ADDR_4B            1   /* 4-byte address commands + EN4B */
#define WD_NOR_CMD_READ           0xECU /* 4READ4B : 1-4-4 */
#define WD_NOR_READ_DUMMY         6U
#define WD_NOR_CMD_PROGRAM        0x3EU /* 4PP4B : 1-4-4 */
#define WD_NOR_PROGRAM_ADDR_LINES QSPI_ADDRESS_4_LINES
#define WD_NOR_CMD_ERASE_SECTOR   0x21U /* SE4B 4 KB */
#define WD_NOR_CMD_ERASE_BLOCK    0xDCU /* BE4B 64 KB */
#define WD_NOR_CMD_RDREG2         0x15U /* RDCR : configuration register */
#define WD_NOR_REG1_SET           0x40U /* QE */
#define WD_NOR_REG1_CLR           0x80U /* SRWD */
#define WD_NOR_REG2_CLR           0x3FU /* ODS2..0, TB, PBE, 4BYTE */
#define WD_NOR_REG2_SET           0x2FU /* ODS = 111, TB = 1, PBE = 0, 4BYTE = 1 */
#define WD_NOR_REG2_VERIFY        0x20U /* 4BYTE */
#define WD_NOR_REG2_NEED          0x00U /* reg2 bits whose absence triggers the write (4BYTE comes from EN4B) */
#define WD_NOR_ERASE_CHIP_TIMEOUT ((uint32_t)350000000) /* us */
#elif (RTE_COMPONENT_NVM_NOR_FLASH_CHIP == WD_NOR_CHIP_XT25F16B)
#define WD_NOR_CHIP_NAME          "XT25F16B"
#define WD_NOR_JEDEC_ID           {0x0BU, 0x40U, 0x15U}
#define WD_NOR_SIZE               ((uint32_t)(2UL * 1024UL * 1024UL))
#define WD_NOR_QSPI_FLASH_SIZE    20U
#define WD_NOR_ADDR_4B            0
#define WD_NOR_CMD_READ           0xEBU /* quad I/O fast read : 1-4-4 */
#define WD_NOR_READ_DUMMY         6U
#define WD_NOR_CMD_PROGRAM        0x32U /* quad page program : 1-1-4 */
#define WD_NOR_PROGRAM_ADDR_LINES QSPI_ADDRESS_1_LINE
#define WD_NOR_CMD_ERASE_SECTOR   0x20U /* SE 4 KB */
#define WD_NOR_CMD_ERASE_BLOCK    0xD8U /* BE 64 KB */
#define WD_NOR_CMD_RDREG2         0x35U /* RDSR2 */
#define WD_NOR_REG1_SET           0x00U
#define WD_NOR_REG1_CLR           0x80U /* SRP0 */
#define WD_NOR_REG2_CLR           0x00U
#define WD_NOR_REG2_SET           0x02U /* QE */
#define WD_NOR_REG2_VERIFY        0x02U /* QE */
#define WD_NOR_REG2_NEED          0x02U /* QE */
#define WD_NOR_ERASE_CHIP_TIMEOUT ((uint32_t)40000000) /* us */
#else
#error "RTE_COMPONENT_NVM_NOR_FLASH_CHIP : unknown chip (WD_NOR_CHIP_xxx in _wd_nor.h)"
#endif
#endif /* RTE_COMPONENT_NVM_NOR_FLASH */

#if !defined(WD_NOR_SIZE)
#define WD_NOR_SIZE ((uint32_t)(256UL * 1024UL * 1024UL)) /* NOR off : memory map placeholders only */
#endif
#if !defined(WD_NOR_ERASE_CHIP_TIMEOUT)
#define WD_NOR_ERASE_CHIP_TIMEOUT ((uint32_t)350000000)
#endif

//OLD
#define RTE_NVM_NOR_FLASH_DRIVER_NUM         0
#define RTE_NVM_NOR_FLASH_PROGRAM_BLOCK_SIZE 256
#define RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE   4096
#define RTE_NVM_NOR_FLASH_SIZE               WD_NOR_SIZE
#define RTE_NVM_NOR_FLASH_TEST_ADDRESS \
    (RTE_NVM_NOR_FLASH_SIZE - (RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE * 2))

//NEW
#ifndef RTE_BLOCK_DEVICE_NOR_FLASH_ADDR
#define RTE_BLOCK_DEVICE_NOR_FLASH_ADDR \
    ((uint32_t)0xC0000000U) /* memory mapped base (= MEMORY_DEVICE_NVM_FLASH_BASE) */
#endif
#define RTE_BLOCK_DEVICE_NOR_FLASH_SIZE         WD_NOR_SIZE
#define RTE_BLOCK_DEVICE_NOR_FLASH_PROGRAM_SIZE 256                             // [ 256  byte	]
#define RTE_BLOCK_DEVICE_NOR_FLASH_ERASE_SECTOR_SIZE 4096                       // [ 4   Kbyte	]
#define RTE_BLOCK_DEVICE_NOR_FLASH_ERASE_BLOCK_SIZE  ((uint32_t)(64 * 1024))    // [ 64  Kbyte	]
#define RTE_BLOCK_DEVICE_NOR_FLASH_ERASE_BLOCK_ADDR (WD_NOR_SIZE / 2U) /* block erase from here (validation) */

#define RTE_BLOCK_DEVICE_NOR_FLASH_PROGRAM_TIMEOUT      ((uint32_t)100000)    /* us */
#define RTE_BLOCK_DEVICE_NOR_FLASH_ERASE_SECTOR_TIMEOUT ((uint32_t)600000)    /* us */
#define RTE_BLOCK_DEVICE_NOR_FLASH_ERASE_BLOCK_TIMEOUT  ((uint32_t)2500000)   /* us */
#define RTE_BLOCK_DEVICE_NOR_FLASH_ERASE_CHIP_TIMEOUT   WD_NOR_ERASE_CHIP_TIMEOUT /* us */

extern wd_blockdev_instance_t wd_drv_block_device_nor_flash;

/* HAL QSPI callbacks : the project owns them and calls these (Template _hal_callbacks.c, 3.0.0) */
void wd_nor_qspi_status_match_handler(QSPI_HandleTypeDef *qspi); /* HAL_QSPI_StatusMatchCallback */
void wd_nor_qspi_error_handler(QSPI_HandleTypeDef *qspi);        /* HAL_QSPI_ErrorCallback */
extern wd_blockdev_instance_info_t *const wd_nor_res_block_device_nor_flash;

#ifndef NDEBUG
typedef struct wd_debug_block_device_nor_flash_s {
    wd_blockdev_instance_resources_t *Resource;
    wd_blockdev_instance_info_t *Info;
    wd_blockdev_instance_t *Driver;
} const wd_nor_debug_block_device_nor_flash_t;

extern wd_nor_debug_block_device_nor_flash_t wd_nor_dbg_block_device_nor_flash;
#endif


#endif // #if 1 // 토글

#endif /* WD_COMPONENT_WD_NOR_H */
