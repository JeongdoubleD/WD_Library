/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_lis3dh.c : ST LIS3DH 3-axis accelerometer (I2C) - chip driver (4.1.0)
 *
 *  Multi-byte access : register address bit 7 set = auto increment.
 *  Output : 16 bit left justified, two's complement ; 12 / 10 / 8 bit in high resolution / normal / low power.
 *  CTRL4 BDU = 1 : low and high bytes of one sample are read together.
 */

#include "_wd_lis3dh.h"

#if (RTE_COMPONENT_SENSOR_LIS3DH)

#define AUTO_INC     0x80U
#define CTRL1_XYZ    0x07U
#define CTRL1_LPEN   0x08U
#define CTRL4_BDU    0x80U
#define CTRL4_HR     0x08U
#define CTRL5_BOOT   0x80U
#define STATUS_ZYXDA 0x08U

static const uint8_t s_mg_digit[3][4] = { /* [mode][fs], datasheet table 4 */
    {16U, 32U, 64U, 192U}, /* low power */
    {4U, 8U, 16U, 48U},    /* normal */
    {1U, 2U, 4U, 12U},     /* high resolution */
};

int32_t wd_lis3dh_write_reg(wd_lis3dh_t *dev, uint8_t reg, uint8_t value) {
    if (dev == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    return wd_i2cbus_write(dev->Bus, dev->Addr, reg, 1U, &value, 1U);
}

int32_t wd_lis3dh_read_reg(wd_lis3dh_t *dev, uint8_t reg, uint8_t *data, uint32_t len) {
    if (dev == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    return wd_i2cbus_read(dev->Bus, dev->Addr, (len > 1U) ? (uint32_t)(reg | AUTO_INC) : reg, 1U, data, len);
}

int32_t wd_lis3dh_initialize(wd_lis3dh_t *dev) {
    uint8_t id = 0U;
    int32_t ret;

    if ((dev == NULL) || (dev->Bus == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_i2cbus_init(dev->Bus);
    if (ret == WD_CODE_OK) {
        ret = wd_lis3dh_read_reg(dev, WD_LIS3DH_REG_WHO_AM_I, &id, 1U);
    }
    if (ret != WD_CODE_OK) {
        return ret;
    }
    if (id != WD_LIS3DH_WHO_AM_I_ID) {
        return WD_CODE_ERROR; /* other chip or bus problem */
    }
    ret = wd_lis3dh_write_reg(dev, WD_LIS3DH_REG_CTRL5, CTRL5_BOOT); /* reload trimming */
    wd_time_wait_ms(5U);
    if (ret == WD_CODE_OK) {
        ret = wd_lis3dh_write_reg(dev, WD_LIS3DH_REG_CTRL1, CTRL1_XYZ); /* ODR 0 : power down */
    }
    return ret;
}

int32_t wd_lis3dh_configure(wd_lis3dh_t *dev, wd_lis3dh_odr_t odr, wd_lis3dh_fs_t fs, wd_lis3dh_mode_t mode) {
    uint8_t ctrl1;
    uint8_t ctrl4;
    int32_t ret;

    if ((dev == NULL) || ((uint32_t)odr > (uint32_t)WD_LIS3DH_ODR_1344HZ) ||
        ((uint32_t)fs > (uint32_t)WD_LIS3DH_FS_16G) || ((uint32_t)mode > (uint32_t)WD_LIS3DH_MODE_HIGH_RES) ||
        ((odr == WD_LIS3DH_ODR_1600HZ_LP) && (mode != WD_LIS3DH_MODE_LOW_POWER))) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ctrl1 = (uint8_t)(((uint32_t)odr << 4) | CTRL1_XYZ | ((mode == WD_LIS3DH_MODE_LOW_POWER) ? CTRL1_LPEN : 0U));
    ctrl4 = (uint8_t)(CTRL4_BDU | ((uint32_t)fs << 4) | ((mode == WD_LIS3DH_MODE_HIGH_RES) ? CTRL4_HR : 0U));
    ret = wd_lis3dh_write_reg(dev, WD_LIS3DH_REG_CTRL4, ctrl4);
    if (ret == WD_CODE_OK) {
        ret = wd_lis3dh_write_reg(dev, WD_LIS3DH_REG_CTRL1, ctrl1);
    }
    if (ret == WD_CODE_OK) {
        dev->Fs = fs;
        dev->Mode = mode;
    }
    return ret;
}

int32_t wd_lis3dh_data_ready(wd_lis3dh_t *dev, bool *ready) {
    uint8_t status = 0U;
    int32_t ret;

    if (ready == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_lis3dh_read_reg(dev, WD_LIS3DH_REG_STATUS, &status, 1U);
    *ready = (ret == WD_CODE_OK) && ((status & STATUS_ZYXDA) != 0U);
    return ret;
}

int32_t wd_lis3dh_read_raw(wd_lis3dh_t *dev, int16_t xyz[3]) {
    uint8_t buf[6];
    uint32_t shift;
    int32_t ret;

    if (xyz == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_lis3dh_read_reg(dev, WD_LIS3DH_REG_OUT_X_L, buf, sizeof(buf));
    if (ret != WD_CODE_OK) {
        return ret;
    }
    shift = (dev->Mode == WD_LIS3DH_MODE_HIGH_RES) ? 4U : ((dev->Mode == WD_LIS3DH_MODE_NORMAL) ? 6U : 8U);
    for (uint32_t i = 0U; i < 3U; i++) {
        int16_t v = (int16_t)(uint16_t)(((uint16_t)buf[(2U * i) + 1U] << 8) | buf[2U * i]);
        xyz[i] = (int16_t)(v / (int16_t)(1 << shift)); /* low bits are 0 : exact, also when negative */
    }
    return WD_CODE_OK;
}

fpu_t wd_lis3dh_mg_per_digit(const wd_lis3dh_t *dev) {
    return (fpu_t)s_mg_digit[dev->Mode][dev->Fs];
}

int32_t wd_lis3dh_read_mg(wd_lis3dh_t *dev, fpu_t xyz[3]) {
    int16_t raw[3];
    int32_t ret;

    if (xyz == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_lis3dh_read_raw(dev, raw);
    if (ret != WD_CODE_OK) {
        return ret;
    }
    for (uint32_t i = 0U; i < 3U; i++) {
        xyz[i] = (fpu_t)raw[i] * wd_lis3dh_mg_per_digit(dev);
    }
    return WD_CODE_OK;
}

#endif /* RTE_COMPONENT_SENSOR_LIS3DH */
