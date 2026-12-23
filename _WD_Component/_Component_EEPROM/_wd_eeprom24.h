/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_eeprom24.h : 24xx I2C EEPROM (24LC256 / 24AA256 / 24LC512 ...) - chip driver (4.1.0)
 *
 *  On an I2C bus (_wd_i2cbus), 2-byte memory address. Device address 0x50 | A2 A1 A0 (board pins).
 *      WD_EEPROM24_DEFINE(s_ee, &s_i2c1, 0x50U, WD_EEPROM24_24LC256);
 *      wd_eeprom24_initialize(&s_ee);
 *      wd_eeprom24_write(&s_ee, 0x0100U, buf, 200U);   // split at page borders, waits the write cycle per page
 *  Write protect (WP pin) is a board pin : the project drives it.
 *  Board check : not done (4.1.0, rewritten from an earlier product firmware).
 */
#ifndef WD_COMPONENT_WD_EEPROM24_H
#define WD_COMPONENT_WD_EEPROM24_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#include "_wd_i2cbus.h"

#if (RTE_COMPONENT_EEPROM_24XX)

#ifndef RTE_COMPONENT_EEPROM_24XX_WRITE_MS
#define RTE_COMPONENT_EEPROM_24XX_WRITE_MS 5U /* write cycle tWR (max, datasheet) */
#endif

/* size [byte], page [byte] */
#define WD_EEPROM24_24LC256 32768U, 64U
#define WD_EEPROM24_24LC512 65536U, 128U

typedef struct {
    const wd_i2cbus_t *Bus;
    uint8_t Addr;  /* 7 bit */
    uint32_t Size; /* byte */
    uint32_t Page; /* byte */
} wd_eeprom24_t;

/** @brief static instance : var = wd_eeprom24_t, bus = wd_i2cbus_t *, addr = 7 bit, part = WD_EEPROM24_xxx */
#define WD_EEPROM24_DEFINE(var, bus, addr, part) WD_EEPROM24_DEFINE_(var, bus, addr, part)
#define WD_EEPROM24_DEFINE_(var, bus, addr, size, page)                                            \
    static wd_eeprom24_t var = {.Bus = (bus), .Addr = (uint8_t)(addr), .Size = (size), .Page = (page)}

int32_t wd_eeprom24_initialize(wd_eeprom24_t *dev);
int32_t wd_eeprom24_read(wd_eeprom24_t *dev, uint32_t addr, uint8_t *data, uint32_t len);
int32_t wd_eeprom24_write(wd_eeprom24_t *dev, uint32_t addr, const uint8_t *data, uint32_t len);

#endif /* RTE_COMPONENT_EEPROM_24XX */

#if defined(__cplusplus)
}
#endif
#endif /* WD_COMPONENT_WD_EEPROM24_H */
