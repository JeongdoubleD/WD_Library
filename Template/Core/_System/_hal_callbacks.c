/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _hal_callbacks.c : HAL global callbacks of the project (Template, 3.0.0)
 *
 *  The HAL callbacks (HAL_xxx_Callback) are global : only one definition per project. The library does not
 *  define them; it provides handlers that the project calls from here. Add the project's own handling
 *  (other UARTs, SPIs, CAN instances ...) to the same functions.
 *  Copy this file to the project (Core/_System) and keep only what the project uses.
 */

#include "_main.h"

/* ----------------------------------------------------------------------------- TIM (timer instances : wd_drv_timer->Attach) */
void HAL_TIM_OC_DelayElapsedCallback(TIM_HandleTypeDef *htim) {
    if (htim->Instance == RTE_PLATFORM_TIME_REGISTER) {
        wd_time_timer_driver_handler();
    }
}

/* ----------------------------------------------------------------------------- UART (_wd_uart channels) */
#if (RTE_PLATFORM_UART)
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    wd_uart_rx_cplt_handler(huart); /* ignored for handles without a wd_uart channel */
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart) {
    wd_uart_error_handler(huart);
}
#endif

/* ----------------------------------------------------------------------------- CAN (bxCAN : L4, F4 ...) */
#if (RTE_COMPONENT_CAN) && (WD_CAN_CONTROLLER_BXCAN)
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
    wd_can_rx_fifo0_handler(hcan);
}
#endif

/* ----------------------------------------------------------------------------- SPI (AD4134 ADC data capture) */
#if (RTE_COMPONENT_ADC_AD4134)
void HAL_SPI_RxHalfCpltCallback(SPI_HandleTypeDef *hspi) {
    wd_ad4134_spi_rx_half_handler(hspi); /* ignored for other SPI handles */
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi) {
    wd_ad4134_spi_rx_cplt_handler(hspi);
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi) {
    wd_ad4134_spi_error_handler(hspi);
}
#endif

/* ----------------------------------------------------------------------------- QSPI (NOR Flash) */
#if (RTE_COMPONENT_NVM_NOR_FLASH)
void HAL_QSPI_StatusMatchCallback(QSPI_HandleTypeDef *hqspi) {
    wd_nor_qspi_status_match_handler(hqspi);
}

void HAL_QSPI_ErrorCallback(QSPI_HandleTypeDef *hqspi) {
    wd_nor_qspi_error_handler(hqspi);
}
#endif
