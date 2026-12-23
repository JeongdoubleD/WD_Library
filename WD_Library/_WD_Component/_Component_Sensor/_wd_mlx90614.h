/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_mlx90614.h : Melexis MLX90614 IR thermometer (SMBus) - chip driver (4.1.0)
 *
 *  On an I2C bus (_wd_i2cbus, SMBus 100 kHz max) :
 *      static wd_i2cbus_t s_i2c1 = WD_I2CBUS_HAL(&hi2c1);
 *      WD_MLX90614_DEFINE(s_ir, &s_i2c1, WD_MLX90614_ADDR_DEFAULT);
 *      wd_mlx90614_initialize(&s_ir);
 *      wd_mlx90614_read_temperature(&s_ir, WD_MLX90614_RAM_TOBJ1, &t);
 *  Reads need a repeated START : use the HAL adapter (the soft adapter releases the bus between phases).
 *  Every transfer carries the SMBus PEC (CRC-8 0x07 over address + command + data), checked on read.
 *  Board check : not done (4.1.0, rewritten from an earlier product firmware).
 */
#ifndef WD_COMPONENT_WD_MLX90614_H
#define WD_COMPONENT_WD_MLX90614_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#include "_wd_i2cbus.h"

#if (RTE_COMPONENT_SENSOR_MLX90614)

#define WD_MLX90614_ADDR_DEFAULT 0x5AU /* 7 bit, factory */

/* RAM (command = address) */
#define WD_MLX90614_RAM_TA    0x06U /* ambient */
#define WD_MLX90614_RAM_TOBJ1 0x07U /* object 1 */
#define WD_MLX90614_RAM_TOBJ2 0x08U /* object 2 (dual zone parts) */
/* EEPROM (command = 0x20 | address) */
#define WD_MLX90614_EEPROM_EMISSIVITY 0x04U /* 0xFFFF = 1.0 */
#define WD_MLX90614_EEPROM_SMBUS_ADDR 0x0EU

typedef struct {
    const wd_i2cbus_t *Bus;
    uint8_t Addr; /* 7 bit */
} wd_mlx90614_t;

/** @brief static instance : var = wd_mlx90614_t, bus = wd_i2cbus_t *, addr = 7 bit address */
#define WD_MLX90614_DEFINE(var, bus, addr) static wd_mlx90614_t var = {.Bus = (bus), .Addr = (uint8_t)(addr)}

int32_t wd_mlx90614_initialize(wd_mlx90614_t *dev);
int32_t wd_mlx90614_read_word(wd_mlx90614_t *dev, uint8_t cmd, uint16_t *word);   /* PEC checked */
int32_t wd_mlx90614_read_temperature(wd_mlx90614_t *dev, uint8_t ram, fpu_t *temperature); /* [degC] */
int32_t wd_mlx90614_write_eeprom(wd_mlx90614_t *dev, uint8_t addr, uint16_t value); /* erase + write, ~ 20 ms */

#endif /* RTE_COMPONENT_SENSOR_MLX90614 */

#if defined(__cplusplus)
}
#endif
#endif /* WD_COMPONENT_WD_MLX90614_H */
