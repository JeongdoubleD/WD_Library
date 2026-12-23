/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_opcr1.c : Alphasense OPC-R1 optical particle counter (SPI) - chip driver (4.1.0)
 *
 *  Command : one byte in its own CS frame ; the sensor answers 0xF3 when ready (else busy : retry after 11 ms).
 *  Reply : CS low, one byte per command-byte clocked out, CS high. MOSI set before the rising edge,
 *  MISO read half a period after it (old project timing).
 *  PM / histogram replies end with a CRC16-Modbus, low byte first ; floats are IEEE 754 little endian.
 */

#include "_wd_opcr1.h"

#if (RTE_COMPONENT_SENSOR_OPCR1)

#define HALF()        wd_time_wait_us(RTE_COMPONENT_SENSOR_OPCR1_HALF_CLOCK_US)
#define READY         0xF3U
#define BUSY_WAIT_MS  11U
#define PM_SIZE       14U
#define HIST_T_OFFSET 40U /* temperature, humidity : uint16 little endian */
#define HIST_RH_OFFSET 42U

static uint8_t shift_byte(const wd_opcr1_t *dev, uint8_t out) {
    uint32_t in = 0U;

    for (uint32_t bit = 0U; bit < 8U; bit++) {
        wd_gpio_write(dev->Mosi, ((out << bit) & 0x80U) != 0U ? WD_GPIO_SET : WD_GPIO_CLEAR);
        wd_gpio_write(dev->Sck, WD_GPIO_SET);
        HALF();
        in = (in << 1) | ((wd_gpio_read(dev->Miso) != 0) ? 1U : 0U);
        wd_gpio_write(dev->Sck, WD_GPIO_CLEAR);
        HALF();
    }
    return (uint8_t)in;
}

static uint8_t single(const wd_opcr1_t *dev, uint8_t out) { /* one byte in its own CS frame */
    uint8_t in;

    wd_gpio_write(dev->Cs, WD_GPIO_CLEAR);
    in = shift_byte(dev, out);
    wd_gpio_write(dev->Cs, WD_GPIO_SET);
    wd_gpio_write(dev->Mosi, WD_GPIO_CLEAR);
    return in;
}

static int32_t wait_ready(const wd_opcr1_t *dev, uint8_t cmd) {
    for (uint32_t i = 0U; i < RTE_COMPONENT_SENSOR_OPCR1_READY_TRIES; i++) {
        if (single(dev, cmd) == READY) {
            HALF();
            return WD_CODE_OK;
        }
        wd_time_wait_ms(BUSY_WAIT_MS);
    }
    return WD_CODE_ERROR_BUSY;
}

int32_t wd_opcr1_initialize(wd_opcr1_t *dev) {
    if (dev == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    (void)wd_gpio_config(dev->Cs, WD_GPIO_OUTPUT_PP_PULL_NONE);
    (void)wd_gpio_config(dev->Sck, WD_GPIO_OUTPUT_PP_PULL_NONE);
    (void)wd_gpio_config(dev->Mosi, WD_GPIO_OUTPUT_PP_PULL_NONE);
    (void)wd_gpio_config(dev->Miso, WD_GPIO_INPUT_PULL_NONE);
    wd_gpio_write(dev->Cs, WD_GPIO_SET);
    wd_gpio_write(dev->Sck, WD_GPIO_CLEAR);
    wd_gpio_write(dev->Mosi, WD_GPIO_CLEAR);
    return WD_CODE_OK;
}

static int32_t command_arg(wd_opcr1_t *dev, uint8_t cmd, uint8_t arg) {
    int32_t ret;

    if (dev == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wait_ready(dev, cmd);
    if (ret != WD_CODE_OK) {
        return ret;
    }
    return (single(dev, arg) == cmd) ? WD_CODE_OK : WD_CODE_ERROR; /* the sensor echoes the command */
}

int32_t wd_opcr1_power(wd_opcr1_t *dev, bool on) {
    return command_arg(dev, WD_OPCR1_CMD_POWER, on ? 0x03U : 0x00U);
}

int32_t wd_opcr1_laser_dac(wd_opcr1_t *dev, uint8_t value) {
    return command_arg(dev, WD_OPCR1_CMD_LASER_DAC, value);
}

int32_t wd_opcr1_read(wd_opcr1_t *dev, uint8_t cmd, uint8_t *data, uint32_t len) {
    int32_t ret;

    if ((dev == NULL) || (data == NULL) || (len == 0U)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wait_ready(dev, cmd);
    if (ret != WD_CODE_OK) {
        return ret;
    }
    wd_gpio_write(dev->Cs, WD_GPIO_CLEAR);
    for (uint32_t i = 0U; i < len; i++) {
        data[i] = shift_byte(dev, cmd);
        HALF();
    }
    wd_gpio_write(dev->Cs, WD_GPIO_SET);
    wd_gpio_write(dev->Mosi, WD_GPIO_CLEAR);
    return WD_CODE_OK;
}

static bool crc_ok(const uint8_t *data, uint32_t len) { /* last 2 bytes : CRC16-Modbus, low byte first */
    uint16_t crc = wd_toolkit_crc16_modbus(data, 0U, len - 2U);

    return ((uint8_t)(crc & 0xFFU) == data[len - 2U]) && ((uint8_t)(crc >> 8) == data[len - 1U]);
}

static fpu_t le_float(const uint8_t *p) {
    float f;

    memcpy(&f, p, sizeof(f));
    return (fpu_t)f;
}

int32_t wd_opcr1_read_pm(wd_opcr1_t *dev, fpu_t pm[3]) {
    uint8_t buf[PM_SIZE];
    int32_t ret;

    if (pm == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_opcr1_read(dev, WD_OPCR1_CMD_PM, buf, sizeof(buf));
    if (ret != WD_CODE_OK) {
        return ret;
    }
    if (!crc_ok(buf, sizeof(buf))) {
        return WD_CODE_ERROR_CRC;
    }
    for (uint32_t i = 0U; i < 3U; i++) {
        pm[i] = le_float(&buf[4U * i]);
    }
    return WD_CODE_OK;
}

int32_t wd_opcr1_read_histogram(wd_opcr1_t *dev, uint8_t data[WD_OPCR1_HISTOGRAM_SIZE], fpu_t *temperature,
                                fpu_t *humidity) {
    int32_t ret;

    ret = wd_opcr1_read(dev, WD_OPCR1_CMD_HISTOGRAM, data, WD_OPCR1_HISTOGRAM_SIZE);
    if (ret != WD_CODE_OK) {
        return ret;
    }
    if (!crc_ok(data, WD_OPCR1_HISTOGRAM_SIZE)) {
        return WD_CODE_ERROR_CRC;
    }
    if (temperature != NULL) {
        uint16_t raw = (uint16_t)(data[HIST_T_OFFSET] | ((uint16_t)data[HIST_T_OFFSET + 1U] << 8));

        *temperature = (fpu_t)-45.0 + ((fpu_t)175.0 * (fpu_t)raw / (fpu_t)65535.0);
    }
    if (humidity != NULL) {
        uint16_t raw = (uint16_t)(data[HIST_RH_OFFSET] | ((uint16_t)data[HIST_RH_OFFSET + 1U] << 8));

        *humidity = (fpu_t)100.0 * (fpu_t)raw / (fpu_t)65535.0;
    }
    return WD_CODE_OK;
}

#endif /* RTE_COMPONENT_SENSOR_OPCR1 */
