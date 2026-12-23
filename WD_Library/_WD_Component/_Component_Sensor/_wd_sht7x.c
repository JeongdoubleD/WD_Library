/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_sht7x.c : Sensirion SHT7x temperature / humidity - chip driver (4.1.0)
 *
 *  Transmission start : DATA falls while SCK high, SCK low pulse, DATA rises while SCK high.
 *  Byte : 8 bits MSB first on SCK rising edges, then the ACK clock (receiver pulls DATA low).
 *  Measurement : command, sensor pulls DATA low when done, then MSB, LSB (ACK) and CRC (NACK).
 *  CRC-8 x^8 + x^5 + x^4 + 1 over command + data, init 0 (status register default), sent bit reversed.
 */

#include "_wd_sht7x.h"

#if (RTE_COMPONENT_SENSOR_SHT7X)

#define HALF() wd_time_wait_us(RTE_COMPONENT_SENSOR_SHT7X_HALF_CLOCK_US)

static void data_line(const wd_sht7x_t *dev, uint32_t level) { /* open drain : 1 = released (pull-up) */
    if (level != 0U) {
        (void)wd_gpio_config(dev->Data, WD_GPIO_INPUT_PULL_UP);
    } else {
        (void)wd_gpio_config(dev->Data, WD_GPIO_OUTPUT_PP_PULL_NONE);
        wd_gpio_write(dev->Data, WD_GPIO_CLEAR);
    }
}

static uint32_t data_read(const wd_sht7x_t *dev) {
    return (wd_gpio_read(dev->Data) != 0) ? 1U : 0U;
}

static void sck(const wd_sht7x_t *dev, uint32_t level) {
    wd_gpio_write(dev->Sck, (level != 0U) ? WD_GPIO_SET : WD_GPIO_CLEAR);
}

static void transmission_start(const wd_sht7x_t *dev) {
    data_line(dev, 1U);
    sck(dev, 0U);
    HALF();
    sck(dev, 1U);
    HALF();
    data_line(dev, 0U);
    HALF();
    sck(dev, 0U);
    HALF();
    sck(dev, 1U);
    HALF();
    data_line(dev, 1U);
    HALF();
    sck(dev, 0U);
    HALF();
}

static void connection_reset(const wd_sht7x_t *dev) { /* 9 or more SCK with DATA high, then a start */
    data_line(dev, 1U);
    for (uint32_t i = 0U; i < 9U; i++) {
        sck(dev, 1U);
        HALF();
        sck(dev, 0U);
        HALF();
    }
    transmission_start(dev);
}

static bool write_byte(const wd_sht7x_t *dev, uint8_t value) { /* true = ACK */
    bool ack;

    for (uint32_t bit = 0U; bit < 8U; bit++) {
        data_line(dev, ((value << bit) & 0x80U) != 0U ? 1U : 0U);
        HALF();
        sck(dev, 1U);
        HALF();
        sck(dev, 0U);
    }
    data_line(dev, 1U);
    HALF();
    sck(dev, 1U);
    HALF();
    ack = (data_read(dev) == 0U);
    sck(dev, 0U);
    HALF();
    return ack;
}

static uint8_t read_byte(const wd_sht7x_t *dev, bool ack) {
    uint32_t value = 0U;

    data_line(dev, 1U);
    for (uint32_t bit = 0U; bit < 8U; bit++) {
        sck(dev, 1U);
        HALF();
        value = (value << 1) | data_read(dev);
        sck(dev, 0U);
        HALF();
    }
    data_line(dev, ack ? 0U : 1U);
    HALF();
    sck(dev, 1U);
    HALF();
    sck(dev, 0U);
    data_line(dev, 1U);
    HALF();
    return (uint8_t)value;
}

int32_t wd_sht7x_initialize(wd_sht7x_t *dev) {
    if (dev == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    (void)wd_gpio_config(dev->Sck, WD_GPIO_OUTPUT_PP_PULL_NONE);
    sck(dev, 0U);
    wd_time_wait_ms(11U); /* power up */
    connection_reset(dev);
    return WD_CODE_OK;
}

int32_t wd_sht7x_soft_reset(wd_sht7x_t *dev) {
    bool ack;

    if (dev == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    connection_reset(dev);
    ack = write_byte(dev, WD_SHT7X_CMD_SOFT_RESET);
    wd_time_wait_ms(11U);
    return ack ? WD_CODE_OK : WD_CODE_ERROR;
}

int32_t wd_sht7x_read_raw(wd_sht7x_t *dev, uint8_t cmd, uint16_t *raw) {
    uint8_t frame[3];
    uint8_t crc;
    clock_t start;

    if ((dev == NULL) || (raw == NULL) ||
        ((cmd != WD_SHT7X_CMD_TEMPERATURE) && (cmd != WD_SHT7X_CMD_HUMIDITY))) {
        return WD_CODE_ERROR_PARAMETER;
    }
    transmission_start(dev);
    if (!write_byte(dev, cmd)) {
        connection_reset(dev);
        return WD_CODE_ERROR; /* no ACK : sensor missing */
    }
    start = wd_time_get_ms();
    while (data_read(dev) != 0U) { /* DATA low = measurement done */
        if (wd_time_calc_ms(&start) >= (clock_t)RTE_COMPONENT_SENSOR_SHT7X_TIMEOUT_MS) {
            connection_reset(dev);
            return WD_CODE_ERROR_TIMEOUT;
        }
        wd_time_wait_ms(1U);
    }
    frame[0] = cmd;
    frame[1] = read_byte(dev, true);
    frame[2] = read_byte(dev, true);
    crc = read_byte(dev, false);
    if (wd_toolkit_reverse8(wd_toolkit_crc8(frame, sizeof(frame), 0x31U, 0U)) != crc) {
        return WD_CODE_ERROR_CRC;
    }
    *raw = (uint16_t)(((uint16_t)frame[1] << 8) | frame[2]);
    return WD_CODE_OK;
}

fpu_t wd_sht7x_temperature(const wd_sht7x_t *dev, uint16_t raw) {
    return dev->D1 + ((fpu_t)0.01 * (fpu_t)raw);
}

fpu_t wd_sht7x_humidity(uint16_t raw, fpu_t temperature) {
    const fpu_t so = (fpu_t)raw;
    fpu_t linear = (fpu_t)-2.0468 + ((fpu_t)0.0367 * so) + ((fpu_t)-1.5955e-6 * so * so);
    fpu_t rh = ((temperature - (fpu_t)25.0) * ((fpu_t)0.01 + ((fpu_t)0.00008 * so))) + linear;

    if (rh > (fpu_t)100.0) {
        rh = (fpu_t)100.0;
    } else if (rh < (fpu_t)0.0) {
        rh = (fpu_t)0.0;
    }
    return rh;
}

int32_t wd_sht7x_measure(wd_sht7x_t *dev, fpu_t *temperature, fpu_t *humidity) {
    uint16_t raw;
    fpu_t t;
    int32_t ret;

    if ((temperature == NULL) || (humidity == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_sht7x_read_raw(dev, WD_SHT7X_CMD_TEMPERATURE, &raw);
    if (ret != WD_CODE_OK) {
        return ret;
    }
    t = wd_sht7x_temperature(dev, raw);
    ret = wd_sht7x_read_raw(dev, WD_SHT7X_CMD_HUMIDITY, &raw);
    if (ret != WD_CODE_OK) {
        return ret;
    }
    *temperature = t;
    *humidity = wd_sht7x_humidity(raw, t);
    return WD_CODE_OK;
}

#endif /* RTE_COMPONENT_SENSOR_SHT7X */
