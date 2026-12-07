/* SPDX-License-Identifier: MIT AND BSD-3-Clause
 * Copyright (c) 2025-2026 DoubleD
 * Portions Copyright 2020(c) Analog Devices, Inc. (no-OS ad713x driver, BSD-3-Clause)
 */
/*
 * _wd_ad4134.h : AD4134 24-bit ADC - chip driver + data capture (3.1.0, 3.0.0 : _wd_ad4134.h)
 *
 *  AD4134 = AD7134 : same chip under a new name (function 100 % the same). Boards / products with an AD7134 use
 *  this driver as it is. The chip code comes from the ADI no-OS "ad713x" driver (internal ad713x_xxx names kept
 *  for the source); the AD7132 / AD7136 parts of that driver were removed (3.1.0).
 *
 *  Chip    : registers through soft SPI (RTE_PORT_SW_SPI_ADC_CS / SCLK / MOSI / MISO), ODR, digital filter,
 *            phase delay.
 *  Capture : each DOUTx goes to a SPI slave (DCLK = SCK, ODR frame = NSS) received by circular DMA into a
 *            buffer of the application. Half / full buffer events go to the application callback.
 *            The application decides what to do with the samples (sampling policy, analysis = project code).
 *
 *  Board (wd_board.h), per channel n = 0 .. RTE_COMPONENT_ADC_AD4134_CHANNELS - 1 :
 *      RTE_COMPONENT_ADC_AD4134_CHn_HANDLE    data SPI handle (CubeMX : slave, RX DMA)
 *      RTE_COMPONENT_ADC_AD4134_CHn_SCK_PORT  SCK pin of that SPI (GPIOx) for the synchronized start,
 *      RTE_COMPONENT_ADC_AD4134_CHn_SCK_PIN   pin number 0..15     (port NULL : start not synchronized)
 *
 *  The project owns the HAL SPI callbacks and calls (Template _hal_callbacks.c) :
 *      HAL_SPI_RxHalfCpltCallback -> wd_ad4134_spi_rx_half_handler(hspi)
 *      HAL_SPI_RxCpltCallback     -> wd_ad4134_spi_rx_cplt_handler(hspi)
 *      HAL_SPI_ErrorCallback      -> wd_ad4134_spi_error_handler(hspi)
 */

#ifndef WD_COMPONENT_WD_AD4134_H
#define WD_COMPONENT_WD_AD4134_H

#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#include "_wd_softspi.h"

#if (RTE_COMPONENT_ADC_AD4134) /* module switched off : header is empty */

#ifndef RTE_COMPONENT_ADC_AD4134_CHANNELS
#define RTE_COMPONENT_ADC_AD4134_CHANNELS 3 /* captured DOUT channels, 1 .. 4 */
#endif
#ifndef RTE_COMPONENT_ADC_AD4134_SPI_BAUDRATE
#define RTE_COMPONENT_ADC_AD4134_SPI_BAUDRATE 10000000U /* register soft SPI */
#endif
#define WD_AD4134_CHANNELS    ((uint32_t)(RTE_COMPONENT_ADC_AD4134_CHANNELS))
#define WD_AD4134_SAMPLE_SIZE 3U /* bytes per sample (24 bit, MSB first) */

#if (RTE_COMPONENT_ADC_AD4134_CHANNELS < 1) || (RTE_COMPONENT_ADC_AD4134_CHANNELS > 4)
#error "RTE_COMPONENT_ADC_AD4134_CHANNELS : 1 .. 4"
#endif
#if !defined(RTE_COMPONENT_ADC_AD4134_CH0_HANDLE)
#error "RTE_COMPONENT_ADC_AD4134 : define RTE_COMPONENT_ADC_AD4134_CHn_HANDLE / _SCK_PORT / _SCK_PIN in wd_board.h"
#endif


typedef enum {
    WD_AD4134_FILTER_FIR = 0, /* wideband FIR (fir_narrow : 0.108 x ODR band instead of 0.433 x ODR) */
    WD_AD4134_FILTER_SINC3 = 1,
    WD_AD4134_FILTER_SINC6 = 2,
} wd_ad4134_filter_t;

/** @brief data event : ch = 0 .. channels-1, dir = WD_DIR_HALF (first half filled) / WD_DIR_FULL (second half). Interrupt context */
typedef void (*wd_ad4134_data_fn_t)(uint32_t ch, uint32_t dir);
/** @brief error event : WD_SPI_SOFT_EVENT_DATA_LOST (overrun) / _MODE_FAULT. Interrupt context */
typedef void (*wd_ad4134_error_fn_t)(uint32_t ch, uint32_t event);

/* ----------------------------------------------------------------------------- chip */
/** @brief Register SPI + data SPIs (slave) + chip init (FIR, no phase delay, DCLK 48 MHz, ODR 0). Once */
int32_t wd_ad4134_initialize(void);
int32_t wd_ad4134_reinitialize(void); /* data SPIs back to the initial state + chip init again */
int32_t wd_ad4134_set_odr(fpu_t sps);   /* output data rate [Hz], 0 : stop */
int32_t wd_ad4134_get_odr(fpu_t *sps);  /* NULL : read back only (log) */
int32_t wd_ad4134_set_filter(uint32_t ch, wd_ad4134_filter_t filter, uint32_t fir_narrow);
int32_t wd_ad4134_set_phase_delay(uint32_t ch, uint32_t clocks); /* 0 / 1 / 2 MCLK */
int32_t wd_ad4134_reg_read(uint8_t reg, uint8_t *data);
int32_t wd_ad4134_reg_write(uint8_t reg, uint8_t data);
void wd_ad4134_print_id(void); /* id / status registers to the debug log */

/* ----------------------------------------------------------------------------- capture */
/**
 * @brief Start circular DMA receive on every channel, synchronized (see header).
 * @param buf   one buffer per channel, bytes each (even; with D-Cache : WD_CONF_DMA_ALIGNMENT_SIZE aligned address and size,
 *              placed with WD_SECTION_DMA)
 * @param bytes buffer size per channel, max 65535
 */
int32_t wd_ad4134_capture_start(uint8_t *const buf[WD_AD4134_CHANNELS], uint32_t bytes,
                                wd_ad4134_data_fn_t on_data, wd_ad4134_error_fn_t on_error);
void wd_ad4134_capture_abort(void);              /* stop the DMA receives */
void wd_ad4134_capture_stop(void);               /* abort + data SPIs back to the initial state */
void wd_ad4134_capture_stop_channel(uint32_t ch); /* interrupt safe : DMA + SPI of one channel off */
uint32_t wd_ad4134_capture_dma_remaining(uint32_t ch); /* DMA counter (bytes left until the buffer end) */

/** @brief 24-bit two's complement sample (MSB first) -> int32 */
static inline int32_t wd_ad4134_sample(const uint8_t *p) {
    return (int32_t)(((p[0] & 0x80U) ? 0xFF000000UL : 0UL) | ((uint32_t)p[0] << 16) |
                     ((uint32_t)p[1] << 8) | (uint32_t)p[2]);
}

/* HAL SPI callback handlers (project callbacks call these; other SPI handles are ignored) */
void wd_ad4134_spi_rx_half_handler(SPI_HandleTypeDef *hspi);
void wd_ad4134_spi_rx_cplt_handler(SPI_HandleTypeDef *hspi);
void wd_ad4134_spi_error_handler(SPI_HandleTypeDef *hspi);

#endif /* RTE_COMPONENT_ADC_AD4134 */

#if defined(__cplusplus)
}
#endif

#endif /* WD_COMPONENT_WD_AD4134_H */
