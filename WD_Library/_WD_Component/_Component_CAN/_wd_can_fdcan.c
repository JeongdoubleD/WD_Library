/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_can_fdcan.c
 * @brief   CAN frame driver : FDCAN (CAN FD, 64-byte frames, 29-bit extended id)
 *          Moved unchanged from _wd_fdcan.c (WD Library 2.3.0)
 ******************************************************************************/
#include "_wd_can.h"

#if (RTE_COMPONENT_CAN) && (WD_CAN_CONTROLLER_FDCAN)

/*********************************************************************************************************************
 *  Low-level HAL Wrapper (FDCAN)
 *********************************************************************************************************************/
#define CAN_DRV_NUM      RTE_COMPONENT_CAN_DRIVER_NUMBER
#define CAN_BAUDRATE_NET RTE_COMPONENT_CAN_BAUDRATE
#define CAN_REGISTER     RTE_COMPONENT_CAN_DRIVER_REGISTER
#define CAN_HANDLE       RTE_COMPONENT_CAN_DRIVER_HANDLE

/* 내부 상태 플래그 */
static int32_t Driver_CAN_Module_State = 0;

/* 수신 카운트 (Thread에서 Polling Receive 할 때마다 증가) */
static volatile uint32_t CAN_RxCount = 0;

/* composite id range accepted by the Rx filter */
#define CAN_COMPOSITE_BASE_ID (WD_CAN_COMPOSITE_ID_BASE)
#define CAN_COMPOSITE_LAST_ID (WD_CAN_COMPOSITE_ID_MAX)

/* 바이트 길이 → DLC 코드 */
static uint32_t CAN_DLC_FromLength(uint8_t len_bytes) {
    if (len_bytes <= 8U) {
        /* 0~8바이트는 DLC 값이 곧 길이와 동일 (0~8) */
        return (uint32_t)len_bytes;
    } else if (len_bytes <= 12U) {
        return FDCAN_DLC_BYTES_12; // 9~12바이트 → 12바이트 DLC
    } else if (len_bytes <= 16U) {
        return FDCAN_DLC_BYTES_16; // 13~16바이트 → 16바이트 DLC
    } else if (len_bytes <= 20U) {
        return FDCAN_DLC_BYTES_20; // 17~20바이트
    } else if (len_bytes <= 24U) {
        return FDCAN_DLC_BYTES_24; // 21~24바이트
    } else if (len_bytes <= 32U) {
        return FDCAN_DLC_BYTES_32; // 25~32바이트
    } else if (len_bytes <= 48U) {
        return FDCAN_DLC_BYTES_48; // 33~48바이트
    } else {
        /* 49~64바이트는 전부 64바이트 DLC로 묶음 (최대 64바이트) */
        return FDCAN_DLC_BYTES_64;
    }
}

/* DLC 코드 → 실제 바이트 수 */
static uint8_t CAN_Length_FromDLC(uint32_t dlc) {
    switch (dlc) {
    case FDCAN_DLC_BYTES_0:
        return 0U;
    case FDCAN_DLC_BYTES_1:
        return 1U;
    case FDCAN_DLC_BYTES_2:
        return 2U;
    case FDCAN_DLC_BYTES_3:
        return 3U;
    case FDCAN_DLC_BYTES_4:
        return 4U;
    case FDCAN_DLC_BYTES_5:
        return 5U;
    case FDCAN_DLC_BYTES_6:
        return 6U;
    case FDCAN_DLC_BYTES_7:
        return 7U;
    case FDCAN_DLC_BYTES_8:
        return 8U;
    case FDCAN_DLC_BYTES_12:
        return 12U;
    case FDCAN_DLC_BYTES_16:
        return 16U;
    case FDCAN_DLC_BYTES_20:
        return 20U;
    case FDCAN_DLC_BYTES_24:
        return 24U;
    case FDCAN_DLC_BYTES_32:
        return 32U;
    case FDCAN_DLC_BYTES_48:
        return 48U;
    case FDCAN_DLC_BYTES_64:
        return 64U;
    default:
        return 0U;
    }
}

/*
 * CAN 초기화 (필터 및 Start)
 *  - Baudrate, Nominal/Data Timing 은 CubeMX 에서 500kbps 기준으로 설정해 두고
 *    이 함수에서는 필터와 Notification, Start 정도만 담당하는 형태를 권장.
 *  - 예)  0x1801xxxx (Extended ID) 대역을 허용하도록 필터 설정 가능.
 */
static int32_t Driver_CAN_Module_Initialize(uint32_t arg) {
    UNUSED(arg);

    if (Driver_CAN_Module_State & WD_STATE_INITIALIZED) {
        return WD_CODE_OK;
    }

    /* FDCAN 필터/BitTiming 추가 설정 */
    {
        FDCAN_FilterTypeDef sFilter;
        /* 1) 조합 패킷 ID 범위(0x18018000 ~ 0x18018FFF)만 RxFIFO0로 수신하는 확장 ID Range 필터 */
        memset(&sFilter, 0, sizeof(sFilter));
        sFilter.IdType = FDCAN_EXTENDED_ID;             /* 29-bit ID */
        sFilter.FilterIndex = 0;                        /* 필터 인덱스 0 사용 */
        sFilter.FilterType = FDCAN_FILTER_RANGE;        /* ID1 ~ ID2 범위 */
        sFilter.FilterConfig = FDCAN_FILTER_TO_RXFIFO0; /* 매칭 시 Rx FIFO0에 저장 */
        sFilter.FilterID1 = CAN_COMPOSITE_BASE_ID;      /* 0x18018000 */
        sFilter.FilterID2 = CAN_COMPOSITE_LAST_ID;      /* 0x18018FFF */

        if (HAL_FDCAN_ConfigFilter(CAN_HANDLE, &sFilter) != HAL_OK) {
            WD_LOG_ERROR("CAN: ConfigFilter failed");
            return WD_CODE_ERROR;
        }

        /* 예시: Global Filter - 모든 메시지는 수신 허용 (프로토콜 레이어에서 ID 필터링) */
        if (HAL_FDCAN_ConfigGlobalFilter(CAN_HANDLE, FDCAN_REJECT, FDCAN_REJECT,
                                         FDCAN_FILTER_REMOTE, FDCAN_FILTER_REMOTE) != HAL_OK) {
            WD_LOG_ERROR("CAN: ConfigGlobalFilter failed");
            return WD_CODE_ERROR;
        }

        /* 프로젝트 정책에 맞게 29bit ID 필터 추가 (예: 0x18010000 ~ 0x1801FFFF) 위치 */
        /* HAL_FDCAN_ConfigFilter(...); */
    }

    if (HAL_FDCAN_Start(CAN_HANDLE) != HAL_OK) {
        WD_LOG_ERROR("CAN: Start failed");
        return WD_CODE_ERROR;
    }

    /* Rx FIFO0 새 메시지 인터럽트 활성화
	 *  - 지금 구조는 Thread에서 Polling(GET RxFifoFillLevel, GetRxMessage) 하므로
	 *    꼭 필요하지는 않지만, HAL 내부 상태 유지를 위해 켜두어도 무방.
	 */
    if (HAL_FDCAN_ActivateNotification(CAN_HANDLE, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK) {
        WD_LOG_ERROR("CAN: ActivateNotification failed");
        return WD_CODE_ERROR;
    }

    /* 변수 초기화	*/
    {
        wd_can_echo_mode = false; // 에코 모드 끄기
    }

    Driver_CAN_Module_State |= WD_STATE_INITIALIZED;

    WD_LOG_INFO("CAN: Initialized");

    return WD_CODE_OK;
}

/*
 * CAN 프레임 송신 (FDCAN 29-bit Extended ID, Data frame)
 *  - 조합(Composite) 패킷에서 사용하는 ID (0x1801xxxx)는 29bit Extended ID 이므로
 *    항상 FDCAN_EXTENDED_ID 를 사용.
 *  - 상위 프로토콜에서 1개 논리 패킷(최대 1024B)을 여러 프레임으로 쪼개어
 *    이 함수를 반복 호출하게 됨.
 */
static int32_t Driver_CAN_Module_Send(uint32_t id, const uint8_t *data, uint8_t len_bytes) {
    FDCAN_TxHeaderTypeDef txHeader = {0};
    uint32_t dlc_code;
    uint8_t dlc_bytes;
    uint8_t tx_buf[64];

    if (!(Driver_CAN_Module_State & WD_STATE_INITIALIZED)) {
        WD_LOG_ERROR("CAN: Send before Initialize");
        return WD_CODE_ERROR;
    }

    if ((data == NULL) && (len_bytes > 0U)) {
        WD_LOG_ERROR("CAN: Send data NULL");
        return WD_CODE_ERROR;
    }

    if (len_bytes > 64U) {
        WD_LOG_ERROR("CAN: Send len too large [%u]", (unsigned int)len_bytes);
        return WD_CODE_ERROR;
    }

    /* DLC 코드 및 실제 전송 바이트 수 계산 */
    dlc_code = CAN_DLC_FromLength(len_bytes);
    dlc_bytes = CAN_Length_FromDLC(dlc_code);

    if (dlc_bytes == 0U && len_bytes > 0U) {
        WD_LOG_ERROR("CAN: Invalid DLC calc [len=%u]", (unsigned int)len_bytes);
        return WD_CODE_ERROR;
    }

    /* 송신 버퍼 구성: 유효 데이터 + 패딩 0 */
    if ((data != NULL) && (len_bytes > 0U)) {
        memcpy(tx_buf, data, len_bytes);
    }
    if (dlc_bytes > len_bytes) {
        memset(&tx_buf[len_bytes], 0x00, (size_t)(dlc_bytes - len_bytes));
    }
    //	for(int i= 0; i < len_bytes; i++)
    //	{
    //		printf("%02x ",data[i]);
    //	}
    //	printf("\r\n");

    txHeader.Identifier = id;
    txHeader.IdType = FDCAN_EXTENDED_ID; /* 29-bit Extended ID 사용 */
    txHeader.TxFrameType = FDCAN_DATA_FRAME;
    txHeader.DataLength = dlc_code;
    txHeader.ErrorStateIndicator = FDCAN_ESI_ACTIVE;
    txHeader.BitRateSwitch = FDCAN_BRS_ON; //FDCAN_BRS_OFF;
    txHeader.FDFormat = FDCAN_FD_CAN;      /* FD 사용시 변경 가능 */
    txHeader.TxEventFifoControl = FDCAN_NO_TX_EVENTS;
    txHeader.MessageMarker = 0;

    if (HAL_FDCAN_AddMessageToTxFifoQ(CAN_HANDLE, &txHeader, tx_buf) != HAL_OK) {
        WD_LOG_ERROR("CAN: AddMessageToTxFifoQ failed");
        return WD_CODE_ERROR;
    }

    return WD_CODE_OK;
}

/*
 * CAN 프레임 수신 (Rx FIFO0에서 하나 읽기) – Polling용
 *  - Thread_CAN → wd_can_data.Process() → Rx_Ops() → 여기로 들어옴.
 *  - 1회 호출당 최대 1개의 프레임만 읽고, 없으면 0 리턴.
 */
static int32_t Driver_CAN_Module_Receive(uint32_t *id, uint8_t *data, uint8_t *dlc) {
    FDCAN_RxHeaderTypeDef rxHeader = {0};

    if (!(Driver_CAN_Module_State & WD_STATE_INITIALIZED)) {
        return WD_CODE_ERROR;
    }

    if (HAL_FDCAN_GetRxFifoFillLevel(CAN_HANDLE, FDCAN_RX_FIFO0) == 0) {
        return 0; /* 수신 없음 */
    }

    if (HAL_FDCAN_GetRxMessage(CAN_HANDLE, FDCAN_RX_FIFO0, &rxHeader, data) != HAL_OK) {
        WD_LOG_ERROR("CAN: GetRxMessage failed");
        return WD_CODE_ERROR;
    }

    /* ID 복사 */
    if (id != NULL) {
        *id = rxHeader.Identifier;
    }
    uint8_t dlc_code = (uint8_t)rxHeader.DataLength;
    uint8_t len_bytes = CAN_Length_FromDLC(dlc_code);

    if (dlc != NULL) {
        *dlc = dlc_code;
    }

    CAN_RxCount++;

    return (int32_t)len_bytes;
}

/* 수신 카운트 반환 (옵션) */
static int32_t Driver_CAN_Module_GetRxCount(void) {
    return (int32_t)CAN_RxCount;
}

/*********************************************************************************************************************
 *  wd_can_module_t instance
 *********************************************************************************************************************/

wd_can_module_t wd_can_module = {
    .Initialize = Driver_CAN_Module_Initialize,
    .Send = Driver_CAN_Module_Send,
    .Receive = Driver_CAN_Module_Receive,
    .GetRxCount = Driver_CAN_Module_GetRxCount,
    .State = &Driver_CAN_Module_State,
};

#endif /* RTE_COMPONENT_CAN && WD_CAN_CONTROLLER_FDCAN */
