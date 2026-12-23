/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_ds1302.c : Maxim DS1302 RTC (3-wire) - chip driver (4.1.0)
 *
 *  CE high, command byte then data, LSB first. Write : I/O set before each SCLK rising edge.
 *  Read : the chip drives I/O after each falling edge, the bit is sampled before the next rising edge.
 *  Clock burst (0xBE / 0xBF) : 8 registers seconds .. write protect in one access.
 */

#include "_wd_ds1302.h"

#if (RTE_COMPONENT_EXT_RTC_DS1302)

#define HALF()       wd_time_wait_us(RTE_COMPONENT_EXT_RTC_DS1302_HALF_CLOCK_US)
#define CMD_READ     0x01U
#define CMD_BURST    0xBEU
#define CMD_RAM      0xC0U
#define SECONDS_CH   0x80U
#define HOURS_12H    0x80U
#define WP_ON        0x80U

static uint8_t to_bcd(uint32_t v) {
    return (uint8_t)(((v / 10U) << 4) | (v % 10U));
}

static uint32_t from_bcd(uint8_t v) {
    return ((uint32_t)(v >> 4) * 10U) + (uint32_t)(v & 0x0FU);
}

static void io_output(const wd_ds1302_t *dev) {
    (void)wd_gpio_config(dev->Io, WD_GPIO_OUTPUT_PP_PULL_NONE);
}

static void io_input(const wd_ds1302_t *dev) {
    (void)wd_gpio_config(dev->Io, WD_GPIO_INPUT_PULL_NONE); /* chip has a pull-down */
}

static void begin(const wd_ds1302_t *dev) {
    wd_gpio_write(dev->Sclk, WD_GPIO_CLEAR);
    wd_gpio_write(dev->Ce, WD_GPIO_SET);
    wd_time_wait_us(4U); /* tCC */
}

static void end(const wd_ds1302_t *dev) {
    wd_gpio_write(dev->Ce, WD_GPIO_CLEAR);
    io_input(dev);
    wd_time_wait_us(4U); /* tCWH */
}

static void send(const wd_ds1302_t *dev, uint8_t value) {
    io_output(dev);
    for (uint32_t bit = 0U; bit < 8U; bit++) {
        wd_gpio_write(dev->Io, ((value >> bit) & 1U) != 0U ? WD_GPIO_SET : WD_GPIO_CLEAR);
        HALF();
        wd_gpio_write(dev->Sclk, WD_GPIO_SET);
        HALF();
        wd_gpio_write(dev->Sclk, WD_GPIO_CLEAR);
    }
}

static uint8_t receive(const wd_ds1302_t *dev) {
    uint32_t value = 0U;

    io_input(dev);
    for (uint32_t bit = 0U; bit < 8U; bit++) {
        HALF();
        if (wd_gpio_read(dev->Io) != 0) {
            value |= (1UL << bit);
        }
        wd_gpio_write(dev->Sclk, WD_GPIO_SET);
        HALF();
        wd_gpio_write(dev->Sclk, WD_GPIO_CLEAR);
    }
    return (uint8_t)value;
}

static void transfer(const wd_ds1302_t *dev, uint8_t cmd, uint8_t *data, uint32_t len) {
    begin(dev);
    send(dev, cmd);
    for (uint32_t i = 0U; i < len; i++) {
        if ((cmd & CMD_READ) != 0U) {
            data[i] = receive(dev);
        } else {
            send(dev, data[i]);
        }
    }
    end(dev);
}

uint8_t wd_ds1302_read_reg(wd_ds1302_t *dev, uint8_t reg) {
    uint8_t v = 0U;

    transfer(dev, (uint8_t)(reg | CMD_READ), &v, 1U);
    return v;
}

static void write_raw(wd_ds1302_t *dev, uint8_t reg, uint8_t value) {
    transfer(dev, (uint8_t)(reg & (uint8_t)~CMD_READ), &value, 1U);
}

void wd_ds1302_write_reg(wd_ds1302_t *dev, uint8_t reg, uint8_t value) {
    write_raw(dev, WD_DS1302_REG_WP, 0U);
    write_raw(dev, reg, value);
    if (reg != WD_DS1302_REG_WP) {
        write_raw(dev, WD_DS1302_REG_WP, WP_ON);
    }
}

int32_t wd_ds1302_initialize(wd_ds1302_t *dev) {
    uint8_t sec;
    uint8_t hour;

    if (dev == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    (void)wd_gpio_config(dev->Ce, WD_GPIO_OUTPUT_PP_PULL_NONE);
    (void)wd_gpio_config(dev->Sclk, WD_GPIO_OUTPUT_PP_PULL_NONE);
    wd_gpio_write(dev->Ce, WD_GPIO_CLEAR);
    io_input(dev);
    write_raw(dev, WD_DS1302_REG_WP, WP_ON);
    if (wd_ds1302_read_reg(dev, WD_DS1302_REG_WP) != WP_ON) {
        return WD_CODE_ERROR; /* chip missing (I/O pulled down reads 0) */
    }
    sec = wd_ds1302_read_reg(dev, WD_DS1302_REG_SECONDS);
    if ((sec & SECONDS_CH) != 0U) {
        wd_ds1302_write_reg(dev, WD_DS1302_REG_SECONDS, (uint8_t)(sec & (uint8_t)~SECONDS_CH)); /* oscillator on */
    }
    hour = wd_ds1302_read_reg(dev, WD_DS1302_REG_HOURS);
    if ((hour & HOURS_12H) != 0U) { /* 12 h -> 24 h */
        uint32_t h = from_bcd((uint8_t)(hour & 0x1FU)) % 12U;

        if ((hour & 0x20U) != 0U) {
            h += 12U;
        }
        wd_ds1302_write_reg(dev, WD_DS1302_REG_HOURS, to_bcd(h));
    }
    return WD_CODE_OK;
}

int32_t wd_ds1302_get_time(wd_ds1302_t *dev, struct tm *t) {
    uint8_t r[8];

    if ((dev == NULL) || (t == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    transfer(dev, (uint8_t)(CMD_BURST | CMD_READ), r, sizeof(r));
    if ((r[0] & SECONDS_CH) != 0U) {
        return WD_CODE_ERROR; /* clock halted : time not valid */
    }
    memset(t, 0, sizeof(*t));
    t->tm_sec = (int)from_bcd((uint8_t)(r[0] & 0x7FU));
    t->tm_min = (int)from_bcd((uint8_t)(r[1] & 0x7FU));
    t->tm_hour = (int)from_bcd((uint8_t)(r[2] & 0x3FU));
    t->tm_mday = (int)from_bcd((uint8_t)(r[3] & 0x3FU));
    t->tm_mon = (int)from_bcd((uint8_t)(r[4] & 0x1FU)) - 1;
    t->tm_wday = (int)(r[5] & 0x07U) - 1;
    t->tm_year = (int)from_bcd(r[6]) + 100;
    t->tm_isdst = -1;
    return WD_CODE_OK;
}

int32_t wd_ds1302_set_time(wd_ds1302_t *dev, const struct tm *t) {
    uint8_t r[8];

    if ((dev == NULL) || (t == NULL) || (t->tm_year < 100) || (t->tm_year > 199) || (t->tm_mon < 0) ||
        (t->tm_mon > 11) || (t->tm_mday < 1) || (t->tm_mday > 31) || (t->tm_hour < 0) || (t->tm_hour > 23) ||
        (t->tm_min < 0) || (t->tm_min > 59) || (t->tm_sec < 0) || (t->tm_sec > 59) || (t->tm_wday < 0) ||
        (t->tm_wday > 6)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    r[0] = to_bcd((uint32_t)t->tm_sec); /* CH = 0 */
    r[1] = to_bcd((uint32_t)t->tm_min);
    r[2] = to_bcd((uint32_t)t->tm_hour); /* 24 h */
    r[3] = to_bcd((uint32_t)t->tm_mday);
    r[4] = to_bcd((uint32_t)t->tm_mon + 1U);
    r[5] = (uint8_t)(t->tm_wday + 1);
    r[6] = to_bcd((uint32_t)t->tm_year - 100U);
    r[7] = WP_ON; /* write protect again at the end of the burst */
    write_raw(dev, WD_DS1302_REG_WP, 0U);
    transfer(dev, CMD_BURST, r, sizeof(r));
    return WD_CODE_OK;
}

int32_t wd_ds1302_read_ram(wd_ds1302_t *dev, uint32_t idx, uint8_t *data, uint32_t len) {
    if ((dev == NULL) || (data == NULL) || (idx >= WD_DS1302_RAM_SIZE) || (len > (WD_DS1302_RAM_SIZE - idx))) {
        return WD_CODE_ERROR_PARAMETER;
    }
    for (uint32_t i = 0U; i < len; i++) {
        data[i] = wd_ds1302_read_reg(dev, (uint8_t)(CMD_RAM + ((idx + i) << 1)));
    }
    return WD_CODE_OK;
}

int32_t wd_ds1302_write_ram(wd_ds1302_t *dev, uint32_t idx, const uint8_t *data, uint32_t len) {
    if ((dev == NULL) || (data == NULL) || (idx >= WD_DS1302_RAM_SIZE) || (len > (WD_DS1302_RAM_SIZE - idx))) {
        return WD_CODE_ERROR_PARAMETER;
    }
    write_raw(dev, WD_DS1302_REG_WP, 0U);
    for (uint32_t i = 0U; i < len; i++) {
        write_raw(dev, (uint8_t)(CMD_RAM + ((idx + i) << 1)), data[i]);
    }
    write_raw(dev, WD_DS1302_REG_WP, WP_ON);
    return WD_CODE_OK;
}

#endif /* RTE_COMPONENT_EXT_RTC_DS1302 */
