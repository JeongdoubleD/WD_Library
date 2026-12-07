/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_net_serial.c : serial network port (3.0.0)
 */

#include "wd.h"

#if (RTE_SERVICE_NET_SERIAL)

/* ----------------------------------------------------------------------------- resources */
static uint8_t s_rx_ring_buf[RTE_SERVICE_NET_SERIAL_BUF_SIZE];
static wd_uart_t s_uart_own;      /* own channel (UART not used by the console) */
static wd_uart_t *s_uart = NULL;  /* channel in use : s_uart_own or wd_uart_console */
static bool s_console_shared = false;

static struct {
    wd_network_info_t Drv_Info;
    wd_net_serial_info_t Info;
    uint8_t Tx_Buf[RTE_SERVICE_NET_SERIAL_BUF_SIZE];
    uint8_t Rx_Buf[RTE_SERVICE_NET_SERIAL_BUF_SIZE];
    uint32_t Last_Rx_Ms; /* time of the last received byte */
} s_net;

static uint8_t s_queue_mem[sizeof(wd_message_t) * RTE_SERVICE_NET_QUEUE_SIZE];
static osStaticMutexDef_t s_queue_cb_mem;
static const osMessageQueueAttr_t s_queue_attr = {.name = "Serial Message Queue",
                                                  .cb_mem = &s_queue_cb_mem,
                                                  .cb_size = sizeof(s_queue_cb_mem),
                                                  .mq_mem = s_queue_mem,
                                                  .mq_size = sizeof(s_queue_mem)};

static const wd_network_capabilities_t s_capabilities = {
    .Info = "Serial",
    .Tx_Wait_Timer = 0,
    .Rx_Inter_Octet_Timeout = RTE_SERVICE_NET_RX_INTER_OCTET_TIMEOUT,
    .Rx_Frame_Timeout = RTE_SERVICE_NET_RX_FRAME_TIMEOUT,
    .Private = NULL};

static const wd_net_protocol_capabilities_t s_protocol_capabilities = {
    .ID = WD_SYMBOL_02_NET_RS422,
    .Available_Type = RTE_SERVICE_NET_SERIAL_PROTOCOL,
};
static wd_net_protocol_profile_t s_protocol_profile;
#if (RTE_COMPONENT_PROTOCOL_FACTORY)
static wd_factory_t s_protocol_factory;
#endif
static const wd_net_protocol_resources_t s_protocol = {
    .Capabilities = (wd_net_protocol_capabilities_t *)&s_protocol_capabilities,
    .Profile = &s_protocol_profile,
#if (RTE_COMPONENT_PROTOCOL_FACTORY)
    .Factory = &s_protocol_factory,
#endif
};

static void net_serial_event(uint32_t event) {
    s_net.Drv_Info.Event |= event;
}

wd_network_port_t wd_net_serial_net_port_serial = {
    .ID = WD_SYMBOL_02_NET_RS422,
    .Capabilities = &s_capabilities,
    .Signal_Event = net_serial_event,
    .Tx_Buf = s_net.Tx_Buf,
    .Tx_Buf_Size = sizeof(s_net.Tx_Buf),
    .Rx_Buf = s_net.Rx_Buf,
    .Rx_Buf_Size = sizeof(s_net.Rx_Buf),
    .Msg_Queue_Attr = &s_queue_attr,
    .Msg_Queue_Size = RTE_SERVICE_NET_QUEUE_SIZE,
    .Drv = NULL,
    .Handle = (void *)RTE_SERVICE_NET_SERIAL_UART_HANDLE,
    .Protocol = (void const *)&s_protocol,
    .Parser = wd_net_protocol_parser,
    .Info = &s_net.Drv_Info,
    .Private = (void *)&s_net.Info};

#define PORT (&wd_net_serial_net_port_serial)

/* ----------------------------------------------------------------------------- local */
static void net_serial_tx(void) {
    wd_message_t msg;

    while (osMessageQueueGet(PORT->Info->Msg_Queue, &msg, NULL, 0) == osOK) {
        if ((msg.Ptr == NULL) || (msg.Size == 0U)) {
            s_net.Info.ErrorCount++;
            continue;
        }
        wd_uart_write(s_uart, msg.Ptr, msg.Size);
        s_net.Info.TxCount++;
    }
}

/* hand the received bytes to the parser, keep what it did not consume */
static void net_serial_parse(void) {
    int32_t used;
    uint32_t cnt = PORT->Info->Xfer.Rx_Cnt;

    if (cnt == 0U) {
        return;
    }
    used = PORT->Parser(PORT, s_net.Rx_Buf, s_net.Rx_Buf + cnt, 0);
    s_net.Info.RxCount++;
    if ((used > 0) && ((uint32_t)used < cnt)) {
        memmove(s_net.Rx_Buf, s_net.Rx_Buf + used, cnt - (uint32_t)used);
        PORT->Info->Xfer.Rx_Cnt = (uint16_t)(cnt - (uint32_t)used);
    } else {
        PORT->Info->Xfer.Rx_Cnt = 0U; /* consumed, or nothing recognized : drop the frame */
    }
}

static void net_serial_rx(void) {
    uint32_t now = wd_time_get_ms();
    uint32_t cnt = PORT->Info->Xfer.Rx_Cnt;
    int32_t ch;
    bool got = false;

    while (cnt < sizeof(s_net.Rx_Buf)) {
        ch = wd_uart_getc(s_uart);
        if (ch < 0) {
            break;
        }
        s_net.Rx_Buf[cnt++] = (uint8_t)ch;
        got = true;
    }
    PORT->Info->Xfer.Rx_Cnt = (uint16_t)cnt;
    if (got) {
        s_net.Last_Rx_Ms = now;
    }

    if (cnt >= sizeof(s_net.Rx_Buf)) { /* buffer full : parse now */
        net_serial_parse();
        if (PORT->Info->Xfer.Rx_Cnt >= sizeof(s_net.Rx_Buf)) {
            PORT->Info->Xfer.Rx_Cnt = 0U; /* parser could not use a full buffer */
            s_net.Info.ErrorCount++;
        }
    } else if ((cnt > 0U) && ((now - s_net.Last_Rx_Ms) >= RTE_SERVICE_NET_RX_INTER_OCTET_TIMEOUT)) {
        net_serial_parse(); /* end of frame (inter-octet gap) */
        if ((PORT->Info->Xfer.Rx_Cnt > 0U) && ((now - s_net.Last_Rx_Ms) >= RTE_SERVICE_NET_RX_FRAME_TIMEOUT)) {
            PORT->Info->Xfer.Rx_Cnt = 0U; /* incomplete frame kept too long */
        }
    }
}

/* ----------------------------------------------------------------------------- public */
int32_t wd_net_serial_open(void) {
    memset(&s_net, 0, sizeof(s_net));
    PORT->Info->Xfer.Tx_Buf = s_net.Tx_Buf;
    PORT->Info->Xfer.Tx_Buf_Size = sizeof(s_net.Tx_Buf);
    PORT->Info->Xfer.Rx_Buf = s_net.Rx_Buf;
    PORT->Info->Xfer.Rx_Buf_Size = sizeof(s_net.Rx_Buf);
    PORT->Info->Msg_Queue = osMessageQueueNew(PORT->Msg_Queue_Size, sizeof(wd_message_t), PORT->Msg_Queue_Attr);
    if (PORT->Info->Msg_Queue == NULL) {
        WD_LOG_ERROR("Net_Serial: message queue");
        return WD_CODE_ERROR;
    }
    s_uart = wd_uart_find(RTE_SERVICE_NET_SERIAL_UART_HANDLE);
    s_console_shared = false;
    if (s_uart != NULL) {
#if defined(RTE_PLATFORM_CONSOLE_UART_HANDLE)
        if (s_uart == &wd_uart_console) { /* same UART as the console (102 : LPUART1) : receive here, console prints only */
            wd_uart_console_input(false);
            wd_uart_rx_clear(s_uart);
            s_console_shared = true;
        }
#endif
        if (!s_console_shared) {
            WD_LOG_ERROR("Net_Serial: UART already used by another channel");
            s_uart = NULL;
            return WD_CODE_ERROR;
        }
    } else {
        if (wd_uart_open(&s_uart_own, RTE_SERVICE_NET_SERIAL_UART_HANDLE, s_rx_ring_buf,
                         (uint16_t)sizeof(s_rx_ring_buf)) != WD_CODE_OK) {
            WD_LOG_ERROR("Net_Serial: UART channel");
            return WD_CODE_ERROR;
        }
        s_uart = &s_uart_own;
    }
    PORT->Info->Status.Initialized = true;
    PORT->Info->Status.Power = true;
    PORT->Info->Status.Configure = true;

    s_protocol.Profile->Current_Type = s_protocol.Capabilities->Available_Type;
    if (s_protocol.Profile->Current_Type & WD_PROTOCOL_TYPE_USER) {
        wd_net_initialize_user_protocol(PORT);
    }
    WD_LOG_INFO("Net_Serial: Open%s", s_console_shared ? " (console UART : console output only)" : "");
    return WD_CODE_OK;
}

void wd_net_serial_close(void) {
    if (s_console_shared) {
#if defined(RTE_PLATFORM_CONSOLE_UART_HANDLE)
        wd_uart_console_input(true); /* console input back, the channel stays open (console) */
#endif
        s_console_shared = false;
    } else if (s_uart != NULL) {
        wd_uart_close(s_uart);
    }
    s_uart = NULL;
    PORT->Info->Status.Power = false;
    PORT->Info->Status.Configure = false;
    WD_LOG_INFO("Net_Serial: Close");
}

void wd_net_serial_process(void) {
    if (!PORT->Info->Status.Configure) {
        return;
    }
    net_serial_tx();
    net_serial_rx();
}

void wd_net_serial_report(void) {
    WD_LOG_INFO("Net_Serial: Tx[%lu] Rx[%lu] Err[%lu] UART overflow[%lu] error[%lu]", (unsigned long)s_net.Info.TxCount,
                (unsigned long)s_net.Info.RxCount, (unsigned long)s_net.Info.ErrorCount,
                (unsigned long)((s_uart != NULL) ? s_uart->Overflow : 0U),
                (unsigned long)((s_uart != NULL) ? s_uart->Errors : 0U));
}

#endif /* RTE_SERVICE_NET_SERIAL */
