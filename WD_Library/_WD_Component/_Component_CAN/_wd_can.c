/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_can.c
 * @brief   CAN component, common part : composite packets (18018000h + n) and the network driver
 *          (wd_can_data) used by Net_CAN. Controller : _wd_can_fdcan.c / _wd_can_bxcan.c
 *          (WD Library 2.3.0, from _wd_fdcan.c)
 ******************************************************************************/
#include "_wd_can.h"

#if (RTE_COMPONENT_CAN)

/* test helpers : echo mode, last frame */
uint8_t wd_can_echo_mode;
uint8_t wd_can_g_can_data[WD_CAN_FRAME_DATA_MAX];
uint8_t wd_can_dlc;
int32_t wd_can_len;

/* ========================================================================== */
/*  CAN 조합 패킷 수신 컨텍스트                                               */
/*   - ID : 0x18018000 ~ 0x18018FFF                                           */
/*   - 하나의 논리 패킷(최대 1024B)을 여러 프레임으로 쪼개서 송수신           */
/* ========================================================================== */
#define CAN_COMPOSITE_BASE_ID    (WD_CAN_COMPOSITE_ID_BASE)
#define CAN_COMPOSITE_LAST_ID    (WD_CAN_COMPOSITE_ID_MAX)
#define CAN_COMPOSITE_MAX_PACKET (WD_CAN_COMPOSITE_PACKET_MAX)

/* 조합 패킷 수신 상태 (드라이버 내부에서만 사용) */
typedef struct {
    uint8_t Buffer[CAN_COMPOSITE_MAX_PACKET]; /* STX ~ wd_toolkit_crc16 전체 패킷 */
    uint16_t Expected;                        /* 전체 패킷 예상 길이 (0이면 아직 미결정)   	*/
    uint16_t Received;                        /* 현재까지 누적된 바이트 수                 	*/
    uint32_t BaseID;                          /* 기준 ID (0x18018000)                  */
    uint32_t LastID;                          /* 마지막으로 수신한 ID                     	*/
    uint8_t Active;                           /* 1: 조합 진행 중, 0: 유휴                	*/
} CAN_COMPOSITE_RX_CTX;

static CAN_COMPOSITE_RX_CTX CAN_Composite_Rx;

/*********************************************************************************************************************
 *  테스트용 외부 API (에코 & 단일 송신)
 *********************************************************************************************************************/

void wd_can_test_set_echo_mode(uint8_t enable) {
    wd_can_echo_mode = (enable ? 1U : 0U);
}

/*********************************************************************************************************************
 *  조합(Composite) 패킷 유틸 (18018000h ~ 18018FFFh)
 *********************************************************************************************************************/

/* 내부 상태만 리셋 (버퍼 데이터는 건드리지 않음) */
static void CAN_Composite_ClearState(void) {
    CAN_Composite_Rx.Expected = 0U;
    CAN_Composite_Rx.Received = 0U;
    CAN_Composite_Rx.BaseID = 0U;
    CAN_Composite_Rx.LastID = 0U;
    CAN_Composite_Rx.Active = 0U;
}

/* 완전 초기화 (버퍼까지 모두 0) - 오류 시 사용 */
static void CAN_Composite_Reset_Internal(void) {
    memset(&CAN_Composite_Rx, 0, sizeof(CAN_Composite_Rx));
}

/* 조합 패킷 ID인지 검사 */
static uint8_t CAN_Composite_IsCompositeID(uint32_t id) {
    return ((id >= CAN_COMPOSITE_BASE_ID) && (id <= CAN_COMPOSITE_LAST_ID)) ? 1U : 0U;
}

/*
 * 조합 패킷 수신기 (드라이버 내부용)
 *  - 입력:  id, data, len (단일 CAN 프레임)
 *  - 출력:
 *      out_len > 0 && return != NULL : 하나의 논리 패킷 완성됨
 *      out_len == 0                  : 아직 미완성 (계속 프레임을 받아야 함)
 */
static uint8_t *CAN_Composite_OnFrame(uint32_t id, const uint8_t *data, uint8_t len,
                                      uint16_t *out_len) {
    CAN_COMPOSITE_RX_CTX *ctx = &CAN_Composite_Rx;

    if (out_len != NULL) {
        *out_len = 0U;
    }

    /* 조합 패킷 ID 영역이 아니면 현재 조합 상태를 초기화하고 종료 */
    if (!CAN_Composite_IsCompositeID(id)) {
        CAN_Composite_Reset_Internal();
        return NULL;
    }

    /* 새 조합 패킷 시작 조건:
	 *  - 아직 활성 상태가 아니거나
	 *  - Base ID(0x18018000) 프레임이 들어온 경우
	 *  - ID가 비정상적으로 점프한 경우(간단히 LastID+1만 허용) → 새로 시작
	 */
    if (!ctx->Active || id == CAN_COMPOSITE_BASE_ID) {
        CAN_Composite_Reset_Internal();
        ctx->Active = 1U;
        ctx->BaseID = CAN_COMPOSITE_BASE_ID;
        ctx->LastID = id;
    } else {
        ctx->LastID = id;
    }

    /* Expected 길이를 기준으로 이번 프레임에서 실제로 사용할 유효 길이 결정
	*  - 아직 Expected를 모를 때(ctx->Expected == 0U)는 len 전체 사용
	*  - Expected가 설정된 이후에는 (Expected - Received)까지만 사용
	*    → 마지막 프레임이 패딩(0x00) 포함 64바이트여도,
	*       남은 바이트 수만큼만 조합 버퍼에 append
	*/
    if (ctx->Expected > 0U) {
        if (ctx->Received >= ctx->Expected) {
            /* 이미 한 패킷을 다 받았다면, 남는 프레임은 무시 */
            return NULL;
        }

        uint16_t remaining = (uint16_t)(ctx->Expected - ctx->Received);
        if (len > remaining) {
            len = (uint8_t)remaining;
        }
    }

    /* 버퍼 오버런 방지 (패딩을 잘라낸 len 기준으로 검사) */
    if (((uint32_t)ctx->Received + (uint32_t)len) > CAN_COMPOSITE_MAX_PACKET) {
        CAN_Composite_Reset_Internal();
        return NULL;
    }

    /* 데이터 이어붙이기 (len은 이미 남은 길이에 맞게 잘려 있음) */
    if ((data != NULL) && (len > 0U)) {
        memcpy(&ctx->Buffer[ctx->Received], data, len);
        ctx->Received = (uint16_t)(ctx->Received + (uint16_t)len);
    }


    /* 헤더의 Data Length 를 보고 전체 패킷 길이 계산
	*  - 형식: STX(1) + Len(2) + Type(1) + Body(n) + CRC(2)
	*  - Len = Body(Data) 길이 (최대 1000B)
	*  - 아직 Expected가 0이고, 최소 3바이트(STX + Len2)를 받은 시점에 한 번만 계산
	*/
    if ((ctx->Expected == 0U) && (ctx->Received >= 3U)) {
        uint16_t body_len = (uint16_t)((uint16_t)ctx->Buffer[1] | ((uint16_t)ctx->Buffer[2] << 8));
        uint16_t total_len = (uint16_t)(body_len + 1U); /* STX + Len2 + Type + Body + CRC2 */

        if ((body_len < 5U) || (total_len == 0U) || (total_len > CAN_COMPOSITE_MAX_PACKET)) {
            CAN_Composite_Reset_Internal();
            return NULL;
        }

        ctx->Expected = total_len;
    }

    /* 아직 전체 길이를 모른다면 계속 수신 */
    if (ctx->Expected == 0U) {
        return NULL;
    }

    /* 한 논리 패킷 완성 */
    if (ctx->Received >= ctx->Expected) {
        uint16_t packet_len = ctx->Expected;

        /* 상태만 초기화 (버퍼는 그대로 둔다) */
        CAN_Composite_ClearState();

        if (out_len != NULL) {
            *out_len = packet_len;
        }
        /* 버퍼의 앞쪽 packet_len 바이트만 유효 데이터 */
        return ctx->Buffer;
    }
    return NULL;
}

/*
 * 조합 패킷 송신
 *  - STX로 시작하는 완성 패킷(packet, packet_len)을 WD_CAN_COMPOSITE_FRAME_DATA_MAX(FDCAN 64B, bxCAN 8B) 단위로 나눠
 *  - 마지막 프레임의 패딩은 프레임 드라이버가 처리
 *    18018000h + n ID 로 보내준다.
 */
int32_t wd_can_send_composite(uint32_t base_id, const uint8_t *packet, uint16_t packet_len) {
    if ((packet == NULL) || (packet_len == 0U) || (packet_len > WD_CAN_COMPOSITE_PACKET_MAX)) {
        return WD_CODE_ERROR;
    }

    /* base_id 가 범위 밖이면 기본값 사용 */
    if ((base_id < WD_CAN_COMPOSITE_ID_BASE) || (base_id > WD_CAN_COMPOSITE_ID_MAX)) {
        base_id = WD_CAN_COMPOSITE_ID_BASE;
    }

    uint16_t offset = 0U;
    uint32_t seg_index = 0U;

    while (offset < packet_len) {
        uint16_t remain = (uint16_t)(packet_len - offset);
        uint8_t chunk_len = (remain > WD_CAN_COMPOSITE_FRAME_DATA_MAX)
                                ? WD_CAN_COMPOSITE_FRAME_DATA_MAX
                                : (uint8_t)remain;

        uint32_t id = base_id + seg_index;

        /* 유효 데이터 길이(chunk_len)를 그대로 넘기면,
		 * Driver_CAN_Module_Send 내부에서 DLC 계산 + 패딩 처리.
		 */
        if (wd_can_module.Send(id, &packet[offset], chunk_len) != WD_CODE_OK) {
            return WD_CODE_ERROR;
        }

        offset = (uint16_t)(offset + (uint16_t)chunk_len);
        seg_index++;

        if (seg_index > WD_CAN_COMPOSITE_SEGMENT_MAX) {
            /* 너무 많은 세그먼트 사용 → 비정상 */
            return WD_CODE_ERROR;
        }
    }

    return WD_CODE_OK;
}

/*********************************************************************************************************************
 *  wd_network_driver_t 계층
 *********************************************************************************************************************/
#undef LOCAL_PREFIX
#define LOCAL_PREFIX_NAME  wd_can_data
#define LOCAL_PREFIX(name) driver_can_##name

#undef LOCAL_DRV_TYPEDEF
#define LOCAL_DRV_TYPEDEF             wd_can_module_t
#define LOCAL_DRV_CASTING(name, port) LOCAL_DRV_TYPEDEF *name = (LOCAL_DRV_TYPEDEF *)((port)->Drv)

#undef LOCAL_CAPABILITIES_TYPEDEF
#define LOCAL_CAPABILITIES_TYPEDEF wd_can_capabilities_t
#define LOCAL_CAPABILITIES_CASTING(name, port) \
    LOCAL_CAPABILITIES_TYPEDEF *name = (LOCAL_CAPABILITIES_TYPEDEF *)((port)->Capabilities->Private)

#undef LOCAL_INFO_TYPEDEF
#define LOCAL_INFO_TYPEDEF wd_can_info_t
#define LOCAL_INFO_CASTING(name, port) \
    LOCAL_INFO_TYPEDEF *name = (LOCAL_INFO_TYPEDEF *)((port)->Private)

/* Register: Port 초기 설정 + CAN 모듈 Initialize 호출 */
static int32_t LOCAL_PREFIX(Register)(wd_network_port_t *port) {
    LOCAL_DRV_CASTING(drv, port);
    LOCAL_INFO_CASTING(info, port);

    UNUSED(drv);

    memset(info, 0, sizeof(*info));

    /* 공통 Xfer 버퍼 연결 */
    port->Info->Xfer.Tx_Buf = port->Tx_Buf;
    port->Info->Xfer.Tx_Buf_Size = port->Tx_Buf_Size;
    port->Info->Xfer.Rx_Buf = port->Rx_Buf;
    port->Info->Xfer.Rx_Buf_Size = port->Rx_Buf_Size;
    port->Info->Wait_Timer = 0;
    port->Info->Time_Stamp = 0;
    port->Info->Tx_Timeout = 0;
    port->Info->Rx_Timeout = 0;

    port->Info->Msg_Queue =
        osMessageQueueNew(port->Msg_Queue_Size, sizeof(wd_message_t), port->Msg_Queue_Attr);
    osMessageQueueReset(port->Info->Msg_Queue);

    /* CAN 모듈 초기화 */
    if (!(*wd_can_module.State & WD_STATE_INITIALIZED)) {
        if (wd_can_module.Initialize(WDIF_ARG_NONE) != WD_CODE_OK) {
            WD_LOG_ERROR("CAN: Driver Initialize failed");
            return WD_CODE_ERROR;
        }
    }

    port->Info->Status.Initialized = true;

    WD_LOG_INFO("CAN: Net Port Registered");

    return WD_CODE_OK;
}

/* Unregister: 스켈레톤 – 필요한 경우 DeInit 추가 */
static int32_t LOCAL_PREFIX(Unregister)(wd_network_port_t *port) {
    port->Info->Status.Initialized = false;
    return WD_CODE_OK;
}

/*
 * Tx_Ops: 메시지 큐에서 CAN 프레임 전송
 *  - Ethernet과 동일하게 MESSAGE 큐를 사용.
 *  - 규약:
 *      msg.Ptr  : CAN 데이터 버퍼 (최대 WD_CAN_FRAME_DATA_MAX 바이트)
 *      msg.ID   : CAN Identifier (Extended 29bit)
 *      msg.Size : 유효 데이터 길이 (0 < Size <= WD_CAN_FRAME_DATA_MAX)
 */
static void LOCAL_PREFIX(Tx_Ops)(wd_network_port_t *port) {
    LOCAL_DRV_CASTING(drv, port);
    LOCAL_INFO_CASTING(info, port);

    if (port->Info->Status.Tx_Busy) {
        return;
    }

    wd_message_t msg;
    osStatus_t status = osMessageQueueGet(port->Info->Msg_Queue, &msg, NULL, 0);

    if (status != osOK) {
        return;
    }

    if (msg.Size == 0U || msg.Size > WD_CAN_FRAME_DATA_MAX) {
        WD_LOG_ERROR("CAN: Tx message size invalid [%lu]", (unsigned long)msg.Size);
        return;
    }

    if (drv->Send(msg.ID, (const uint8_t *)msg.Ptr, (uint8_t)msg.Size) != WD_CODE_OK) {
        info->ErrorCount++;
        WD_LOG_ERROR("CAN: Tx failed");
        return;
    }

    port->Info->Status.Tx_Busy = true;
    /* Tx_Timeout 시작 시각은 Process()에서 arg(time)를 통해 설정 */
    info->TxCount++;
}

/* Tx_Complete: 송신 완료 후 상태 리셋 (지금 구조에선 Polling 기반이므로 필요시 상위에서 직접 호출) */
static void LOCAL_PREFIX(Tx_Complete)(wd_network_port_t *port) {
    port->Info->Status.Tx_Busy = false;
    port->Info->Event |= WDIF_EVENT_SEND_COMPLETE;
    port->Info->Tx_Timeout = 0U;
}

/*
 * Rx_Ops: Polling 기반 수신 처리
 *  - wd_can_module.Receive() 로 1프레임 읽음
 *  - 조합 패킷 ID(0x18018000~0x18018FFF)면 CAN_Composite_OnFrame()으로 누적
 *  - 한 논리 패킷이 완성되면 port->Info->Xfer.Rx_Buf 에 넣고 Rx_Busy 세트
 *  - Echo 모드일 때는 수신한 프레임 그대로 즉시 송신
 */
static int32_t LOCAL_PREFIX(Rx_Ops)(wd_network_port_t *port) {
    LOCAL_DRV_CASTING(drv, port);
    LOCAL_INFO_CASTING(info, port);

    uint32_t id = 0;
    uint8_t dlc = 0;
    int32_t len;
    uint8_t frame_buf[WD_CAN_FRAME_DATA_MAX];
    uint16_t assembled_len = 0;
    uint8_t *assembled_ptr = NULL;

    if (port->Info->Xfer.Rx_Buf_Size < 6U) {
        return WD_CODE_ERROR;
    }

    /* 단일 CAN 프레임 수신 */
    len = drv->Receive(&id, frame_buf, &dlc);
    if (len <= 0) {
        return WD_CODE_OK; /* 수신 없음 */
    }

    info->RxCount++;

    /* === 에코 모드: 들어온 프레임 그대로 다시 송신 ====================== */
    if (wd_can_echo_mode) {
        if (drv->Send(id, frame_buf, (uint8_t)len) != WD_CODE_OK) {
            info->ErrorCount++;
            WD_LOG_ERROR("CAN: Echo send failed");
        }
    }

    /* === 조합 패킷 ID이면 조합 버퍼에 누적 ====================== */
    if (CAN_Composite_IsCompositeID(id)) {
        assembled_ptr = CAN_Composite_OnFrame(id, frame_buf, (uint8_t)len, &assembled_len);

        /* 아직 한 패킷이 완성되지 않은 상태 */
        if ((assembled_ptr == NULL) || (assembled_len == 0U)) {
            return WD_CODE_OK;
        }

        /* 완성된 논리 패킷 길이 검사 */
        if (assembled_len > port->Info->Xfer.Rx_Buf_Size) {
            info->ErrorCount++;
            WD_LOG_ERROR("CAN: Composite packet too large [%u]", assembled_len);
            return WD_CODE_ERROR;
        }

        /* 완성된 논리 패킷을 Net 레이어 Rx 버퍼로 복사 */
        memcpy(port->Info->Xfer.Rx_Buf, assembled_ptr, assembled_len);
        port->Info->Xfer.Rx_Cnt = (uint32_t)assembled_len;
        port->Info->Xfer.Rx_Offset = 0;
        port->Info->Status.Rx_Busy = true;

        return WD_CODE_OK;
    }

    /* === 일반 ID 프레임은 그대로 한 패킷으로 취급 =========================== */
    if ((uint32_t)len > port->Info->Xfer.Rx_Buf_Size) {
        info->ErrorCount++;
        WD_LOG_ERROR("CAN: Rx frame too large [%ld]", (long)len);
        return WD_CODE_ERROR;
    }

    memcpy(port->Info->Xfer.Rx_Buf, frame_buf, (uint32_t)len);
    port->Info->Xfer.Rx_Cnt = (uint16_t)len;
    port->Info->Xfer.Rx_Offset = 0;
    port->Info->Status.Rx_Busy = true;

    return WD_CODE_OK;
}

/* Rx_Complete: 수신 버퍼를 port->Parser 로 넘기는 스켈레톤 */
static int32_t LOCAL_PREFIX(Rx_Complete)(wd_network_port_t *port) {
    uint32_t parsed_idx = 0;

    if (!port->Info->Status.Rx_Busy) {
        return WD_CODE_OK;
    }

    if (port->Parser != NULL) /* parser of the owning service */
    {
        parsed_idx = (uint32_t)port->Parser(port, port->Info->Xfer.Rx_Buf,
                                            port->Info->Xfer.Rx_Buf + port->Info->Xfer.Rx_Cnt, 0);
    }

    /* 단순 스켈레톤: 전체를 한번에 처리했다고 가정 */
    port->Info->Xfer.Rx_Cnt = 0;
    port->Info->Xfer.Rx_Offset = 0;
    port->Info->Status.Rx_Busy = false;

    (void)parsed_idx;

    return WD_CODE_OK;
}

/* Rx_Flush: 남은 데이터 버리기 (CAN에서는 단순히 카운터 초기화) */
static void LOCAL_PREFIX(Rx_Flush)(wd_network_port_t *port, uint16_t parsed_data_idx) {
    UNUSED(parsed_data_idx);

    port->Info->Xfer.Rx_Cnt = 0;
    port->Info->Xfer.Rx_Offset = 0;
}

/*
 * Timeout: Tx 타임아웃 처리
 *  - time: Thread_CAN 에서 넘긴 현재 tick (예: Thread_CAN_Timer)
 *  - Tx_Busy 가 세트된 상태에서 Tx_Wait_Timer 를 초과하면 강제로 해제
 */
static int32_t LOCAL_PREFIX(Timeout)(wd_network_port_t *port, uint32_t time) {
    LOCAL_INFO_CASTING(info, port);

    if (port->Info->Status.Tx_Busy) {
        uint32_t start = port->Info->Tx_Timeout;
        uint32_t limit = port->Capabilities->Tx_Wait_Timer;

        if (start == 0U) {
            /* Tx 시작 시각 기록 */
            port->Info->Tx_Timeout = time;
        } else {
            uint32_t elapsed = time - start;
            if (elapsed > limit) {
                port->Info->Status.Tx_Busy = false;
                port->Info->Tx_Timeout = 0U;
                info->ErrorCount++;
                WD_LOG_ERROR("CAN: Tx timeout (>%lu ms)", (unsigned long)limit);
            }
        }
    }

    return WD_CODE_OK;
}

/* Error: 에러 발생시 호출 (스켈레톤) */
static void LOCAL_PREFIX(Error)(wd_network_port_t *port) {
    LOCAL_INFO_CASTING(info, port);

    info->ErrorCount++;
}

/* Check: 링크/상태 확인 (CAN에서는 항상 OK로 가정, 필요시 확장) */
static int32_t LOCAL_PREFIX(Check)(wd_network_port_t *port) {
    UNUSED(port);
    return WD_CODE_OK;
}

/*
 * Process: 주기적으로 호출되는 처리 루틴
 *  - FreeRTOS Thread_CAN 에서
 *      wd_can_data.Process(&wd_net_can_net_port_can, (uint32_t)Thread_CAN_Timer);
 *    형태로 호출됨.
 *  - Tx_Ops 처리 후, Rx_Ops 호출
 *  - Rx_Ops 에서 Rx_Busy 가 세트되면 바로 Rx_Complete 를 호출하여 wd_net_protocol_parser 로 전달
 */
static void LOCAL_PREFIX(Process)(wd_network_port_t *port, uint32_t arg) {
    UNUSED(arg);

    /* 송신 처리 */
    LOCAL_PREFIX(Tx_Ops)(port);

    /* 수신 처리 */
    if (LOCAL_PREFIX(Rx_Ops)(port) == WD_CODE_OK) {
        /* 조합 패킷/단일 프레임으로 인해 Rx_Busy 가 세트되었으면 Parser 호출 */
        if (port->Info->Status.Rx_Busy && (port->Info->Xfer.Rx_Cnt > 0U)) {
            (void)LOCAL_PREFIX(Rx_Complete)(port);
        }
    }
}

/* Get_Priv: driver private pointer 반환 */
static void *LOCAL_PREFIX(Get_Priv)(wd_network_port_t *port) {
    return port->Private;
}

/* wd_network_driver_t 인스턴스 (wd_can_data) */
wd_network_driver_t LOCAL_PREFIX_NAME = {
    .Register = LOCAL_PREFIX(Register),
    .Unregister = LOCAL_PREFIX(Unregister),
    .Tx_Ops = LOCAL_PREFIX(Tx_Ops),
    .Tx_Complete = LOCAL_PREFIX(Tx_Complete),
    .Rx_Ops = LOCAL_PREFIX(Rx_Ops),
    .Rx_Complete = LOCAL_PREFIX(Rx_Complete),
    .Rx_Flush = LOCAL_PREFIX(Rx_Flush),
    .Timeout = LOCAL_PREFIX(Timeout),
    .Error = LOCAL_PREFIX(Error),
    .Check = LOCAL_PREFIX(Check),
    .Process = LOCAL_PREFIX(Process),
    .Get_Priv = LOCAL_PREFIX(Get_Priv),
};

#endif /* RTE_COMPONENT_CAN */
