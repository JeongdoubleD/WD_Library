/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_adc161s626.h : TI ADC161S626 16-bit differential SAR ADC - chip driver (4.1.0)
 *
 *  Read only serial (CS, SCLK, DOUT) on a soft SPI instance of its own :
 *      WD_ADC161S626_DEFINE(s_rtd, "RTD ADC", RTE_PORT_ADC_CS, RTE_PORT_ADC_SCLK, RTE_PORT_ADC_DOUT, 2.5f);
 *      wd_adc161s626_initialize(&s_rtd);
 *      wd_adc161s626_read_volt(&s_rtd, 20U, &v);       // average of 20 conversions
 *  Result : two's complement, +-Vref full scale. Vref is a board fact (DEFINE). What the voltage means
 *  (RTD bridge, reference resistor ...) is project code ; wd_toolkit_rtd_temperature() converts a PT100 / PT1000.
 *  Board check : not done (4.1.0, rewritten from an earlier product firmware).
 */
#ifndef WD_COMPONENT_WD_ADC161S626_H
#define WD_COMPONENT_WD_ADC161S626_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#include "_wd_softspi.h"

#if (RTE_COMPONENT_ADC_ADC161S626)

#ifndef RTE_COMPONENT_ADC_ADC161S626_SPI_BAUDRATE
#define RTE_COMPONENT_ADC_ADC161S626_SPI_BAUDRATE 1000000U /* SCLK (soft SPI) */
#endif

typedef struct {
    wd_softspi_resources_t *Spi;
    fpu_t Vref; /* [V] */
} wd_adc161s626_t;

/** @brief static instance : var, name = log name, cs / sclk / dout = pins, vref = [V] */
#define WD_ADC161S626_DEFINE(var, name, cs, sclk, dout, vref)                                       \
    static wd_softspi_info_t var##_spi_info;                                                       \
    static wd_softspi_resources_t var##_spi = {                                                    \
        .This = (void *)&var##_spi,                                                                \
        .Name = (name),                                                                            \
        .Info = &var##_spi_info,                                                                   \
        .IO = {.CS = (cs), .CLK = (sclk), .MOSI = 0U, .MISO = (dout)},                             \
        .Baudrate = RTE_COMPONENT_ADC_ADC161S626_SPI_BAUDRATE,                                     \
        .Mode = WD_DRIVER_SPI_SOFT_MODE_0,                                                         \
    };                                                                                             \
    static wd_adc161s626_t var = {.Spi = &var##_spi, .Vref = (fpu_t)(vref)}

int32_t wd_adc161s626_initialize(wd_adc161s626_t *dev);
int32_t wd_adc161s626_read(wd_adc161s626_t *dev, int16_t *code);                        /* one conversion */
int32_t wd_adc161s626_read_volt(wd_adc161s626_t *dev, uint32_t samples, fpu_t *volt); /* mean of 'samples' */

#endif /* RTE_COMPONENT_ADC_ADC161S626 */

#if defined(__cplusplus)
}
#endif
#endif /* WD_COMPONENT_WD_ADC161S626_H */
