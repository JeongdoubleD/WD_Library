/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_can.h
 * @brief   CAN component : frame driver + composite packets + network port (WD Library 2.3.0)
 *
 *  _wd_can.c          common : composite packet (18018000h + n, STX packet up to 1024 B) send /
 *                     reassembly, network driver for Net_CAN (wd_can_data)
 *  _wd_can_fdcan.c    controller FDCAN (H7, G4, ...) : CAN FD frames up to 64 bytes
 *  _wd_can_bxcan.c    controller bxCAN (L4, F4, ...) : classic CAN frames up to 8 bytes,
 *                     Rx FIFO drained by the Rx interrupt into a software queue
 *
 *  The controller is selected from the MCU (wd_mcu.h : WD_MCU_HAS_FDCAN / WD_MCU_HAS_BXCAN).
 *  The composite protocol is the same on both; only the payload per frame differs
 *  (WD_CAN_FRAME_DATA_MAX), the PC tool uses the frame size of its bus.
 ******************************************************************************/
#ifndef WD_COMPONENT_WD_CAN_H
#define WD_COMPONENT_WD_CAN_H

#include "wd_core.h"

#if (RTE_COMPONENT_CAN)

/* ----------------------------------------------------------------------------- controller */
#if (WD_MCU_HAS_FDCAN)
#define WD_CAN_CONTROLLER_FDCAN 1
#define WD_CAN_FRAME_DATA_MAX   64U /* CAN FD */
#ifndef RTE_COMPONENT_CAN_DRIVER_REGISTER
#define RTE_COMPONENT_CAN_DRIVER_REGISTER FDCAN1
#endif
#ifndef RTE_COMPONENT_CAN_DRIVER_HANDLE
#define RTE_COMPONENT_CAN_DRIVER_HANDLE (&hfdcan1)
#endif
#elif (WD_MCU_HAS_BXCAN)
#define WD_CAN_CONTROLLER_BXCAN 1
#define WD_CAN_FRAME_DATA_MAX   8U /* classic CAN */
#ifndef RTE_COMPONENT_CAN_DRIVER_REGISTER
#define RTE_COMPONENT_CAN_DRIVER_REGISTER CAN1
#endif
#ifndef RTE_COMPONENT_CAN_DRIVER_HANDLE
#define RTE_COMPONENT_CAN_DRIVER_HANDLE (&hcan1)
#endif
/* bxCAN : software Rx queue (frames) filled by the Rx FIFO0 interrupt. Default : twice the frames of
 * the largest composite packet (1024 B / 8 B = 128) */
#ifndef WD_CONF_CAN_RX_QUEUE_SIZE
#define WD_CONF_CAN_RX_QUEUE_SIZE 256U
#endif
/* bxCAN : 3 Tx mailboxes; Send waits this long for a free one (composite packets send many frames) */
#ifndef WD_CONF_CAN_TX_WAIT_TIMEOUT_MS
#define WD_CONF_CAN_TX_WAIT_TIMEOUT_MS 100U
#endif
#endif
#ifndef WD_CAN_CONTROLLER_FDCAN
#define WD_CAN_CONTROLLER_FDCAN 0
#endif
#ifndef WD_CAN_CONTROLLER_BXCAN
#define WD_CAN_CONTROLLER_BXCAN 0
#endif

#define RTE_COMPONENT_CAN_BAUDRATE      500000U /* informative : bit timing is set by CubeMX */
#define RTE_COMPONENT_CAN_DRIVER_NUMBER 1

/* ----------------------------------------------------------------------------- types */
typedef wd_event_callback_t wd_can_signal_event_t;

/* driver capability extension (Net_CAN port, reserved) */
typedef struct {
    uint32_t Dummy;
} wd_can_capabilities_t;

/* driver info (port->Private) */
typedef struct {
    uint32_t RxCount;    /* received frames */
    uint32_t TxCount;    /* sent frames */
    uint32_t ErrorCount; /* errors */
    uint32_t LastError;  /* last error code */
} wd_can_info_t;

/* frame driver of the controller (_wd_can_fdcan.c / _wd_can_bxcan.c) */
typedef struct {
    int32_t (*Initialize)(uint32_t arg);
    /* one data frame, 29-bit extended id, len <= WD_CAN_FRAME_DATA_MAX (padded with 0) */
    int32_t (*Send)(uint32_t id, const uint8_t *data, uint8_t dlc);
    /* one frame : returns the data length (0 = nothing received, < 0 = error) */
    int32_t (*Receive)(uint32_t *id, uint8_t *data, uint8_t *dlc);
    int32_t (*GetRxCount)(void);
    int32_t *State;
} const wd_can_module_t;

extern wd_can_module_t wd_can_module;      /* frame driver */
extern wd_network_driver_t wd_can_data;    /* network driver (Net_CAN) */

/* ----------------------------------------------------------------------------- test helpers */
extern uint8_t wd_can_echo_mode; /* != 0 : every received frame is sent back */
extern uint8_t wd_can_g_can_data[WD_CAN_FRAME_DATA_MAX];
extern uint8_t wd_can_dlc;
extern int32_t wd_can_len;
void wd_can_test_set_echo_mode(uint8_t enable);

/* ----------------------------------------------------------------------------- composite packet */
#ifndef WD_CAN_COMPOSITE_ID_BASE
#define WD_CAN_COMPOSITE_ID_BASE 0x18018000UL /* first frame id */
#endif
#ifndef WD_CAN_COMPOSITE_ID_MAX
#define WD_CAN_COMPOSITE_ID_MAX 0x18018FFFUL /* last frame id */
#endif
#ifndef WD_CAN_COMPOSITE_ID_MASK
#define WD_CAN_COMPOSITE_ID_MASK 0xFFFFF000UL /* common upper id bits */
#endif
#ifndef WD_CAN_COMPOSITE_SEGMENT_MAX
#define WD_CAN_COMPOSITE_SEGMENT_MAX 0x00000FFFUL /* last segment index (4095) */
#endif
#ifndef WD_CAN_COMPOSITE_FRAME_DATA_MAX
#define WD_CAN_COMPOSITE_FRAME_DATA_MAX WD_CAN_FRAME_DATA_MAX /* payload per frame */
#endif
#ifndef WD_CAN_COMPOSITE_PACKET_MAX
#define WD_CAN_COMPOSITE_PACKET_MAX 1024U /* logical packet incl. STX */
#endif

/*
 * Composite packet sender : the packet (STX ...) is split into WD_CAN_COMPOSITE_FRAME_DATA_MAX
 * byte frames sent with id base_id + n. base_id outside 18018000h..18018FFFh : WD_CAN_COMPOSITE_ID_BASE.
 */
int32_t wd_can_send_composite(uint32_t base_id, const uint8_t *packet, uint16_t packet_len);

/* ----------------------------------------------------------------------------- 2.2.x names (deprecated) */
#define wd_fdcan_signal_event_t     wd_can_signal_event_t
#define wd_fdcan_capabilities_t     wd_can_capabilities_t
#define wd_fdcan_info_t             wd_can_info_t
#define wd_fdcan_module_t           wd_can_module_t
#define wd_fdcan_module             wd_can_module
#define wd_fdcan_data               wd_can_data
#define wd_fdcan_echo_mode          wd_can_echo_mode
#define wd_fdcan_g_can_data         wd_can_g_can_data
#define wd_fdcan_dlc                wd_can_dlc
#define wd_fdcan_len                wd_can_len
#define wd_fdcan_test_set_echo_mode wd_can_test_set_echo_mode
#define wd_fdcan_send_composite     wd_can_send_composite

#endif /* RTE_COMPONENT_CAN */

#endif /* WD_COMPONENT_WD_CAN_H */
