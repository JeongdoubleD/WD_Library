/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_lis3dh.h : ST LIS3DH 3-axis accelerometer (I2C) - chip driver (4.1.0)
 *
 *  On an I2C bus (_wd_i2cbus). SA0 low = 0x18, high = 0x19. CS high selects I2C : a board pin, set by the project.
 *      WD_LIS3DH_DEFINE(s_acc, &s_i2c2, WD_LIS3DH_ADDR_SA0_LOW);
 *      wd_lis3dh_initialize(&s_acc);                                   // WHO_AM_I = 0x33, powered down
 *      wd_lis3dh_configure(&s_acc, WD_LIS3DH_ODR_50HZ, WD_LIS3DH_FS_2G, WD_LIS3DH_MODE_HIGH_RES);
 *      wd_lis3dh_read_mg(&s_acc, xyz);
 *  Interrupts / click / FIFO : wd_lis3dh_write_reg() with the register map below (use is product code).
 *  Board check : not done (4.1.0, rewritten from an earlier product firmware).
 */
#ifndef WD_COMPONENT_WD_LIS3DH_H
#define WD_COMPONENT_WD_LIS3DH_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#include "_wd_i2cbus.h"

#if (RTE_COMPONENT_SENSOR_LIS3DH)

#define WD_LIS3DH_ADDR_SA0_LOW  0x18U
#define WD_LIS3DH_ADDR_SA0_HIGH 0x19U
#define WD_LIS3DH_WHO_AM_I_ID   0x33U

/* register map */
#define WD_LIS3DH_REG_WHO_AM_I      0x0FU
#define WD_LIS3DH_REG_TEMP_CFG      0x1FU
#define WD_LIS3DH_REG_CTRL1         0x20U /* ODR[7:4] LPen Zen Yen Xen */
#define WD_LIS3DH_REG_CTRL2         0x21U /* high pass filter */
#define WD_LIS3DH_REG_CTRL3         0x22U /* INT1 routing (I1_IA1 = 0x40) */
#define WD_LIS3DH_REG_CTRL4         0x23U /* BDU BLE FS[5:4] HR ST SIM */
#define WD_LIS3DH_REG_CTRL5         0x24U /* BOOT FIFO_EN LIR_INT1 D4D_INT1 ... */
#define WD_LIS3DH_REG_CTRL6         0x25U /* INT2 routing */
#define WD_LIS3DH_REG_REFERENCE     0x26U
#define WD_LIS3DH_REG_STATUS        0x27U /* ZYXDA = 0x08 */
#define WD_LIS3DH_REG_OUT_X_L       0x28U
#define WD_LIS3DH_REG_FIFO_CTRL     0x2EU
#define WD_LIS3DH_REG_FIFO_SRC      0x2FU
#define WD_LIS3DH_REG_INT1_CFG      0x30U
#define WD_LIS3DH_REG_INT1_SRC      0x31U
#define WD_LIS3DH_REG_INT1_THS      0x32U /* LSB : 16 / 32 / 62 / 186 mg at 2 / 4 / 8 / 16 g */
#define WD_LIS3DH_REG_INT1_DURATION 0x33U /* LSB : 1 / ODR */
#define WD_LIS3DH_REG_INT2_CFG      0x34U
#define WD_LIS3DH_REG_INT2_SRC      0x35U
#define WD_LIS3DH_REG_INT2_THS      0x36U
#define WD_LIS3DH_REG_INT2_DURATION 0x37U
#define WD_LIS3DH_REG_CLICK_CFG     0x38U
#define WD_LIS3DH_REG_CLICK_SRC     0x39U
#define WD_LIS3DH_REG_CLICK_THS     0x3AU
#define WD_LIS3DH_REG_TIME_LIMIT    0x3BU
#define WD_LIS3DH_REG_TIME_LATENCY  0x3CU
#define WD_LIS3DH_REG_TIME_WINDOW   0x3DU

typedef enum {
    WD_LIS3DH_ODR_OFF = 0,
    WD_LIS3DH_ODR_1HZ,
    WD_LIS3DH_ODR_10HZ,
    WD_LIS3DH_ODR_25HZ,
    WD_LIS3DH_ODR_50HZ,
    WD_LIS3DH_ODR_100HZ,
    WD_LIS3DH_ODR_200HZ,
    WD_LIS3DH_ODR_400HZ,
    WD_LIS3DH_ODR_1600HZ_LP, /* low power mode only */
    WD_LIS3DH_ODR_1344HZ,    /* 5376 Hz in low power mode */
} wd_lis3dh_odr_t;

typedef enum { WD_LIS3DH_FS_2G = 0, WD_LIS3DH_FS_4G, WD_LIS3DH_FS_8G, WD_LIS3DH_FS_16G } wd_lis3dh_fs_t;

typedef enum {
    WD_LIS3DH_MODE_LOW_POWER = 0, /* 8 bit */
    WD_LIS3DH_MODE_NORMAL,        /* 10 bit */
    WD_LIS3DH_MODE_HIGH_RES,      /* 12 bit */
} wd_lis3dh_mode_t;

typedef struct {
    const wd_i2cbus_t *Bus;
    uint8_t Addr;               /* 7 bit */
    wd_lis3dh_fs_t Fs;          /* last wd_lis3dh_configure */
    wd_lis3dh_mode_t Mode;
} wd_lis3dh_t;

/** @brief static instance : var = wd_lis3dh_t, bus = wd_i2cbus_t *, addr = WD_LIS3DH_ADDR_xxx */
#define WD_LIS3DH_DEFINE(var, bus, addr)                                                           \
    static wd_lis3dh_t var = {.Bus = (bus), .Addr = (uint8_t)(addr), .Fs = WD_LIS3DH_FS_2G,          \
                              .Mode = WD_LIS3DH_MODE_NORMAL}

int32_t wd_lis3dh_initialize(wd_lis3dh_t *dev); /* bus, WHO_AM_I, reboot, power down */
int32_t wd_lis3dh_configure(wd_lis3dh_t *dev, wd_lis3dh_odr_t odr, wd_lis3dh_fs_t fs, wd_lis3dh_mode_t mode);
int32_t wd_lis3dh_write_reg(wd_lis3dh_t *dev, uint8_t reg, uint8_t value);
int32_t wd_lis3dh_read_reg(wd_lis3dh_t *dev, uint8_t reg, uint8_t *data, uint32_t len); /* auto increment */
int32_t wd_lis3dh_data_ready(wd_lis3dh_t *dev, bool *ready);                           /* STATUS ZYXDA */
int32_t wd_lis3dh_read_raw(wd_lis3dh_t *dev, int16_t xyz[3]); /* signed counts at the mode resolution */
int32_t wd_lis3dh_read_mg(wd_lis3dh_t *dev, fpu_t xyz[3]);    /* [mg] */
fpu_t wd_lis3dh_mg_per_digit(const wd_lis3dh_t *dev);

#endif /* RTE_COMPONENT_SENSOR_LIS3DH */

#if defined(__cplusplus)
}
#endif
#endif /* WD_COMPONENT_WD_LIS3DH_H */
