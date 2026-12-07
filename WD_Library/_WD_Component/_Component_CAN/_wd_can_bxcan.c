/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_can_bxcan.c
 * @brief   CAN frame driver : bxCAN (classic CAN, 8-byte frames, 29-bit extended id) - WD Library 2.3.0
 *
 *  - Rx : the bxCAN Rx FIFO0 holds only 3 frames. The Rx FIFO0 interrupt drains it into a software
 *    queue (WD_CONF_CAN_RX_QUEUE_SIZE frames) so frames are not lost while the CAN thread waits for
 *    the CPU; Receive() takes frames from that queue. Single producer (ISR) / single consumer
 *    (CAN thread) : head written only by the ISR, tail only by the consumer, no lock.
 *  - Tx : 3 mailboxes. Send() waits up to WD_CONF_CAN_TX_WAIT_TIMEOUT_MS for a free mailbox, a
 *    composite packet (up to 128 frames) only saturates them for a moment.
 *  - Filter : composite id range 18018000h..18018FFFh as extended id + mask (bxCAN has no range filter).
 *  - CubeMX : CAN bit timing, CAN1 RX0 interrupt enabled (HAL_CAN_IRQHandler). This file defines
 *    HAL_CAN_RxFifo0MsgPendingCallback() for the CAN instance of the component.
 ******************************************************************************/
#include "_wd_can.h"

#if (RTE_COMPONENT_CAN) && (WD_CAN_CONTROLLER_BXCAN)

#define CAN_REGISTER RTE_COMPONENT_CAN_DRIVER_REGISTER
#define CAN_HANDLE   RTE_COMPONENT_CAN_DRIVER_HANDLE

_Static_assert((WD_CONF_CAN_RX_QUEUE_SIZE >= 2U) && (WD_CONF_CAN_RX_QUEUE_SIZE <= 0x8000U),
               "WD_CONF_CAN_RX_QUEUE_SIZE : 2 .. 32768 frames");

static int32_t Driver_CAN_Module_State = 0;
static volatile uint32_t CAN_RxCount = 0;

/* ----------------------------------------------------------------------------- Rx queue */
typedef struct {
    uint32_t id;
    uint8_t data[8];
    uint8_t dlc;
} can_rx_item_t;

static volatile can_rx_item_t s_rx_queue[WD_CONF_CAN_RX_QUEUE_SIZE];
static volatile uint16_t s_rx_head = 0U;     /* written by the ISR only */
static volatile uint16_t s_rx_tail = 0U;     /* written by the consumer only */
static volatile uint32_t s_rx_overflow = 0U; /* frames dropped because the queue was full */

/* ISR (producer) */
static void rx_queue_push(uint32_t id, const uint8_t *data, uint8_t dlc) {
    const uint16_t head = s_rx_head;
    const uint16_t next = (uint16_t)((head + 1U) % WD_CONF_CAN_RX_QUEUE_SIZE);

    if (next == s_rx_tail) {
        s_rx_overflow++; /* full : dropped, the protocol retries */
        return;
    }
    s_rx_queue[head].id = id;
    s_rx_queue[head].dlc = dlc;
    for (uint32_t i = 0U; i < 8U; i++) {
        s_rx_queue[head].data[i] = data[i];
    }
    s_rx_head = next;
}

/* consumer (CAN thread) : 1 = one frame taken, 0 = empty */
static int32_t rx_queue_pop(uint32_t *id, uint8_t *data, uint8_t *dlc) {
    const uint16_t tail = s_rx_tail;

    if (tail == s_rx_head) {
        return 0;
    }
    *id = s_rx_queue[tail].id;
    *dlc = s_rx_queue[tail].dlc;
    for (uint32_t i = 0U; i < 8U; i++) {
        data[i] = s_rx_queue[tail].data[i];
    }
    s_rx_tail = (uint16_t)((tail + 1U) % WD_CONF_CAN_RX_QUEUE_SIZE);
    return 1;
}

/* Rx FIFO0 interrupt : drain the FIFO into the queue (the pending condition clears with it).
 * Called from the project's HAL_CAN_RxFifo0MsgPendingCallback (3.0.0 : the project owns HAL callbacks) */
void wd_can_rx_fifo0_handler(CAN_HandleTypeDef *hcan) {
    CAN_RxHeaderTypeDef header;
    uint8_t data[8] = {0};

    if (hcan->Instance != CAN_REGISTER) {
        return;
    }
    while (HAL_CAN_GetRxFifoFillLevel(hcan, CAN_RX_FIFO0) > 0U) {
        if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &header, data) != HAL_OK) {
            break;
        }
        rx_queue_push((header.IDE == CAN_ID_EXT) ? header.ExtId : header.StdId, data,
                      (uint8_t)header.DLC);
    }
}

/* ----------------------------------------------------------------------------- frame driver */
static int32_t Driver_CAN_Module_Initialize(uint32_t arg) {
    CAN_FilterTypeDef filter;

    UNUSED(arg);

    if (Driver_CAN_Module_State & WD_STATE_INITIALIZED) {
        return WD_CODE_OK;
    }

    /* composite id range : extended id + mask (32-bit scale : id << 3 | IDE) */
    memset(&filter, 0, sizeof(filter));
    filter.FilterIdHigh = (uint32_t)(((WD_CAN_COMPOSITE_ID_BASE << 3) >> 16) & 0xFFFFU);
    filter.FilterIdLow = (uint32_t)(((WD_CAN_COMPOSITE_ID_BASE << 3) & 0xFFFFU) | CAN_ID_EXT);
    filter.FilterMaskIdHigh = (uint32_t)(((WD_CAN_COMPOSITE_ID_MASK << 3) >> 16) & 0xFFFFU);
    filter.FilterMaskIdLow = (uint32_t)(((WD_CAN_COMPOSITE_ID_MASK << 3) & 0xFFFFU) | CAN_ID_EXT);
    filter.FilterFIFOAssignment = CAN_RX_FIFO0;
    filter.FilterBank = 0;
    filter.FilterMode = CAN_FILTERMODE_IDMASK;
    filter.FilterScale = CAN_FILTERSCALE_32BIT;
    filter.FilterActivation = ENABLE;
    filter.SlaveStartFilterBank = 14; /* devices with CAN2 : banks 14.. for CAN2 */
    if (HAL_CAN_ConfigFilter(CAN_HANDLE, &filter) != HAL_OK) {
        WD_LOG_ERROR("CAN: ConfigFilter failed");
        return WD_CODE_ERROR;
    }

    if (HAL_CAN_Start(CAN_HANDLE) != HAL_OK) {
        WD_LOG_ERROR("CAN: Start failed");
        return WD_CODE_ERROR;
    }

    if (HAL_CAN_ActivateNotification(CAN_HANDLE, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK) {
        WD_LOG_ERROR("CAN: ActivateNotification failed");
        return WD_CODE_ERROR;
    }

    wd_can_echo_mode = false;
    Driver_CAN_Module_State |= WD_STATE_INITIALIZED;
    WD_LOG_INFO("CAN: Initialized (bxCAN)");
    return WD_CODE_OK;
}

static int32_t Driver_CAN_Module_Send(uint32_t id, const uint8_t *data, uint8_t len_bytes) {
    CAN_TxHeaderTypeDef header = {0};
    uint32_t mailbox = 0U;
    uint8_t tx_buf[8] = {0}; /* padding 0 */

    if (!(Driver_CAN_Module_State & WD_STATE_INITIALIZED)) {
        WD_LOG_ERROR("CAN: Send before Initialize");
        return WD_CODE_ERROR;
    }
    if ((data == NULL) && (len_bytes > 0U)) {
        WD_LOG_ERROR("CAN: Send data NULL");
        return WD_CODE_ERROR;
    }
    if (len_bytes > 8U) {
        WD_LOG_ERROR("CAN: Send len too large [%u]", (unsigned int)len_bytes);
        return WD_CODE_ERROR;
    }
    if ((data != NULL) && (len_bytes > 0U)) {
        memcpy(tx_buf, data, len_bytes);
    }

    header.ExtId = id;
    header.IDE = CAN_ID_EXT; /* 29-bit id (composite protocol) */
    header.RTR = CAN_RTR_DATA;
    header.DLC = len_bytes;
    header.TransmitGlobalTime = DISABLE;

    /* wait for a free mailbox : saturation is temporary, not a bus error */
    {
        const uint32_t start = HAL_GetTick();
        while (HAL_CAN_GetTxMailboxesFreeLevel(CAN_HANDLE) == 0U) {
            if ((HAL_GetTick() - start) > WD_CONF_CAN_TX_WAIT_TIMEOUT_MS) {
                WD_LOG_ERROR("CAN: Tx mailbox wait timeout");
                return WD_CODE_ERROR;
            }
#if (RTE_RTOS)
            if (!WD_CORE_IS_IN_ISR()) {
                (void)osThreadYield();
            }
#endif
        }
    }

    if (HAL_CAN_AddTxMessage(CAN_HANDLE, &header, tx_buf, &mailbox) != HAL_OK) {
        WD_LOG_ERROR("CAN: AddTxMessage failed");
        return WD_CODE_ERROR;
    }
    return WD_CODE_OK;
}

static int32_t Driver_CAN_Module_Receive(uint32_t *id, uint8_t *data, uint8_t *dlc) {
    uint32_t local_id = 0U;
    uint8_t local_dlc = 0U;

    if (!(Driver_CAN_Module_State & WD_STATE_INITIALIZED)) {
        return WD_CODE_ERROR;
    }
    if (rx_queue_pop(&local_id, data, &local_dlc) == 0) {
        return 0; /* nothing received */
    }
    if (id != NULL) {
        *id = local_id;
    }
    if (dlc != NULL) {
        *dlc = local_dlc;
    }
    CAN_RxCount++;
    return (int32_t)local_dlc;
}

static int32_t Driver_CAN_Module_GetRxCount(void) {
    return (int32_t)CAN_RxCount;
}

wd_can_module_t wd_can_module = {
    .Initialize = Driver_CAN_Module_Initialize,
    .Send = Driver_CAN_Module_Send,
    .Receive = Driver_CAN_Module_Receive,
    .GetRxCount = Driver_CAN_Module_GetRxCount,
    .State = &Driver_CAN_Module_State,
};

#endif /* RTE_COMPONENT_CAN && WD_CAN_CONTROLLER_BXCAN */
