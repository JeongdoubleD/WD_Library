/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_ads8361.h : TI ADS8361 dual 16-bit simultaneous sampling ADC (4 inputs) - chip driver (4.1.0)
 *
 *  Serial output A only, on GPIO pins : RD / CONVST (tied), CLOCK, SERIAL DATA A.
 *  The mode pins (M0, M1, A0) are board wiring : this driver reads the mode where serial output A
 *  cycles through the four inputs and every 20-clock frame carries its channel id (old project).
 *      WD_ADS8361_DEFINE(s_gas, RTE_PORT_ADS_CONV, RTE_PORT_ADS_CLK, RTE_PORT_ADS_DOUT_A);
 *      wd_ads8361_initialize(&s_gas);
 *      wd_ads8361_read_cycle(&s_gas, codes, &mask);   // 4 frames ; bit n of mask = channel n received
 *  Codes : two's complement, +-Vref. Channel n : 0 = A0, 1 = B0, 2 = A1, 3 = B1. The first frames after
 *  power up are not valid (old project : read and dropped). What the codes mean is project code.
 *  Board check : not done (4.1.0, rewritten from an earlier product firmware).
 */
#ifndef WD_COMPONENT_WD_ADS8361_H
#define WD_COMPONENT_WD_ADS8361_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"

#if (RTE_COMPONENT_ADC_ADS8361)

#ifndef RTE_COMPONENT_ADC_ADS8361_HALF_CLOCK_US
#define RTE_COMPONENT_ADC_ADS8361_HALF_CLOCK_US 5U /* CLOCK half period (old project) */
#endif

#define WD_ADS8361_CHANNELS 4U

typedef struct {
    uint32_t Conv; /* RD / CONVST (RTE_PORT_xxx) */
    uint32_t Clk;
    uint32_t Dout; /* SERIAL DATA A */
} wd_ads8361_t;

/** @brief static instance : var = wd_ads8361_t, conv / clk / dout = pins */
#define WD_ADS8361_DEFINE(var, conv, clk, dout) static wd_ads8361_t var = {.Conv = (conv), .Clk = (clk), .Dout = (dout)}

int32_t wd_ads8361_initialize(wd_ads8361_t *dev);
int32_t wd_ads8361_read_frame(wd_ads8361_t *dev, uint8_t *channel, int16_t *code);   /* one 20-clock frame */
int32_t wd_ads8361_read_cycle(wd_ads8361_t *dev, int16_t code[WD_ADS8361_CHANNELS], uint8_t *mask);

#endif /* RTE_COMPONENT_ADC_ADS8361 */

#if defined(__cplusplus)
}
#endif
#endif /* WD_COMPONENT_WD_ADS8361_H */
