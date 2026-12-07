/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_ad9837.c : AD9837 DDS waveform generator - chip driver (3.0.0, from _wd_ad9837_all.c)
 *
 *  Control register (D15..D14 = 00) : B28 (D13), HLB (D12), FSEL (D11), PSEL (D10), RESET (D8),
 *  SLEEP1 (D7), SLEEP12 (D6), OPBITEN (D5), DIV2 (D3), MODE (D1).
 *  FREQ0 / FREQ1 : D15..D14 = 01 / 10, 14 data bits per write (B28 = 1 : LSB word then MSB word).
 *  PHASE0 / PHASE1 : D15..D13 = 110 / 111, 12 data bits.
 */

#include "_wd_ad9837.h"

#if (RTE_COMPONENT_DDS)

#define REG_B28     (1U << 13)
#define REG_FSEL    (1U << 11)
#define REG_PSEL    (1U << 10)
#define REG_RESET   (1U << 8)
#define REG_SLEEP12 (1U << 6)
#define REG_OPBITEN (1U << 5)
#define REG_DIV2    (1U << 3)
#define REG_MODE    (1U << 1)

static void ad9837_write(wd_ad9837_t *dev, uint16_t data) {
    uint8_t tx[2];

    tx[0] = (uint8_t)(data >> 8);
    tx[1] = (uint8_t)(data & 0xFFU);
    (void)wd_softspi_send(dev->Spi, tx, 2U);
}

int32_t wd_ad9837_initialize(wd_ad9837_t *dev, fpu_t mclk) {
    if ((dev == NULL) || (dev->Spi == NULL)) {
        return WD_CODE_ERROR;
    }
    (void)wd_softspi_power_control(dev->Spi, WD_POWER_OFF);
    if ((wd_softspi_initialize(dev->Spi, NULL) != WD_CODE_OK) ||
        (wd_softspi_power_control(dev->Spi, WD_POWER_FULL) != WD_CODE_OK) ||
        (wd_softspi_control(dev->Spi,
                            WD_SPI_SOFT_MODE_MASTER | WD_SPI_SOFT_DATA_BITS(8) | WD_SPI_SOFT_CPOL1_CPHA0 |
                                WD_SPI_SOFT_MSB_LSB | WD_SPI_SOFT_SS_MASTER_HW_OUTPUT,
                            RTE_COMPONENT_DDS_AD9837_SPI_BAUDRATE) != WD_CODE_OK) ||
        (wd_softspi_control(dev->Spi, WD_SPI_SOFT_SET_DEFAULT_TX_VALUE, 0xCC) != WD_CODE_OK)) {
        WD_LOG_ERROR("AD9837 %s : soft SPI init failed", dev->Spi->Name);
        return WD_CODE_ERROR;
    }
    dev->MCLK = mclk;
    wd_ad9837_reset(dev);
    wd_ad9837_set_wave(dev, WD_AD9837_SINE);
    wd_ad9837_select(dev, WD_AD9837_REG0, WD_AD9837_REG0);
    wd_ad9837_output(dev, false);
    return WD_CODE_OK;
}

/* reset pulse with the output asleep, both frequency / phase registers 0, 28-bit writes */
void wd_ad9837_reset(wd_ad9837_t *dev) {
    dev->Control = (uint16_t)(REG_RESET | REG_SLEEP12);
    ad9837_write(dev, dev->Control);
    wd_time_wait_ms(10);
    dev->Control |= REG_B28;
    ad9837_write(dev, dev->Control);
    wd_ad9837_write_freq(dev, WD_AD9837_REG0, 0U);
    wd_ad9837_write_freq(dev, WD_AD9837_REG1, 0U);
    wd_ad9837_write_phase(dev, WD_AD9837_REG0, 0.0f);
    wd_ad9837_write_phase(dev, WD_AD9837_REG1, 0.0f);
    dev->Control &= (uint16_t)~REG_RESET;
    ad9837_write(dev, dev->Control);
    wd_time_wait_ms(1);
}

void wd_ad9837_output(wd_ad9837_t *dev, bool on) {
    if (on) {
        dev->Control &= (uint16_t)~REG_SLEEP12;
    } else {
        dev->Control |= REG_SLEEP12;
    }
    ad9837_write(dev, dev->Control);
}

void wd_ad9837_set_wave(wd_ad9837_t *dev, wd_ad9837_wave_t wave) {
    dev->Control &= (uint16_t)~(REG_OPBITEN | REG_DIV2 | REG_MODE);
    switch (wave) {
    case WD_AD9837_TRIANGLE:
        dev->Control |= REG_MODE;
        break;
    case WD_AD9837_SQUARE_2:
        dev->Control |= REG_OPBITEN;
        break;
    case WD_AD9837_SQUARE:
        dev->Control |= (REG_OPBITEN | REG_DIV2);
        break;
    case WD_AD9837_SINE:
    default:
        break;
    }
    ad9837_write(dev, dev->Control);
}

void wd_ad9837_set_mclk(wd_ad9837_t *dev, fpu_t mclk) {
    dev->MCLK = mclk;
}

uint32_t wd_ad9837_freq_word(const wd_ad9837_t *dev, fpu_t hz) {
    fpu_t word;

    if ((dev->MCLK <= 0.0f) || (hz <= 0.0f)) {
        return 0U;
    }
    word = hz / (dev->MCLK / WD_AD9837_PHASE_ACC);
    return (word >= (fpu_t)WD_AD9837_WORD_MAX) ? WD_AD9837_WORD_MAX : (uint32_t)word;
}

fpu_t wd_ad9837_word_hz(const wd_ad9837_t *dev, uint32_t word) {
    return (fpu_t)word * (dev->MCLK / WD_AD9837_PHASE_ACC);
}

void wd_ad9837_write_freq(wd_ad9837_t *dev, wd_ad9837_reg_t reg, uint32_t word) {
    uint16_t addr = (reg == WD_AD9837_REG0) ? 0x4000U : 0x8000U;

    if ((dev->Control & REG_B28) == 0U) {
        dev->Control |= REG_B28;
        ad9837_write(dev, dev->Control);
    }
    ad9837_write(dev, (uint16_t)((word & 0x3FFFU) | addr));
    ad9837_write(dev, (uint16_t)(((word >> 14) & 0x3FFFU) | addr));
}

void wd_ad9837_write_phase(wd_ad9837_t *dev, wd_ad9837_reg_t reg, fpu_t degree) {
    uint16_t value = (uint16_t)((uint32_t)(degree * 4096.0f / 360.0f) & 0x0FFFU);

    ad9837_write(dev, (uint16_t)(value | ((reg == WD_AD9837_REG0) ? 0xC000U : 0xE000U)));
}

void wd_ad9837_select(wd_ad9837_t *dev, wd_ad9837_reg_t freq_reg, wd_ad9837_reg_t phase_reg) {
    dev->Control &= (uint16_t)~(REG_FSEL | REG_PSEL);
    if (freq_reg == WD_AD9837_REG1) {
        dev->Control |= REG_FSEL;
    }
    if (phase_reg == WD_AD9837_REG1) {
        dev->Control |= REG_PSEL;
    }
    ad9837_write(dev, dev->Control);
}

#endif /* RTE_COMPONENT_DDS */
