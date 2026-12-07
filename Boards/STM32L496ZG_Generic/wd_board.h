/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    wd_board.h   (board : STM32L496ZG_Generic - L4 example configuration, build verified, no board test)
 * @brief   Board / MCU mapping for the WD Library on STM32L496ZG
 *          - MCU vendor headers (CubeMX generated peripheral headers)
 *          - HAL handle mapping used by WD_Library modules
 *          - GPIO pin mapping (RTE_PORT_xxx)
 *
 *  EXAMPLE VALUES : no physical reference board. Handles follow the CubeMX default names of the
 *  L496 peripherals, pins are placeholders on ports A..G - set them to the wiring of your board.
 ******************************************************************************/
#ifndef WD_CONFIG_WD_BOARD_H
#define WD_CONFIG_WD_BOARD_H

/***************************************************************************************************************************************************************
 **********  MCU / CubeMX peripheral headers
 **************************************************************************************************************************************************************/
#include "main.h"
#include "cmsis_os2.h"
#include "dma.h"
#include "usart.h"
#include "quadspi.h"
#if (RTE_COMPONENT_CAN)
#include "can.h"
#endif
#if !defined(RTE_PLATFORM_TIME_RTC) || (RTE_PLATFORM_TIME_RTC)
#include "rtc.h"
#endif
#include "spi.h"
#include "tim.h"
#include "gpio.h"
#if (RTE_COMPONENT_THERMOMETER_NTC) || (RTE_COMPONENT_ADC_INTERNAL)
#include "adc.h"
#endif

/***************************************************************************************************************************************************************
 **********  HAL handle mapping
 **************************************************************************************************************************************************************/
/*--------------- Platform Time (us timer) ---------------*/
/* timer instances (wd_drv_timer->Attach) need CC1 + 32-bit counter (TIM2 / TIM5) and _hal_callbacks.c; TIM7 : counter only */
#define RTE_PLATFORM_TIME_HANDLE        htim7
#define RTE_PLATFORM_TIME_REGISTER      TIM7
#define RTE_PLATFORM_TIME_IRQ           TIM7_IRQn
#define RTE_PLATFORM_TIME_TICK          1000000
#define RTE_PLATFORM_TIME_INSTANCE_SIZE 10
#define RTE_PLATFORM_TIME_LATENCY       4
#define RTE_PLATFORM_TIME_MINIMUM_TIME  (10 + RTE_PLATFORM_TIME_LATENCY)

/*--------------- NTC thermometer circuit (example values : replace with the board circuit) (_wd_ntc : EXCITATION -> SERIES_R -> node -> NTC -> GND) ---------------*/
#define RTE_COMPONENT_THERMOMETER_NTC_R25_OHM      10000.0f /* NTCALUG02A103F161A */
#define RTE_COMPONENT_THERMOMETER_NTC_BETA         3435.0f  /* B25/85 */
#define RTE_COMPONENT_THERMOMETER_NTC_SERIES_OHM   330.0f   /* R246 */
#define RTE_COMPONENT_THERMOMETER_NTC_EXCITATION_V 3.0f     /* LM4040 3.0 V reference */
#define RTE_COMPONENT_THERMOMETER_NTC_ADC_VREF_V   3.3f     /* VDDA */

/*--------------- RTC : clock source from CubeMX (WD_RTC_CLOCK_CUBEMX, default) ---------------*/

/*--------------- start-up (Template _main.c) ---------------*/
#define WD_BOARD_VECTOR_TABLE 0x08010800UL /* application behind the bootloader (+ 2 KB firmware header) : see wd_memory_map.h */
/* CubeMX peripheral init calls of this board (MX_xxx_Init) - example list */
#if (RTE_COMPONENT_THERMOMETER_NTC) || (RTE_COMPONENT_ADC_INTERNAL)
#define WD_BOARD_MX_ADC_INIT() MX_ADC1_Init()
#else
#define WD_BOARD_MX_ADC_INIT() ((void)0)
#endif
#if !defined(RTE_PLATFORM_TIME_RTC) || (RTE_PLATFORM_TIME_RTC)
#define WD_BOARD_MX_RTC_INIT() MX_RTC_Init()
#else
#define WD_BOARD_MX_RTC_INIT() ((void)0)
#endif
#if (RTE_COMPONENT_CAN)
#define WD_BOARD_MX_CAN_INIT() MX_CAN1_Init()
#else
#define WD_BOARD_MX_CAN_INIT() ((void)0)
#endif
#define WD_BOARD_MX_INIT()      \
    do {                        \
        MX_GPIO_Init();         \
        MX_DMA_Init();          \
        WD_BOARD_MX_ADC_INIT();         \
        WD_BOARD_MX_CAN_INIT();         \
        MX_QUADSPI_Init();      \
        WD_BOARD_MX_RTC_INIT();          \
        MX_SPI1_Init();         \
        MX_TIM7_Init();         \
        MX_UART5_Init();        \
        MX_USART1_UART_Init();  \
    } while (0)

/*--------------- Console UART (_wd_uart : wd_uart_console_open) ---------------*/
#define RTE_PLATFORM_CONSOLE_UART_HANDLE (&huart1)    /* any HAL UART handle : USART / UART / LPUART */
#define RTE_PLATFORM_CONSOLE_UART_IRQ    USART1_IRQn  /* Template : interrupt priority */

/*--------------- Component / service HAL handles (differences from the module defaults) ---------------*/
#define RTE_COMPONENT_INTERFACE_ETHERNET_DRIVER_HANDLE (&hspi1)    /* W6100 (L496 : SPI1..3)  */
#define RTE_SERVICE_PROTOCOL_FACTORY_UART_HANDLE       (&huart5)
#define RTE_SERVICE_PROTOCOL_FACTORY_UART_DMA_IRQ      DMA2_Channel2_IRQn /* UART5_RX : DMA2 channel 2 */
#define RTE_COMPONENT_NVM_NOR_FLASH_DQ2_GPIO_PORT      GPIOE       /* QUADSPI IO2 : PE14 AF10 */
#define RTE_COMPONENT_NVM_NOR_FLASH_DQ2_PIN            GPIO_PIN_14
#define RTE_COMPONENT_NVM_NOR_FLASH_DQ2_AF             GPIO_AF10_QUADSPI
/* defaults that fit this board : hrtc, htim7, hqspi (NOR), hadc1 (NTC), hcan1 (bxCAN) */

/* fatal board error called by components when a HAL init fails (default : CubeMX Error_Handler()) */
//#define WD_BOARD_ERROR_HANDLER()                                              Error_Handler()

/*--------------- Hardware option ---------------*/
#define RTE_HW_DDS_USE_OSC 1

/*--------------- Valid memory ranges (used by wd_core_is_valid_address) {start, end} ---------------*/
#define WD_BOARD_MEMORY_RANGES                                   \
    {0x20000000u, 0x2004FFFFu},     /* SRAM1 256KB + SRAM2 64KB */ \
        {0x10000000u, 0x1000FFFFu}, /* SRAM2 64KB (alias)     */ \
        {0x08000000u, 0x080FFFFFu}, /* Internal Flash 1MB     */ \
        {0x90000000u, 0x9FFFFFFFu}, /* QUADSPI (memory mapped) */ \
        {0xC0000000u, 0xCFFFFFFFu}, /* External NVM (MMU address space) */

/***************************************************************************************************************************************************************
 **********  Pinout (RTE_PORT_xxx : WD_Pxx | ON/OFF polarity | direction/pull)
 **********  PLACEHOLDER VALUES : replace them with the wiring of your board (ports A..G of the L496ZG).
 **************************************************************************************************************************************************************/
#define RTE_PORT_DEBUG_SWO                                                     \
    (uint32_t)((WD_PB_3) | WD_GPIO_ON_SET_OFF_CLEAR | WD_GPIO_DIR_PERIPHERAL | \
               WD_GPIO_SPEED_HIGH | WD_GPIO_TYPE_PUSH_PULL | WD_GPIO_PULL_UP)

#define RTE_CONFIG_IDLE_PIN_NC 0


/* soft SPI (DigiPOT, DDS, ADC control) */
#define RTE_PORT_SW_SPI_MISO \
    (uint32_t)((WD_PC_3) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_INPUT_PULL_UP)
#define RTE_PORT_SW_SPI_MOSI \
    (uint32_t)((WD_PC_2) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_SW_SPI_SCLK \
    (uint32_t)((WD_PC_1) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_SW_SPI_DDS_CS \
    (uint32_t)((WD_PD_0) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_SW_SPI_DDS_SUB_CS \
    (uint32_t)((WD_PD_1) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_SW_SPI_ADC_CS \
    (uint32_t)((WD_PD_2) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_SW_SPI_DIGIPOT_CS \
    (uint32_t)((WD_PC_13) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)

/* W6100 (SPI1) */
#define RTE_PORT_W6100_CS \
    (uint32_t)((WD_PA_4) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_W6100_RESET \
    (uint32_t)((WD_PC_4) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)

/* soft I2C (MCP23017) */
#if (RTE_COMPONENT_IO_EXPANDER_MCP23017)
#define RTE_PORT_SW_I2C_SDA \
    (uint32_t)((WD_PF_0) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_SW_I2C_SCL \
    (uint32_t)((WD_PF_1) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#endif

/**************************************************************************************************************************************************************
 **********  LL driver configuration (LL init structures are used by DS18B20 / GPIO helpers)
 **************************************************************************************************************************************************************/
#ifndef USE_FULL_LL_DRIVER
#define USE_FULL_LL_DRIVER
#endif

#endif /* WD_CONFIG_WD_BOARD_H */
