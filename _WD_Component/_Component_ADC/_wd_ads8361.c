/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_ads8361.c : TI ADS8361 - chip driver (4.1.0)
 *
 *  Frame = 20 CLOCK : RD / CONVST high during the first 2 clocks starts the next conversion.
 *  Bits (first clocked first) : 1 leading, 2 channel id, 16 data MSB first, 1 trailing.
 *  The data bit is read half a period after the rising edge (old project timing).
 */

#include "_wd_ads8361.h"

#if (RTE_COMPONENT_ADC_ADS8361)

#define HALF()       wd_time_wait_us(RTE_COMPONENT_ADC_ADS8361_HALF_CLOCK_US)
#define FRAME_CLOCKS 20U

int32_t wd_ads8361_initialize(wd_ads8361_t *dev) {
    if (dev == NULL) {
        return WD_CODE_ERROR_PARAMETER;
    }
    (void)wd_gpio_config(dev->Conv, WD_GPIO_OUTPUT_PP_PULL_NONE);
    (void)wd_gpio_config(dev->Clk, WD_GPIO_OUTPUT_PP_PULL_NONE);
    (void)wd_gpio_config(dev->Dout, WD_GPIO_INPUT_PULL_NONE);
    wd_gpio_write(dev->Clk, WD_GPIO_CLEAR);
    wd_gpio_write(dev->Conv, WD_GPIO_CLEAR);
    wd_time_wait_us(100U);
    return WD_CODE_OK;
}

int32_t wd_ads8361_read_frame(wd_ads8361_t *dev, uint8_t *channel, int16_t *code) {
    uint32_t frame = 0U;

    if ((dev == NULL) || (channel == NULL) || (code == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    for (uint32_t clk = 0U; clk < FRAME_CLOCKS; clk++) {
        wd_gpio_write(dev->Conv, (clk < 2U) ? WD_GPIO_SET : WD_GPIO_CLEAR);
        wd_gpio_write(dev->Clk, WD_GPIO_SET);
        HALF();
        frame = (frame << 1) | ((wd_gpio_read(dev->Dout) != 0) ? 1U : 0U);
        wd_gpio_write(dev->Clk, WD_GPIO_CLEAR);
        HALF();
    }
    *channel = (uint8_t)((frame >> 17) & 0x03U);
    *code = (int16_t)(uint16_t)((frame >> 1) & 0xFFFFU);
    return WD_CODE_OK;
}

int32_t wd_ads8361_read_cycle(wd_ads8361_t *dev, int16_t code[WD_ADS8361_CHANNELS], uint8_t *mask) {
    uint8_t ch;
    int16_t v;

    if ((code == NULL) || (mask == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    *mask = 0U;
    for (uint32_t i = 0U; i < WD_ADS8361_CHANNELS; i++) {
        int32_t ret = wd_ads8361_read_frame(dev, &ch, &v);

        if (ret != WD_CODE_OK) {
            return ret;
        }
        code[ch] = v;
        *mask = (uint8_t)(*mask | (1U << ch));
    }
    return (*mask == 0x0FU) ? WD_CODE_OK : WD_CODE_ERROR; /* a channel twice : mode pins / sync */
}

#endif /* RTE_COMPONENT_ADC_ADS8361 */
