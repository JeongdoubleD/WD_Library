/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_ad9837.h : AD9837 DDS waveform generator - chip driver (3.0.0)
 *
 *  One instance per chip (any number), on the soft SPI bus RTE_PORT_SW_SPI_SCLK / _MOSI with its own CS pin :
 *      WD_AD9837_DEFINE(s_dds_main, "DDS main", RTE_PORT_SW_SPI_DDS_CS);
 *      wd_ad9837_initialize(&s_dds_main, 16000000.0f);
 *  The chip is write-only : the driver keeps a shadow of the control register.
 *  Output frequency = word x MCLK / 2^28 : the MCLK the chip receives is a board fact (crystal, timer PWM,
 *  another DDS ...) given with wd_ad9837_set_mclk(). How MCLK and the waveform are operated is project code.
 */

#ifndef WD_COMPONENT_WD_AD9837_H
#define WD_COMPONENT_WD_AD9837_H

#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#include "_wd_softspi.h"

#if (RTE_COMPONENT_DDS) /* module switched off : header is empty */

#ifndef RTE_COMPONENT_DDS_AD9837_SPI_BAUDRATE
#define RTE_COMPONENT_DDS_AD9837_SPI_BAUDRATE 20000000U /* soft SPI */
#endif
#define WD_AD9837_PHASE_ACC 268435456.0f /* 2^28 */
#define WD_AD9837_MCLK_MAX  16000000.0f
#define WD_AD9837_WORD_MAX  (268435456UL - 1UL)

typedef enum {
    WD_AD9837_SINE = 0,
    WD_AD9837_TRIANGLE,
    WD_AD9837_SQUARE,   /* MSB of the DAC data : square at the output frequency */
    WD_AD9837_SQUARE_2, /* square at half the output frequency */
} wd_ad9837_wave_t;

typedef enum { WD_AD9837_REG0 = 0, WD_AD9837_REG1 = 1 } wd_ad9837_reg_t;

typedef struct {
    wd_softspi_resources_t *Spi; /* soft SPI of this chip (WD_AD9837_DEFINE) */
    uint16_t Control;            /* shadow of the control register */
    fpu_t MCLK;                  /* Hz, wd_ad9837_set_mclk */
} wd_ad9837_t;

/** @brief static instance : var = wd_ad9837_t, name = log name, cs = CS pin (RTE_PORT_xxx) */
#define WD_AD9837_DEFINE(var, name, cs)                                                            \
    static wd_softspi_info_t var##_spi_info;                                                       \
    static wd_softspi_resources_t var##_spi = {                                                    \
        .This = (void *)&var##_spi,                                                                \
        .Name = (name),                                                                            \
        .Info = &var##_spi_info,                                                                   \
        .IO = {.CS = (cs), .CLK = RTE_PORT_SW_SPI_SCLK, .MOSI = RTE_PORT_SW_SPI_MOSI, .MISO = 0U},   \
        .Baudrate = 40000000U,                                                                     \
        .Mode = WD_DRIVER_SPI_SOFT_MODE_2,                                                         \
    };                                                                                             \
    static wd_ad9837_t var = {.Spi = &var##_spi, .Control = 0U, .MCLK = 0.0f}

/**
 * @brief Soft SPI + chip reset : FREQ0 / PHASE0 selected, 28-bit writes, sine, output off (sleep), registers 0.
 * @param mclk MCLK at the chip [Hz]
 */
int32_t wd_ad9837_initialize(wd_ad9837_t *dev, fpu_t mclk);
void wd_ad9837_reset(wd_ad9837_t *dev);                         /* reset pulse : registers 0, sine, FREQ0 / PHASE0, output asleep */
void wd_ad9837_output(wd_ad9837_t *dev, bool on);               /* DAC on / sleep */
void wd_ad9837_set_wave(wd_ad9837_t *dev, wd_ad9837_wave_t wave);
void wd_ad9837_set_mclk(wd_ad9837_t *dev, fpu_t mclk);          /* value used for the frequency words */
uint32_t wd_ad9837_freq_word(const wd_ad9837_t *dev, fpu_t hz); /* hz / (MCLK / 2^28), limited to 28 bits */
fpu_t wd_ad9837_word_hz(const wd_ad9837_t *dev, uint32_t word); /* frequency of a word */
void wd_ad9837_write_freq(wd_ad9837_t *dev, wd_ad9837_reg_t reg, uint32_t word);
void wd_ad9837_write_phase(wd_ad9837_t *dev, wd_ad9837_reg_t reg, fpu_t degree); /* 0 .. 360 */
void wd_ad9837_select(wd_ad9837_t *dev, wd_ad9837_reg_t freq_reg, wd_ad9837_reg_t phase_reg);

#endif /* RTE_COMPONENT_DDS */

#if defined(__cplusplus)
}
#endif

#endif /* WD_COMPONENT_WD_AD9837_H */
