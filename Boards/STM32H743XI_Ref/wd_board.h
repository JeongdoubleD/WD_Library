/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    wd_board.h   (board : STM32H743XI_Ref - reference board configuration)
 * @brief   Board / MCU mapping for the WD Library
 *          - MCU vendor headers (CubeMX generated peripheral headers)
 *          - HAL handle mapping used by WD_Library modules
 *          - GPIO pin mapping (RTE_PORT_xxx)
 *          - MX_Device / RTE_Device style peripheral description
 *
 *  Reference board : STM32H743XI (example values)
 *  Everything in this file is project / board specific.
 ******************************************************************************/
#ifndef WD_CONFIG_WD_BOARD_H
#define WD_CONFIG_WD_BOARD_H

/***************************************************************************************************************************************************************
 **********  MCU / CubeMX peripheral headers
 **************************************************************************************************************************************************************/
#include "main.h"
#include "cmsis_os2.h"
#include "dma.h"
#include "memorymap.h"
#include "fdcan.h"
#include "usart.h"
#include "quadspi.h"
#if !defined(RTE_PLATFORM_TIME_RTC) || (RTE_PLATFORM_TIME_RTC)
#include "rtc.h"
#endif
#include "spi.h"
#include "tim.h"
#include "gpio.h"
#include "fmc.h"
#if (RTE_COMPONENT_THERMOMETER_NTC) || (RTE_COMPONENT_ADC_INTERNAL)
#include "adc.h"
#endif

/***************************************************************************************************************************************************************
 **********  HAL handle mapping  (moved from _Components.h)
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

/*--------------- NTC thermometer circuit (_wd_ntc : EXCITATION -> SERIES_R -> node -> NTC -> GND) ---------------*/
#define RTE_COMPONENT_THERMOMETER_NTC_R25_OHM      10000.0f /* NTCALUG02A103F161A */
#define RTE_COMPONENT_THERMOMETER_NTC_BETA         3435.0f  /* B25/85 */
#define RTE_COMPONENT_THERMOMETER_NTC_SERIES_OHM   330.0f   /* R246 */
#define RTE_COMPONENT_THERMOMETER_NTC_EXCITATION_V 3.0f     /* LM4040 3.0 V reference */
#define RTE_COMPONENT_THERMOMETER_NTC_ADC_VREF_V   3.3f     /* VDDA */

/*--------------- RTC clock source when re-initialized (2.x : LSE) ---------------*/
#define RTE_PLATFORM_TIME_RTC_CLOCK WD_RTC_CLOCK_LSE

/*--------------- system register region (_wd_reg) : normal RAM (not defined) ---------------*/
/* The library reaches the registers through pointers - no fixed address needed. The 2.x names ".bss.ARM.__at_0x24001000"
 * / "...2000" are a Keil (armlink) convention : with GCC the "*(.bss*)" of the linker script takes them first, so 2.x
 * already ran them in normal .bss. Fixed addresses (only if a tool reads them by address) : see _wd_reg.c.
 * #define RTE_SYSTEM_REGISTER_REGION_SECTION ".wd_reg_region"
 * #define RTE_SYSTEM_REGISTER_ALIAS_SECTION  ".wd_reg_alias" */

/*--------------- start-up (Template _main.c) ---------------*/
#define WD_BOARD_VECTOR_TABLE 0x08040800UL /* application behind the bootloader (+ 2 KB firmware header) */
/* CubeMX peripheral init calls of this board (MX_xxx_Init) */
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
#define WD_BOARD_MX_INIT()      \
    do {                        \
        WD_BOARD_MX_ADC_INIT();         \
        MX_DMA_Init();          \
        MX_FDCAN1_Init();       \
        MX_FMC_Init();          \
        MX_GPIO_Init();         \
        MX_QUADSPI_Init();      \
        WD_BOARD_MX_RTC_INIT();          \
        MX_SPI1_Init();         \
        MX_SPI2_Init();         \
        MX_SPI3_Init();         \
        MX_SPI6_Init();         \
        MX_TIM2_Init();         \
        MX_TIM5_Init();         \
        MX_TIM6_Init();         \
        MX_UART4_Init();        \
        MX_UART5_Init();        \
        MX_UART8_Init();        \
        MX_USART2_UART_Init();  \
        MX_USART1_UART_Init();  \
    } while (0)

/*--------------- Console UART (_wd_uart : wd_uart_console_open) ---------------*/
#define RTE_PLATFORM_CONSOLE_UART_HANDLE (&huart1)    /* any HAL UART handle : USART / UART / LPUART */
#define RTE_PLATFORM_CONSOLE_UART_IRQ    USART1_IRQn  /* Template : interrupt priority */

/*--------------- AD4134 ADC data capture (_wd_ad4134) : one SPI slave per DOUT + SCK pin for the synchronized start ---------------*/
#define RTE_COMPONENT_ADC_AD4134_CHANNELS     3
#define RTE_COMPONENT_ADC_AD4134_CH0_HANDLE   (&hspi1) /* V  */
#define RTE_COMPONENT_ADC_AD4134_CH0_SCK_PORT GPIOG    /* SPI1_SCK PG11 */
#define RTE_COMPONENT_ADC_AD4134_CH0_SCK_PIN  11U
#define RTE_COMPONENT_ADC_AD4134_CH1_HANDLE   (&hspi2) /* I  */
#define RTE_COMPONENT_ADC_AD4134_CH1_SCK_PORT GPIOD    /* SPI2_SCK PD3 */
#define RTE_COMPONENT_ADC_AD4134_CH1_SCK_PIN  3U
#define RTE_COMPONENT_ADC_AD4134_CH2_HANDLE   (&hspi3) /* DC */
#define RTE_COMPONENT_ADC_AD4134_CH2_SCK_PORT GPIOC    /* SPI3_SCK PC10 */
#define RTE_COMPONENT_ADC_AD4134_CH2_SCK_PIN  10U

/*--------------- Protocol_Factory (Y-modem download UART : RX DMA circular in CubeMX) ---------------*/
#define RTE_SERVICE_PROTOCOL_FACTORY_UART_HANDLE  (&huart8)
#define RTE_SERVICE_PROTOCOL_FACTORY_UART_DMA_IRQ DMA2_Stream7_IRQn

/*--------------- Component / service HAL handles ---------------*/
/* Every module has the default below (CubeMX handle names) as an #ifndef in its own header.
 * Define a macro here only when the board uses a different handle. Values are pointers. */
//#define RTE_PLATFORM_TIME_RTC_HANDLE                                          (&hrtc)       /* core   : _PF_Time (RTC)           */
//#define RTE_COMPONENT_NVM_NOR_FLASH_DRIVER_HANDLE                             (&hqspi)      /* MX66L2G45G                  */
//#define RTE_COMPONENT_NVM_NAND_FLASH_DRIVER_HANDLE                            (&hqspi)      /* W25N04KBZEIR                */
//#define RTE_COMPONENT_SDRAM_DRIVER_HANDLE                                     (&hsdram1)    /* IS42S32800G (FMC)           */
//#define RTE_COMPONENT_THERMOMETER_NTC_ADC_HANDLE                              (&hadc1)      /* NTC on internal ADC         */
//#define RTE_COMPONENT_THERMOMETER_DS18B20_UART_HANDLE                         (&huart4)     /* DS18B20 1-wire over UART    */
//#define RTE_COMPONENT_THERMOMETER_DS18B20_UART_REGISTER                       UART4
//#define RTE_COMPONENT_CAN_DRIVER_HANDLE                                       (&hfdcan1)    /* FDCAN                       */
//#define RTE_COMPONENT_INTERFACE_ETHERNET_DRIVER_HANDLE                        (&hspi6)      /* W6100 SPI                   */
//#define RTE_SERVICE_PROTOCOL_FACTORY_UART_HANDLE                              (&huart8)     /* factory / YMODEM UART       */

/* fatal board error called by components when a HAL init fails (default : CubeMX Error_Handler()) */
//#define WD_BOARD_ERROR_HANDLER()                                              Error_Handler()

/*--------------- Hardware option ---------------*/
#define RTE_HW_DDS_USE_OSC 1

/*--------------- Valid memory ranges (used by wd_core_is_valid_address) {start, end} ---------------*/
#define WD_BOARD_MEMORY_RANGES                                   \
    {0x00000000u, 0x0000FFFFu},     /* ITCM 64KB              */ \
        {0x20000000u, 0x2001FFFFu}, /* DTCM 128KB             */ \
        {0x24000000u, 0x2407FFFFu}, /* D1 AXI SRAM 512KB      */ \
        {0x30000000u, 0x30047FFFu}, /* D2 SRAM 288KB          */ \
        {0x38000000u, 0x3800FFFFu}, /* D3 SRAM4 64KB          */ \
        {0x38800000u, 0x38800FFFu}, /* BKPSRAM 4KB            */ \
        {0x08000000u, 0x081FFFFFu}, /* Internal Flash 2MB     */ \
        {0xC0000000u, 0xCFFFFFFFu}, /* External NVM 256MB (XIP) */

/***************************************************************************************************************************************************************
 **********  Pinout (RTE_PORT_xxx : WD_Pxx | ON/OFF polarity | direction/pull)
 **********  EXAMPLE VALUES of the reference STM32H743XI board : replace them with the wiring of your board.
 **********  Only the pins of the modules you enable are needed (README section 4 lists the modules).
 **************************************************************************************************************************************************************/
#define RTE_PORT_DEBUG_SWO                                                     \
    (uint32_t)((WD_PB_3) | WD_GPIO_ON_SET_OFF_CLEAR | WD_GPIO_DIR_PERIPHERAL | \
               WD_GPIO_SPEED_HIGH | WD_GPIO_TYPE_PUSH_PULL | WD_GPIO_PULL_UP)
#define RTE_CONFIG_IDLE_PIN_NC 0


#define RTE_PORT_LED_STATUS \
    (uint32_t)((WD_PB_0) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_LED_POWER \
    (uint32_t)((WD_PB_1) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_LED_ERROR \
    (uint32_t)((WD_PB_10) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_LED_RUN \
    (uint32_t)((WD_PB_11) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_LED_ADC \
    (uint32_t)((WD_PB_12) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_LED_DDS \
    (uint32_t)((WD_PB_13) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_LED_COMM \
    (uint32_t)((WD_PB_14) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)

#define RTE_PORT_CTRL_MUX_A \
    (uint32_t)((WD_PG_2) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_CTRL_MUX_B \
    (uint32_t)((WD_PG_3) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_CTRL_SHDN \
    (uint32_t)((WD_Pi_8) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_CTRL_VAC_AMP \
    (uint32_t)((WD_Pi_11) | WD_GPIO_ON_SET_OFF_CLEAR | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_CTRL_LDO_5VA \
    (uint32_t)((WD_PJ_11) | WD_GPIO_ON_SET_OFF_CLEAR | WD_GPIO_OUTPUT_PP_PULL_NONE)

#define RTE_PORT_SW_SPI_MISO \
    (uint32_t)((WD_PC_3) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_INPUT_PULL_UP)
#define RTE_PORT_SW_SPI_MOSI \
    (uint32_t)((WD_PF_10) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_SW_SPI_SCLK \
    (uint32_t)((WD_PH_3) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)

#define RTE_PORT_SW_SPI_DDS_CS                        \
    (uint32_t)((WD_PH_2) | WD_GPIO_ON_CLEAR_OFF_SET | \
               WD_GPIO_OUTPUT_PP_PULL_NONE) //	H/W BOARD	AD9837 SPI CS PIN
#define RTE_PORT_SW_SPI_DDS_SUB_CS                     \
    (uint32_t)((WD_PA_10) | WD_GPIO_ON_CLEAR_OFF_SET | \
               WD_GPIO_OUTPUT_PP_PULL_NONE) //	H/W BOARD	DDS_SPI_CS2 : AD9837 Sub Clock 공급 제어용 CS

#define RTE_PORT_SW_SPI_ADC_CS                         \
    (uint32_t)((WD_PD_12) | WD_GPIO_ON_CLEAR_OFF_SET | \
               WD_GPIO_OUTPUT_PP_PULL_NONE) //	H/W BOARD	AD4134 register SPI CS PIN

#define RTE_PORT_SW_SPI_DIGIPOT_CS                     \
    (uint32_t)((WD_PC_13) | WD_GPIO_ON_CLEAR_OFF_SET | \
               WD_GPIO_OUTPUT_PP_PULL_NONE) //	H/W BOARD	DIGIPOT SPI CS PIN

#define RTE_PORT_W6100_CS \
    (uint32_t)((WD_PG_12) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_W6100_RESET \
    (uint32_t)((WD_PC_4) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)

#define RTE_PORT_MUX_CAP_SEL1 \
    (uint32_t)((WD_PK_3) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_MUX_CAP_SEL2 \
    (uint32_t)((WD_PK_4) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_MUX_CAP_SEL3 \
    (uint32_t)((WD_PK_5) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_MUX_CAP_SEL4 \
    (uint32_t)((WD_PK_6) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)

#define RTE_PORT_CTRL_FAN \
    (uint32_t)((WD_PK_7) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)

/* Soft I2C (MCP23017 IO expander) : not wired on this board revision. The pins below are the
 * wiring of the previous board and only an example - set them to the real wiring before use. */
#if (RTE_COMPONENT_IO_EXPANDER_MCP23017)
/* 2.x power-on values of the previous board : all outputs, LED off (GPIOA 0xFF), SW_LOGIC + MUX_A (GPIOB 0x11) */
#define RTE_COMPONENT_IO_EXPANDER_MCP23017_IODIRA 0x00
#define RTE_COMPONENT_IO_EXPANDER_MCP23017_IODIRB 0x00
#define RTE_COMPONENT_IO_EXPANDER_MCP23017_GPIOA  0xFF
#define RTE_COMPONENT_IO_EXPANDER_MCP23017_GPIOB  0x11
#define RTE_PORT_SW_I2C_SDA \
    (uint32_t)((WD_PC_7) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#define RTE_PORT_SW_I2C_SCL \
    (uint32_t)((WD_PC_9) | WD_GPIO_ON_CLEAR_OFF_SET | WD_GPIO_OUTPUT_PP_PULL_NONE)
#endif

/**************************************************************************************************************************************************************
 **********  LL driver configuration (LL init structures are used by DS18B20 / GPIO helpers)
 **************************************************************************************************************************************************************/
#ifndef USE_FULL_LL_DRIVER
#define USE_FULL_LL_DRIVER
#endif

#endif /* WD_CONFIG_WD_BOARD_H */
