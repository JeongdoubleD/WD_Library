/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_eeprom24.c : 24xx I2C EEPROM - chip driver (4.1.0)
 *
 *  Read : sequential from any address. Write : one page per transfer (the address wraps inside a page),
 *  then the write cycle (the chip does not answer during it ; waited, not polled : the soft bus has no NACK).
 */

#include "_wd_eeprom24.h"

#if (RTE_COMPONENT_EEPROM_24XX)

#define READ_CHUNK 256U /* bytes per bus transfer */

static bool range_ok(const wd_eeprom24_t *dev, uint32_t addr, uint32_t len) {
    return (dev != NULL) && (len > 0U) && (addr < dev->Size) && (len <= (dev->Size - addr));
}

int32_t wd_eeprom24_initialize(wd_eeprom24_t *dev) {
    if ((dev == NULL) || (dev->Bus == NULL) || (dev->Page == 0U) || (dev->Size == 0U) ||
        (dev->Size > 0x10000U)) {
        return WD_CODE_ERROR_PARAMETER; /* 2-byte address : 64 KB max */
    }
    return wd_i2cbus_init(dev->Bus);
}

int32_t wd_eeprom24_read(wd_eeprom24_t *dev, uint32_t addr, uint8_t *data, uint32_t len) {
    int32_t ret = WD_CODE_OK;

    if ((data == NULL) || !range_ok(dev, addr, len)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    while ((len > 0U) && (ret == WD_CODE_OK)) {
        uint32_t n = (len > READ_CHUNK) ? READ_CHUNK : len;

        ret = wd_i2cbus_read(dev->Bus, dev->Addr, addr, 2U, data, n);
        addr += n;
        data += n;
        len -= n;
    }
    return ret;
}

int32_t wd_eeprom24_write(wd_eeprom24_t *dev, uint32_t addr, const uint8_t *data, uint32_t len) {
    int32_t ret = WD_CODE_OK;

    if ((data == NULL) || !range_ok(dev, addr, len)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    while ((len > 0U) && (ret == WD_CODE_OK)) {
        uint32_t n = dev->Page - (addr % dev->Page); /* up to the page border */

        if (n > len) {
            n = len;
        }
        ret = wd_i2cbus_write(dev->Bus, dev->Addr, addr, 2U, data, n);
        wd_time_wait_ms(RTE_COMPONENT_EEPROM_24XX_WRITE_MS);
        addr += n;
        data += n;
        len -= n;
    }
    return ret;
}

#endif /* RTE_COMPONENT_EEPROM_24XX */
