/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_iflash_port.h
 * @brief   Internal flash : family port interface (module internal, WD Library 2.2.0)
 *
 *  _wd_iflash.c              common driver : block device, sector snapshot / merge, sector CRC tail,
 *                            raw write, locking, cache maintenance
 *  _wd_iflash_<family>.c     flash controller of one STM32 family : erase, program, flags
 *
 *  "sector" below = the driver sector RTE_BLOCK_DEVICE_I_FLASH_ERASE_SECTOR_SIZE (one or more erase
 *  units of the family), "unit" = RTE_BLOCK_DEVICE_I_FLASH_PROGRAM_SIZE.
 *  The flash is unlocked by the common driver around every call.
 *
 *  New family : copy _wd_iflash_l4.c, implement the five functions, add the geometry block in
 *  _wd_iflash.h.
 ******************************************************************************/
#ifndef WD_COMPONENT_WD_IFLASH_PORT_H
#define WD_COMPONENT_WD_IFLASH_PORT_H

#include "_wd_iflash.h"

#if (RTE_COMPONENT_FLASH_INTERNAL)

/* true when addr is in the main flash of this device */
bool wd_iflash_port_address_valid(uint32_t addr);

/* clear every error flag of the flash controller (all banks) */
void wd_iflash_port_clear_flags(void);

/* wait until no flash operation is ongoing (all banks) */
void wd_iflash_port_wait_idle(void);

/* erase the driver sector that starts at sector_base; WD_CODE_OK or WD_CODE_ERROR */
int32_t wd_iflash_port_erase(uint32_t sector_base);

/* program one unit at addr (unit aligned, erased) from src; WD_CODE_OK or WD_CODE_ERROR */
int32_t wd_iflash_port_program(uint32_t addr, const uint8_t *src);

#endif /* RTE_COMPONENT_FLASH_INTERNAL */

#endif /* WD_COMPONENT_WD_IFLASH_PORT_H */
