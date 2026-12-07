/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_uart.c : UART channels on HAL UART handles (3.0.0, replaces _wd_print_hal / _wd_print_serial)
 */

#include "_wd_uart.h"

#if (RTE_PLATFORM_UART) /* module switch */

static wd_uart_t *s_uart_table[WD_CONF_UART_MAX];

/* ----------------------------------------------------------------------------- local */
/* the ring is shared with the receive interrupt : task side updates run with interrupts masked */
static uint32_t uart_lock(void) {
    uint32_t primask = __get_PRIMASK();

    __disable_irq();
    return primask;
}

static void uart_unlock(uint32_t primask) {
    if (primask == 0U) {
        __enable_irq();
    }
}

static void uart_start_receive(wd_uart_t *uart) {
    (void)HAL_UART_Receive_IT(uart->Handle, (uint8_t *)&uart->Rx.temp, 1U);
}

/* ----------------------------------------------------------------------------- channel */
int32_t wd_uart_open(wd_uart_t *uart, UART_HandleTypeDef *handle, uint8_t *rx_buf, uint16_t rx_size) {
    uint32_t slot = WD_CONF_UART_MAX;

    if ((uart == NULL) || (handle == NULL) || (rx_buf == NULL) || (rx_size == 0U)) {
        return WD_CODE_ERROR;
    }
    for (uint32_t i = 0U; i < WD_CONF_UART_MAX; i++) {
        if ((s_uart_table[i] == uart) || ((s_uart_table[i] != NULL) && (s_uart_table[i]->Handle == handle))) {
            return WD_CODE_ERROR; /* already open */
        }
        if ((s_uart_table[i] == NULL) && (slot == WD_CONF_UART_MAX)) {
            slot = i;
        }
    }
    if (slot == WD_CONF_UART_MAX) {
        return WD_CODE_ERROR; /* WD_CONF_UART_MAX */
    }

    uart->Handle = handle;
    uart->Overflow = 0U;
    uart->Errors = 0U;
    uart->Paused = 0U;
    (void)wd_ringbuf_init(&uart->Rx, rx_buf, rx_size);
    s_uart_table[slot] = uart;

    uart_start_receive(uart);
    return WD_CODE_OK;
}

void wd_uart_close(wd_uart_t *uart) {
    if (uart == NULL) {
        return;
    }
    for (uint32_t i = 0U; i < WD_CONF_UART_MAX; i++) {
        if (s_uart_table[i] == uart) {
            (void)HAL_UART_AbortReceive(uart->Handle);
            s_uart_table[i] = NULL;
        }
    }
}

wd_uart_t *wd_uart_find(const UART_HandleTypeDef *handle) {
    for (uint32_t i = 0U; i < WD_CONF_UART_MAX; i++) {
        if ((s_uart_table[i] != NULL) && (s_uart_table[i]->Handle == handle)) {
            return s_uart_table[i];
        }
    }
    return NULL;
}

void wd_uart_rx_pause(wd_uart_t *uart) {
    if (uart != NULL) {
        uart->Paused = 1U;
        (void)HAL_UART_AbortReceive(uart->Handle);
    }
}

void wd_uart_rx_resume(wd_uart_t *uart) {
    if (uart != NULL) {
        wd_uart_rx_clear(uart);
        uart->Paused = 0U;
        uart_start_receive(uart);
    }
}

uint16_t wd_uart_rx_size(const wd_uart_t *uart) {
    return (uart != NULL) ? uart->Rx.length : 0U;
}

int32_t wd_uart_getc(wd_uart_t *uart) {
    int32_t ch = -1;
    uint32_t key;

    if ((uart == NULL) || (uart->Rx.length == 0U)) {
        return -1;
    }
    key = uart_lock();
    if (uart->Rx.length != 0U) {
        ch = (int32_t)wd_ringbuf_pop(&uart->Rx);
    }
    uart_unlock(key);
    return ch;
}

uint16_t wd_uart_read(wd_uart_t *uart, uint8_t *dst, uint16_t max) {
    uint16_t n = 0U;
    int32_t ch;

    if (dst == NULL) {
        return 0U;
    }
    while (n < max) {
        ch = wd_uart_getc(uart);
        if (ch < 0) {
            break;
        }
        dst[n++] = (uint8_t)ch;
    }
    return n;
}

void wd_uart_rx_clear(wd_uart_t *uart) {
    uint32_t key;

    if (uart != NULL) {
        key = uart_lock();
        wd_ringbuf_clear(&uart->Rx);
        uart_unlock(key);
    }
}

void wd_uart_putc(wd_uart_t *uart, uint8_t ch) {
    USART_TypeDef *reg;
    uint32_t loops = WD_CONF_UART_TX_TIMEOUT_LOOPS;

    if ((uart == NULL) || (uart->Handle == NULL)) {
        return;
    }
    reg = uart->Handle->Instance; /* USART / UART / LPUART : same TXE flag and data register */
    while ((LL_USART_IsActiveFlag_TXE(reg) == 0U) && (loops != 0U)) {
        loops--;
    }
    LL_USART_TransmitData8(reg, ch);
}

void wd_uart_write(wd_uart_t *uart, const void *data, uint32_t size) {
    const uint8_t *p = data;

    if (p != NULL) {
        for (uint32_t i = 0U; i < size; i++) {
            wd_uart_putc(uart, p[i]);
        }
    }
}

void wd_uart_puts(wd_uart_t *uart, const char *str) {
    if (str != NULL) {
        while (*str != '\0') {
            wd_uart_putc(uart, (uint8_t)*str++);
        }
    }
}

int32_t wd_uart_write_dma(wd_uart_t *uart, const void *data, uint16_t size) {
    if ((uart == NULL) || (data == NULL) || (size == 0U)) {
        return WD_CODE_ERROR;
    }
    return (HAL_UART_Transmit_DMA(uart->Handle, (const uint8_t *)data, size) == HAL_OK) ? WD_CODE_OK
                                                                                     : WD_CODE_ERROR;
}

/* ----------------------------------------------------------------------------- HAL callback handlers */
void wd_uart_rx_cplt_handler(UART_HandleTypeDef *handle) {
    wd_uart_t *uart = wd_uart_find(handle);

    if ((uart == NULL) || (uart->Paused != 0U)) {
        return;
    }
    if (uart->Rx.length >= uart->Rx.BUFFER_SIZE) { /* full : drop the oldest byte */
        uart->Rx.read_idx = (uint16_t)((uart->Rx.read_idx + 1U) % uart->Rx.BUFFER_SIZE);
        uart->Rx.length--;
        uart->Overflow++;
    }
    uart->Rx.buffer[(uart->Rx.read_idx + uart->Rx.length) % uart->Rx.BUFFER_SIZE] = uart->Rx.temp;
    uart->Rx.length++;
    uart_start_receive(uart);
}

void wd_uart_error_handler(UART_HandleTypeDef *handle) {
    wd_uart_t *uart = wd_uart_find(handle);

    if (uart == NULL) {
        return;
    }
    uart->Errors++;
    __HAL_UART_CLEAR_OREFLAG(handle);
    __HAL_UART_CLEAR_NEFLAG(handle);
    __HAL_UART_CLEAR_FEFLAG(handle);
    __HAL_UART_CLEAR_PEFLAG(handle);
    if (uart->Paused == 0U) {
        uart_start_receive(uart);
    }
}

/* ----------------------------------------------------------------------------- console */
#if defined(RTE_PLATFORM_CONSOLE_UART_HANDLE)
wd_uart_t wd_uart_console;
static uint8_t s_console_rx_buf[WD_CONF_CONSOLE_RX_SIZE];

static void console_putc(uint8_t ch) {
    wd_uart_putc(&wd_uart_console, ch);
}

static volatile bool s_console_input = true;

static int32_t console_getc(void) {
    if (!s_console_input) {
        return -1; /* received bytes belong to the service sharing the console UART */
    }
    return wd_uart_getc(&wd_uart_console);
}

void wd_uart_console_input(bool enable) {
    s_console_input = enable;
}

int32_t wd_uart_console_open(void) {
    if (wd_uart_open(&wd_uart_console, RTE_PLATFORM_CONSOLE_UART_HANDLE, s_console_rx_buf,
                     (uint16_t)sizeof(s_console_rx_buf)) != WD_CODE_OK) {
        return WD_CODE_ERROR;
    }
    (void)wd_print_register_output(console_putc);
    (void)wd_print_register_input(console_getc);
    return WD_CODE_OK;
}
#endif

#endif /* RTE_PLATFORM_UART */
