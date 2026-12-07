/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_uart.h : UART channels on HAL UART handles (USART, UART, LPUART) - 3.0.0
 *
 *  A channel = one HAL UART handle + a receive ring buffer (interrupt receive, one byte at a time).
 *  Any number of channels (up to WD_CONF_UART_MAX), on any UART instance the board chooses.
 *
 *  The project owns the HAL UART callbacks and forwards them (Template _hal_callbacks.c) :
 *      void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) { wd_uart_rx_cplt_handler(huart); }
 *      void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)  { wd_uart_error_handler(huart); }
 *
 *  Console : wd_uart_console_open() opens RTE_PLATFORM_CONSOLE_UART_HANDLE (wd_board.h) and registers it
 *  as core console output / input (wd_print_register_output / _input).
 *  A service on the console UART (Net_Serial) takes the received bytes with wd_uart_console_input(false) :
 *  the console then only prints (one channel per UART, the service reads wd_uart_console).
 */

#ifndef WD_PLATFORM_WD_UART_H
#define WD_PLATFORM_WD_UART_H

#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#include "_wd_ringbuf.h"

#if (RTE_PLATFORM_UART) /* module switched off : header is empty */

#ifndef WD_CONF_UART_MAX
#define WD_CONF_UART_MAX 4U /* channels open at the same time */
#endif
#ifndef WD_CONF_CONSOLE_RX_SIZE
#define WD_CONF_CONSOLE_RX_SIZE 1024U /* console receive ring (bytes) */
#endif
#ifndef WD_CONF_UART_TX_TIMEOUT_LOOPS
#define WD_CONF_UART_TX_TIMEOUT_LOOPS 10000U /* wd_uart_putc : TXE wait limit (busy loops) */
#endif

typedef struct {
    UART_HandleTypeDef *Handle; /* HAL handle (CubeMX) */
    wd_ringbuf_t Rx;            /* receive ring (oldest byte dropped when full) */
    volatile uint32_t Overflow; /* bytes dropped because the ring was full */
    volatile uint32_t Errors;   /* HAL UART error callbacks (overrun, framing, noise, parity) */
    volatile uint8_t Paused;    /* 1 : interrupt receive stopped (wd_uart_rx_pause) */
} wd_uart_t;

/* ----------------------------------------------------------------------------- channel */
/** @brief Open a channel : ring buffer + interrupt receive. @return WD_CODE_OK, WD_CODE_ERROR (argument / table full / HAL) */
int32_t wd_uart_open(wd_uart_t *uart, UART_HandleTypeDef *handle, uint8_t *rx_buf, uint16_t rx_size);
/** @brief Stop receiving and remove the channel from the handler table */
void wd_uart_close(wd_uart_t *uart);
/** @brief Channel opened on this handle, NULL when none */
wd_uart_t *wd_uart_find(const UART_HandleTypeDef *handle);

/** @brief Stop the interrupt receive (another user takes the UART for a while, e.g. Y-modem DMA download) */
void wd_uart_rx_pause(wd_uart_t *uart);
/** @brief Clear the ring and restart the interrupt receive */
void wd_uart_rx_resume(wd_uart_t *uart);

uint16_t wd_uart_rx_size(const wd_uart_t *uart);                      /* bytes in the ring */
int32_t wd_uart_getc(wd_uart_t *uart);                                /* next byte, -1 when empty */
uint16_t wd_uart_read(wd_uart_t *uart, uint8_t *dst, uint16_t max);   /* up to max bytes, returns count */
void wd_uart_rx_clear(wd_uart_t *uart);

/** @brief Transmit by polling TXE (no HAL lock : usable while a HAL receive is running) */
void wd_uart_putc(wd_uart_t *uart, uint8_t ch);
void wd_uart_write(wd_uart_t *uart, const void *data, uint32_t size);
void wd_uart_puts(wd_uart_t *uart, const char *str);
/** @brief Transmit with the HAL TX DMA (CubeMX TX DMA needed). @return WD_CODE_OK / WD_CODE_ERROR (busy, HAL) */
int32_t wd_uart_write_dma(wd_uart_t *uart, const void *data, uint16_t size);

/* ----------------------------------------------------------------------------- HAL callback handlers */
/** @brief Call from HAL_UART_RxCpltCallback (ignored for handles without an open channel) */
void wd_uart_rx_cplt_handler(UART_HandleTypeDef *handle);
/** @brief Call from HAL_UART_ErrorCallback : clears the error flags and restarts the receive */
void wd_uart_error_handler(UART_HandleTypeDef *handle);

/* ----------------------------------------------------------------------------- console */
#if defined(RTE_PLATFORM_CONSOLE_UART_HANDLE)
extern wd_uart_t wd_uart_console;
/** @brief Open RTE_PLATFORM_CONSOLE_UART_HANDLE as console (core console output + input). @return WD_CODE_OK / WD_CODE_ERROR */
int32_t wd_uart_console_open(void);
/** @brief Console input on / off. Off : received bytes stay in wd_uart_console for the service sharing the UART
 *         (Net_Serial), the console only prints. Default : on */
void wd_uart_console_input(bool enable);
#endif

#endif /* RTE_PLATFORM_UART */

#if defined(__cplusplus)
}
#endif

#endif /* WD_PLATFORM_WD_UART_H */
