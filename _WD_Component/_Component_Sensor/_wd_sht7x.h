/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_sht7x.h : Sensirion SHT7x (SHT71 / SHT75) temperature / humidity - chip driver (4.1.0)
 *
 *  2-wire Sensirion protocol (not I2C) on two GPIO pins : SCK output, DATA open drain with an external pull-up.
 *      WD_SHT7X_DEFINE(s_sht, RTE_PORT_SHT_DATA, RTE_PORT_SHT_SCK, WD_SHT7X_D1_3V3);
 *      wd_sht7x_initialize(&s_sht);
 *      wd_sht7x_measure(&s_sht, &t, &rh);     // blocks up to ~ 400 ms (14 bit T + 12 bit RH)
 *  d1 (temperature offset) depends on the sensor supply voltage : a board fact, given at DEFINE.
 *  Board check : not done (4.1.0, rewritten from an earlier product firmware).
 */
#ifndef WD_COMPONENT_WD_SHT7X_H
#define WD_COMPONENT_WD_SHT7X_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"

#if (RTE_COMPONENT_SENSOR_SHT7X)

#ifndef RTE_COMPONENT_SENSOR_SHT7X_HALF_CLOCK_US
#define RTE_COMPONENT_SENSOR_SHT7X_HALF_CLOCK_US 5U /* SCK half period */
#endif
#ifndef RTE_COMPONENT_SENSOR_SHT7X_TIMEOUT_MS
#define RTE_COMPONENT_SENSOR_SHT7X_TIMEOUT_MS 400U /* one measurement (14 bit : 320 ms max) */
#endif

/* d1 by supply voltage (datasheet, 14 bit temperature) */
#define WD_SHT7X_D1_5V0 ((fpu_t)-40.1)
#define WD_SHT7X_D1_4V0 ((fpu_t)-39.8)
#define WD_SHT7X_D1_3V5 ((fpu_t)-39.7)
#define WD_SHT7X_D1_3V3 ((fpu_t)-39.66) /* interpolated */
#define WD_SHT7X_D1_3V0 ((fpu_t)-39.6)
#define WD_SHT7X_D1_2V5 ((fpu_t)-39.4)

#define WD_SHT7X_CMD_TEMPERATURE 0x03U
#define WD_SHT7X_CMD_HUMIDITY    0x05U
#define WD_SHT7X_CMD_SOFT_RESET  0x1EU

typedef struct {
    uint32_t Data; /* DATA pin (RTE_PORT_xxx), open drain + pull-up */
    uint32_t Sck;  /* SCK pin (RTE_PORT_xxx) */
    fpu_t D1;      /* WD_SHT7X_D1_xxx */
} wd_sht7x_t;

/** @brief static instance : var = wd_sht7x_t, data / sck = pins, d1 = WD_SHT7X_D1_xxx */
#define WD_SHT7X_DEFINE(var, data, sck, d1) static wd_sht7x_t var = {.Data = (data), .Sck = (sck), .D1 = (d1)}

int32_t wd_sht7x_initialize(wd_sht7x_t *dev);                          /* pins + connection reset */
int32_t wd_sht7x_soft_reset(wd_sht7x_t *dev);                          /* status register to default, 11 ms */
int32_t wd_sht7x_read_raw(wd_sht7x_t *dev, uint8_t cmd, uint16_t *raw); /* one measurement, CRC checked */
int32_t wd_sht7x_measure(wd_sht7x_t *dev, fpu_t *temperature, fpu_t *humidity); /* [degC], [%RH] */
fpu_t wd_sht7x_temperature(const wd_sht7x_t *dev, uint16_t raw);        /* 14 bit ticks -> degC */
fpu_t wd_sht7x_humidity(uint16_t raw, fpu_t temperature);               /* 12 bit ticks -> %RH, 0 .. 100 */

#endif /* RTE_COMPONENT_SENSOR_SHT7X */

#if defined(__cplusplus)
}
#endif
#endif /* WD_COMPONENT_WD_SHT7X_H */
