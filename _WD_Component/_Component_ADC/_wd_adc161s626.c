/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_adc161s626.c : TI ADC161S626 16-bit differential SAR ADC - chip driver (4.1.0)
 *
 *  CS low starts the conversion ; 24 SCLK : 2 leading bits, then 16 data bits MSB first, two's complement.
 */

#include "_wd_adc161s626.h"

#if (RTE_COMPONENT_ADC_ADC161S626)

int32_t wd_adc161s626_initialize(wd_adc161s626_t *dev) {
    if ((dev == NULL) || (dev->Spi == NULL) || (dev->Vref <= (fpu_t)0.0)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    if (wd_softspi_initialize(dev->Spi, NULL) != WD_CODE_OK) {
        return WD_CODE_ERROR;
    }
    return wd_softspi_power_control(dev->Spi, WD_POWER_FULL); /* CS high, SCLK idle low */
}

int32_t wd_adc161s626_read(wd_adc161s626_t *dev, int16_t *code) {
    uint8_t rx[3];
    uint32_t frame;
    int32_t ret;

    if ((dev == NULL) || (code == NULL)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    ret = wd_softspi_receive(dev->Spi, rx, sizeof(rx));
    if (ret != WD_CODE_OK) {
        return ret;
    }
    frame = ((uint32_t)rx[0] << 16) | ((uint32_t)rx[1] << 8) | rx[2];
    *code = (int16_t)(uint16_t)((frame >> 6) & 0xFFFFU); /* bits 21 .. 6 of the 24 clocked */
    return WD_CODE_OK;
}

int32_t wd_adc161s626_read_volt(wd_adc161s626_t *dev, uint32_t samples, fpu_t *volt) {
    int32_t sum = 0;
    int16_t code;
    int32_t ret;

    if ((volt == NULL) || (samples == 0U) || (samples > 1024U)) {
        return WD_CODE_ERROR_PARAMETER;
    }
    for (uint32_t i = 0U; i < samples; i++) {
        ret = wd_adc161s626_read(dev, &code);
        if (ret != WD_CODE_OK) {
            return ret;
        }
        sum += code;
    }
    *volt = ((fpu_t)sum / (fpu_t)samples) * dev->Vref / (fpu_t)32768.0;
    return WD_CODE_OK;
}

#endif /* RTE_COMPONENT_ADC_ADC161S626 */
