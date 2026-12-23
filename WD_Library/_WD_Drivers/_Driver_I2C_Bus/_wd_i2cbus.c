/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_i2cbus.c : I2C bus interface for chip drivers - soft I2C / HAL I2C adapters (4.1.0)
 */

#include "_wd_i2cbus.h"

#if (RTE_DRIVERS_I2C_BUS)

int32_t wd_i2cbus_init(const wd_i2cbus_t *bus) {
    if ((bus == NULL) || (bus->Write == NULL) || (bus->Read == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    return (bus->Init != NULL) ? bus->Init(bus->Ctx) : WD_CODE_OK;
}

int32_t wd_i2cbus_write(const wd_i2cbus_t *bus, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                        const uint8_t *data, uint32_t len) {
    if ((bus == NULL) || (bus->Write == NULL) || (reg_len > 2U) || (addr7 > 0x7FU) ||
        ((data == NULL) && (len > 0U))) {
        return WD_CODE_ERROR_PARAMETER;
    }
    return bus->Write(bus->Ctx, addr7, reg, reg_len, data, len);
}

int32_t wd_i2cbus_read(const wd_i2cbus_t *bus, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                       uint8_t *data, uint32_t len) {
    if ((bus == NULL) || (bus->Read == NULL) || (reg_len > 2U) || (addr7 > 0x7FU) ||
        (data == NULL) || (len == 0U)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    return bus->Read(bus->Ctx, addr7, reg, reg_len, data, len);
}

/*--------------------------------------------------------------------------------------------- soft I2C */
#if (RTE_DRIVERS_I2C_SOFT)
int32_t wd_i2cbus_soft_init(void *ctx) {
    wd_softi2c_resources_t *res = (wd_softi2c_resources_t *)ctx;

    if ((res->Info->Flags & WDIF_FLAG_POWERED) != 0) {
        return WD_CODE_OK;
    }
    if (wd_softi2c_initialize(res, NULL) != WD_CODE_OK) {
        return WD_CODE_ERROR;
    }
    return wd_softi2c_power_control(res, WD_POWER_FULL);
}

static void soft_target(wd_softi2c_resources_t *res, uint8_t addr7, uint32_t reg_len) {
    (void)wd_softi2c_control(res, WD_I2C_SOFT_OWN_ADDRESS, addr7);     /* target device */
    (void)wd_softi2c_control(res, WD_I2C_SOFT_ABORT_TRANSFER, reg_len); /* register length (soft I2C) */
}

int32_t wd_i2cbus_soft_write(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                             const uint8_t *data, uint32_t len) {
    wd_softi2c_resources_t *res = (wd_softi2c_resources_t *)ctx;

    soft_target(res, addr7, reg_len);
    return wd_softi2c_master_transmit(res, reg, data, len, false);
}

int32_t wd_i2cbus_soft_read(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len, uint8_t *data,
                            uint32_t len) {
    wd_softi2c_resources_t *res = (wd_softi2c_resources_t *)ctx;

    soft_target(res, addr7, reg_len);
    return wd_softi2c_master_receive(res, reg, data, len, false);
}
#endif

/*--------------------------------------------------------------------------------------------- HAL I2C */
#if defined(HAL_I2C_MODULE_ENABLED)
static int32_t hal_code(HAL_StatusTypeDef st) {
    switch (st) {
    case HAL_OK:
        return WD_CODE_OK;
    case HAL_BUSY:
        return WD_CODE_ERROR_BUSY;
    case HAL_TIMEOUT:
        return WD_CODE_ERROR_TIMEOUT;
    default:
        return WD_CODE_ERROR; /* includes a NACK (chip missing / busy writing) */
    }
}

int32_t wd_i2cbus_hal_write(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len,
                            const uint8_t *data, uint32_t len) {
    I2C_HandleTypeDef *h = (I2C_HandleTypeDef *)ctx;
    uint8_t *buf = (uint8_t *)(uintptr_t)data; /* HAL takes a non-const buffer, it only reads it */
    uint16_t dev = (uint16_t)((uint16_t)addr7 << 1);

    if (len > 0xFFFFU) {
        return WD_CODE_ERROR_PARAMETER;
    }
    if (reg_len == 0U) {
        return hal_code(HAL_I2C_Master_Transmit(h, dev, buf, (uint16_t)len, RTE_DRIVERS_I2C_BUS_HAL_TIMEOUT_MS));
    }
    return hal_code(HAL_I2C_Mem_Write(h, dev, (uint16_t)reg,
                                      (reg_len == 1U) ? I2C_MEMADD_SIZE_8BIT : I2C_MEMADD_SIZE_16BIT,
                                      buf, (uint16_t)len, RTE_DRIVERS_I2C_BUS_HAL_TIMEOUT_MS));
}

int32_t wd_i2cbus_hal_read(void *ctx, uint8_t addr7, uint32_t reg, uint32_t reg_len, uint8_t *data,
                           uint32_t len) {
    I2C_HandleTypeDef *h = (I2C_HandleTypeDef *)ctx;
    uint16_t dev = (uint16_t)((uint16_t)addr7 << 1);

    if (len > 0xFFFFU) {
        return WD_CODE_ERROR_PARAMETER;
    }
    if (reg_len == 0U) {
        return hal_code(HAL_I2C_Master_Receive(h, dev, data, (uint16_t)len, RTE_DRIVERS_I2C_BUS_HAL_TIMEOUT_MS));
    }
    return hal_code(HAL_I2C_Mem_Read(h, dev, (uint16_t)reg,
                                     (reg_len == 1U) ? I2C_MEMADD_SIZE_8BIT : I2C_MEMADD_SIZE_16BIT,
                                     data, (uint16_t)len, RTE_DRIVERS_I2C_BUS_HAL_TIMEOUT_MS));
}
#endif

#endif /* RTE_DRIVERS_I2C_BUS */
