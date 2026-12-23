/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_mlx90614.c : Melexis MLX90614 IR thermometer (SMBus) - chip driver (4.1.0)
 *
 *  Read word : S, SA W, command, Sr, SA R, LSB, MSB, PEC, P.  Temperature = word x 0.02 K (bit 15 = error flag).
 *  EEPROM write : write 0 (erase), wait, write the value, wait (5 ms each, datasheet).
 */

#include "_wd_mlx90614.h"

#if (RTE_COMPONENT_SENSOR_MLX90614)

#define CMD_EEPROM      0x20U
#define EEPROM_WRITE_MS 10U

int32_t wd_mlx90614_initialize(wd_mlx90614_t *dev) {
    if ((dev == NULL) || (dev->Bus == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    return wd_i2cbus_init(dev->Bus);
}

int32_t wd_mlx90614_read_word(wd_mlx90614_t *dev, uint8_t cmd, uint16_t *word) {
    uint8_t rx[3];
    uint8_t pec[5];
    int32_t ret;

    if ((dev == NULL) || (word == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_i2cbus_read(dev->Bus, dev->Addr, cmd, 1U, rx, sizeof(rx));
    if (ret != WD_CODE_OK) {
        return ret;
    }
    pec[0] = (uint8_t)(dev->Addr << 1);
    pec[1] = cmd;
    pec[2] = (uint8_t)((uint8_t)(dev->Addr << 1) | 1U);
    pec[3] = rx[0];
    pec[4] = rx[1];
    if (wd_toolkit_crc8(pec, sizeof(pec), 0x07U, 0U) != rx[2]) {
        return WD_CODE_ERROR_CRC;
    }
    *word = (uint16_t)(((uint16_t)rx[1] << 8) | rx[0]);
    return WD_CODE_OK;
}

int32_t wd_mlx90614_read_temperature(wd_mlx90614_t *dev, uint8_t ram, fpu_t *temperature) {
    uint16_t word;
    int32_t ret;

    if (temperature == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_mlx90614_read_word(dev, ram, &word);
    if (ret != WD_CODE_OK) {
        return ret;
    }
    if ((word & 0x8000U) != 0U) {
        return WD_CODE_ERROR; /* error flag of the object temperature */
    }
    *temperature = ((fpu_t)word * (fpu_t)0.02) - (fpu_t)273.15;
    return WD_CODE_OK;
}

static int32_t write_word(wd_mlx90614_t *dev, uint8_t cmd, uint16_t value) {
    uint8_t pec[4];
    uint8_t tx[3];

    pec[0] = (uint8_t)(dev->Addr << 1);
    pec[1] = cmd;
    pec[2] = (uint8_t)(value & 0xFFU);
    pec[3] = (uint8_t)(value >> 8);
    tx[0] = pec[2];
    tx[1] = pec[3];
    tx[2] = wd_toolkit_crc8(pec, sizeof(pec), 0x07U, 0U);
    return wd_i2cbus_write(dev->Bus, dev->Addr, cmd, 1U, tx, sizeof(tx));
}

int32_t wd_mlx90614_write_eeprom(wd_mlx90614_t *dev, uint8_t addr, uint16_t value) {
    const uint8_t cmd = (uint8_t)(CMD_EEPROM | (addr & 0x1FU));
    int32_t ret;

    if ((dev == NULL) || (addr > 0x1FU)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = write_word(dev, cmd, 0U); /* erase */
    if (ret != WD_CODE_OK) {
        return ret;
    }
    wd_time_wait_ms(EEPROM_WRITE_MS);
    ret = write_word(dev, cmd, value);
    wd_time_wait_ms(EEPROM_WRITE_MS);
    return ret;
}

#endif /* RTE_COMPONENT_SENSOR_MLX90614 */
