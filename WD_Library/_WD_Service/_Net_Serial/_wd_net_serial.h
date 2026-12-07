/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_net_serial.h : serial network port (3.0.0) - Factory protocol + application protocol on a UART
 *
 *  Same structure as Net_Ethernet / Net_CAN : a wd_network_port_t whose received frames go to wd_net_protocol_parser
 *  (Factory, then the protocol registered with wd_net_register_user_protocol). Replies are queued on the port
 *  message queue (msg.Ptr / msg.Size) and sent on the UART.
 *  Frame = bytes received until a gap of RTE_SERVICE_NET_RX_INTER_OCTET_TIMEOUT ms (or the receive buffer is full).
 *
 *  Board (wd_board.h) : RTE_SERVICE_NET_SERIAL_UART_HANDLE (any HAL UART handle, LPUART too). The project calls
 *  wd_net_serial_open() once and wd_net_serial_process() periodically (Template : Thread_CAN).
 *  Same UART as the console (RTE_PLATFORM_CONSOLE_UART_HANDLE, opened before) : Net_Serial uses the console channel and
 *  takes every received byte, the console only prints (wd_uart_console_input(false), restored by wd_net_serial_close()).
 *  Console text and replies share the line : keep the console quiet while a PC tool talks (env-console / log level).
 */

#ifndef WD_SERVICE_WD_NET_SERIAL_H
#define WD_SERVICE_WD_NET_SERIAL_H

#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"
#include "_wd_uart.h"
#include "_wd_net.h"

#if (RTE_SERVICE_NET_SERIAL) /* service switched off : header is empty */

#if !defined(RTE_SERVICE_NET_SERIAL_UART_HANDLE)
#error "RTE_SERVICE_NET_SERIAL : define RTE_SERVICE_NET_SERIAL_UART_HANDLE (HAL UART handle) in wd_board.h"
#endif
#ifndef RTE_SERVICE_NET_SERIAL_BUF_SIZE
#define RTE_SERVICE_NET_SERIAL_BUF_SIZE 1024U /* frame buffers (Rx / Tx) and UART receive ring */
#endif
#ifndef RTE_SERVICE_NET_SERIAL_PROTOCOL
#define RTE_SERVICE_NET_SERIAL_PROTOCOL (WD_PROTOCOL_TYPE_FACTORY | WD_PROTOCOL_TYPE_USER)
#endif

typedef struct {
    uint32_t RxCount;    /* frames given to the parser */
    uint32_t TxCount;    /* messages sent */
    uint32_t ErrorCount; /* overflow, UART errors, bad messages */
} wd_net_serial_info_t;

extern wd_network_port_t wd_net_serial_net_port_serial;

int32_t wd_net_serial_open(void);  /* opens the UART channel and the port (protocols initialized) */
void wd_net_serial_close(void);
void wd_net_serial_process(void);  /* send queued replies, receive, parse */
void wd_net_serial_report(void);

#endif /* RTE_SERVICE_NET_SERIAL */

#if defined(__cplusplus)
}
#endif

#endif /* WD_SERVICE_WD_NET_SERIAL_H */
