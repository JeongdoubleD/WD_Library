/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_i2cbus.h : I2C bus interface for chip drivers (4.1.0)
 *
 *  A chip driver talks to "a bus" and never knows which one. The project picks the adapter :
 *      static wd_i2cbus_t s_bus1 = WD_I2CBUS_HAL(&hi2c1);           // HAL I2C (CubeMX MX_I2C1_Init by the project)
 *      static wd_i2cbus_t s_bus2 = WD_I2CBUS_SOFT(&my_softi2c_res);  // bit-banged I2C (_wd_softi2c)
 *  Transfers are register style : START, address, 'reg_len' register bytes (big endian, 0 = none), data, STOP.
 *  A read with reg_len > 0 sends the register, then reads (HAL : repeated START).
 *  Soft adapter : the slave ACK is not checked (no "chip missing" error), and the read inserts a release
 *  sequence instead of a repeated START (_wd_softi2c). One task per soft bus : address / register length
 *  are set on the bus instance before each transfer.
 */
#ifndef WD_DRIVERS_WD_I2CBUS_H
#define WD_DRIVERS_WD_I2CBUS_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#if (RTE_DRIVERS_I2C_SOFT)
#include "_wd_softi2c.h"
#endif

#if (RTE_DRIVERS_I2C_BUS)

#ifndef RTE_DRIVERS_I2C_BUS_HAL_TIMEOUT_MS
#define RTE_DRIVERS_I2C_BUS_HAL_TIMEOUT_MS 100U /* HAL adapter : one transfer */
#endif

typedef int32_t (*wd_i2cbus_init_t)(void *ctx);
typedef int32_t (*wd_i2cbus_write_t)(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                                     const uint8_t *data, uint32_t len);
typedef int32_t (*wd_i2cbus_read_t)(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                                    uint8_t *data, uint32_t len);

typedef struct {
    void *Ctx;               /* adapter context (HAL handle, soft I2C resources ...) */
    wd_i2cbus_init_t Init;   /* NULL : nothing to do */
    wd_i2cbus_write_t Write;
    wd_i2cbus_read_t Read;
} wd_i2cbus_t;

/** @brief bus ready (soft : initialize + power). Called by the chip drivers, more than once is fine. */
int32_t wd_i2cbus_init(const wd_i2cbus_t *bus);
/** @brief write 'len' bytes to register 'reg' ('reg_len' bytes, 0 .. 2) of the 7-bit device 'addr7' */
int32_t wd_i2cbus_write(const wd_i2cbus_t *bus, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                        const uint8_t *data, uint32_t len);
/** @brief read 'len' bytes from register 'reg' ('reg_len' bytes, 0 .. 2) of the 7-bit device 'addr7' */
int32_t wd_i2cbus_read(const wd_i2cbus_t *bus, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                       uint8_t *data, uint32_t len);

#if (RTE_DRIVERS_I2C_SOFT)
int32_t wd_i2cbus_soft_init(void *ctx);
int32_t wd_i2cbus_soft_write(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                             const uint8_t *data, uint32_t len);
int32_t wd_i2cbus_soft_read(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len, uint8_t *data,
                            uint32_t len);
/** @brief adapter on a soft I2C instance (wd_softi2c_resources_t *) */
#define WD_I2CBUS_SOFT(res)                                                                        \
    {.Ctx = (void *)(res), .Init = wd_i2cbus_soft_init, .Write = wd_i2cbus_soft_write,             \
     .Read = wd_i2cbus_soft_read}
#endif

#if defined(HAL_I2C_MODULE_ENABLED)
int32_t wd_i2cbus_hal_write(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                            const uint8_t *data, uint32_t len);
int32_t wd_i2cbus_hal_read(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len, uint8_t *data,
                           uint32_t len);
/** @brief adapter on a HAL I2C handle (I2C_HandleTypeDef *), initialized by the project */
#define WD_I2CBUS_HAL(handle)                                                                      \
    {.Ctx = (void *)(handle), .Init = NULL, .Write = wd_i2cbus_hal_write, .Read = wd_i2cbus_hal_read}
#endif

#endif /* RTE_DRIVERS_I2C_BUS */

#if defined(__cplusplus)
}
#endif
#endif /* WD_DRIVERS_WD_I2CBUS_H */
