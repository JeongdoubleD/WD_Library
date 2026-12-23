/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_ds1302.h : Maxim DS1302 RTC (3-wire) - chip driver (4.1.0)
 *
 *  3-wire serial (not I2C / SPI) on three GPIO pins : CE, SCLK, I/O (bidirectional).
 *      WD_DS1302_DEFINE(s_rtc, RTE_PORT_RTC_CE, RTE_PORT_RTC_SCLK, RTE_PORT_RTC_IO);
 *      wd_ds1302_initialize(&s_rtc);              // presence check, oscillator on, 24 h
 *      wd_ds1302_get_time(&s_rtc, &tm);           // struct tm, year 2000 .. 2099
 *  Trickle charger (backup supercap / battery) : a board fact, wd_ds1302_write_reg(WD_DS1302_REG_TRICKLE, ...).
 *  Board check : not done (4.1.0, rewritten from an earlier product firmware).
 */
#ifndef WD_COMPONENT_WD_DS1302_H
#define WD_COMPONENT_WD_DS1302_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"

#if (RTE_COMPONENT_EXT_RTC_DS1302)

#ifndef RTE_COMPONENT_EXT_RTC_DS1302_HALF_CLOCK_US
#define RTE_COMPONENT_EXT_RTC_DS1302_HALF_CLOCK_US 2U /* SCLK half period (0.5 MHz max at 2 V) */
#endif

/* write command (read = | 1) */
#define WD_DS1302_REG_SECONDS 0x80U /* bit 7 CH : clock halt */
#define WD_DS1302_REG_MINUTES 0x82U
#define WD_DS1302_REG_HOURS   0x84U /* bit 7 : 12 h mode */
#define WD_DS1302_REG_DATE    0x86U
#define WD_DS1302_REG_MONTH   0x88U
#define WD_DS1302_REG_DAY     0x8AU /* 1 .. 7 */
#define WD_DS1302_REG_YEAR    0x8CU
#define WD_DS1302_REG_WP      0x8EU /* bit 7 : write protect */
#define WD_DS1302_REG_TRICKLE 0x90U
#define WD_DS1302_RAM_SIZE    31U

typedef struct {
    uint32_t Ce;   /* RTE_PORT_xxx */
    uint32_t Sclk;
    uint32_t Io;
} wd_ds1302_t;

/** @brief static instance : var = wd_ds1302_t, ce / sclk / io = pins */
#define WD_DS1302_DEFINE(var, ce, sclk, io) static wd_ds1302_t var = {.Ce = (ce), .Sclk = (sclk), .Io = (io)}

int32_t wd_ds1302_initialize(wd_ds1302_t *dev);
uint8_t wd_ds1302_read_reg(wd_ds1302_t *dev, uint8_t reg);             /* reg = write command */
void wd_ds1302_write_reg(wd_ds1302_t *dev, uint8_t reg, uint8_t value); /* write protect cleared around it */
int32_t wd_ds1302_get_time(wd_ds1302_t *dev, struct tm *t);              /* clock burst : one consistent read */
int32_t wd_ds1302_set_time(wd_ds1302_t *dev, const struct tm *t);
int32_t wd_ds1302_read_ram(wd_ds1302_t *dev, uint32_t idx, uint8_t *data, uint32_t len);
int32_t wd_ds1302_write_ram(wd_ds1302_t *dev, uint32_t idx, const uint8_t *data, uint32_t len);

#endif /* RTE_COMPONENT_EXT_RTC_DS1302 */

#if defined(__cplusplus)
}
#endif
#endif /* WD_COMPONENT_WD_DS1302_H */
