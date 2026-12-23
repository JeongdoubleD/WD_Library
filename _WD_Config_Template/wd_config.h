/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    wd_config.h    (TEMPLATE - family neutral : copy into Core/_Config and fill in; every board value here is a placeholder.
 *  Complete board examples : Boards/STM32H743XI_Ref (H7), Boards/STM32L496ZG_Generic (L4))
 * @brief   WD Library feature selection (RTE_xxx) and project parameters
 *
 *  - 1 : module compiled / enabled,  0 : disabled
 *  - Board / HAL handle mapping lives in wd_board.h
 *  - NVM layout lives in wd_memory_map.h
 ******************************************************************************/
#ifndef WD_CONFIG_WD_CONFIG_H
#define WD_CONFIG_WD_CONFIG_H

/***************************************************************************************************************************************************************
 **********  Project identity  (used by CLI / Firmware service / Environment defaults)
 **************************************************************************************************************************************************************/
#define RTE_CONFIG_PLATFORM_NAME      "WD-STM32L496"
#define RTE_CONFIG_FIRMWARE_VERSION   "WD Application 1.0.0"
#define RTE_CONFIG_BOOTLOADER_VERSION "WD Bootloader 1.0.0"
#define RTE_CONFIG_HARDWARE_VERSION   1
#define RTE_CONFIG_MEMORY_MAP_VERSION 100 /// V1.00

/* Software type : RTE_SOFTWARE_TYPE_APPLICATON / RTE_SOFTWARE_TYPE_BOOTLOADER  (macros in wd_def.h) */
#define RTE_CONFIG_SOFTWARE_VERSION                                              \
    RTE_SOFTWARE_VERSION(RTE_SOFTWARE_TYPE_APPLICATON, RTE_SOFTWARE_BUILD_DEBUG, \
                         RTE_SOFTWARE_LEVEL_NORMAL)
#define RTE_CONFIG_SOFTWARE_TYPE  RTE_SOFTWARE_TYPE(RTE_CONFIG_SOFTWARE_VERSION)
#define RTE_CONFIG_SOFTWARE_BUILD RTE_SOFTWARE_BUILD(RTE_CONFIG_SOFTWARE_VERSION)
#define RTE_CONFIG_SOFTWARE_LEVEL RTE_SOFTWARE_LEVEL(RTE_CONFIG_SOFTWARE_VERSION)

/***************************************************************************************************************************************************************
 **********  Debug / Console
 **************************************************************************************************************************************************************/
#define RTE_DEBUG          1
#define RTE_DRV_VALIDATION 0

#ifndef WD_CONF_CONSOLE_LEVEL_COMPILE
#define WD_CONF_CONSOLE_LEVEL_COMPILE \
    WD_CONSOLE_LEVEL_MOTORMOUTH // WD_CONSOLE_LEVEL_SILENT ~ WD_CONSOLE_LEVEL_MOTORMOUTH
#endif
/* #define WD_CONF_CMSIS_DSP 0  // 0 : wd.h does not include arm_math.h (project without CMSIS-DSP, e.g. bootloader) */
#ifndef WD_CONF_CONSOLE_LEVEL_DEFAULT
#define WD_CONF_CONSOLE_LEVEL_DEFAULT WD_CONSOLE_LEVEL_MOTORMOUTH
#endif

#define RTE_PLATFORM_RTT           0
#define RTE_FPU_TYPE               2 // fpu_t : 2 = float (f32), otherwise double (f64)
#define WD_CONF_DMA_ALIGNMENT_SIZE 32

#define RTE_COMPONENT_CLI_TERMINAL (Console)

#define WD_CONF_DEVICE_DIAGNOSIS 1
#if WD_CONF_DEVICE_DIAGNOSIS
#define WD_CONF_DEVICE_DIAGNOSIS_CHECK_COMPILER      1
#define WD_CONF_DEVICE_DIAGNOSIS_CHECK_FUNCTION_LIST 0
#endif

/***************************************************************************************************************************************************************
 **********  Peripheral driver instances
 **************************************************************************************************************************************************************/
#define RTE_Drivers_GPIO
#define RTE_Drivers_NVIC
#define RTE_Drivers_DEBUG

#define RTE_Drivers_SPI1
#define RTE_Drivers_SPI2
#define RTE_Drivers_SPI3
#define RTE_Drivers_SPI4
#define RTE_Drivers_SPI5
#define RTE_Drivers_SPI6

#define RTE_Drivers_USART1
#define RTE_Drivers_USART2
#define RTE_Drivers_USART3
#define RTE_Drivers_USART4
#define RTE_Drivers_USART5
#define RTE_Drivers_USART6
#define RTE_Drivers_USART7
#define RTE_Drivers_USART8
#define RTE_Drivers_USART9
#define RTE_Drivers_USART10
#define RTE_Drivers_USART21

/***************************************************************************************************************************************************************
 **********  Platform  (core modules of _WD_Core are always built : interface / print / time / gpio / toolkit / buffers)
 **************************************************************************************************************************************************************/
#define RTE_PLATFORM_UART         1 // UART channels on HAL handles + UART console (_wd_uart)
#define RTE_PLATFORM_PRINT_TELNET 0 // Telnet console back-end (_Component_Ethernet/_wd_eth_telnet)
#define RTE_PLATFORM_FFT          0
#define RTE_PLATFORM_TIME_RTC     1 // 0 : no RTC (CubeMX without RTC) - calendar = software seconds counter, lost at reset

/***************************************************************************************************************************************************************
 **********  Drivers
 **************************************************************************************************************************************************************/
#define RTE_DRIVERS_SPI_SOFT     1
#define RTE_DRIVERS_I2C_SOFT     1
#define RTE_DRIVERS_BLOCK_DEVICE 1
#define RTE_DRIVERS_GPIO_FUNC    1
#define RTE_DRIVERS_I2C_BUS      0 // I2C bus interface for chip drivers : soft I2C / HAL I2C adapters (4.1.0)

/***************************************************************************************************************************************************************
 **********  Components
 **************************************************************************************************************************************************************/
#define RTE_COMPONENT_CLI 0 /* CLI service : not part of this distribution */

#define RTE_COMPONENT_ADC 0
#if RTE_COMPONENT_ADC
#define RTE_COMPONENT_ADC_AD4134   0 // AD4134 (= AD7134) : chip driver + data capture (measurement = project)
#define RTE_COMPONENT_ADC_INTERNAL 1 // MCU ADC (NTC thermometer)
#define RTE_COMPONENT_ADC_ADC161S626 0 // TI ADC161S626 16 bit differential ADC (soft SPI, 4.1.0, board check not done)
#define RTE_COMPONENT_ADC_ADS8361    0 // TI ADS8361 16 bit 4 input ADC (GPIO, 4.1.0, board check not done)
#endif

#define RTE_COMPONENT_DDS 0
#if RTE_COMPONENT_DDS
#define RTE_COMPONENT_DDS_AD9837 1 // AD9837 chip driver (operation : MCLK source, waveform = project)
#endif

#define RTE_COMPONENT_IO_EXPANDER 0
#if RTE_COMPONENT_IO_EXPANDER
#define RTE_COMPONENT_IO_EXPANDER_MCP23017 0
#endif

#define RTE_COMPONENT_DIGIPOT 0
#if RTE_COMPONENT_DIGIPOT
#define RTE_COMPONENT_DIGIPOT_AD5235 1
#endif

#define RTE_COMPONENT_THERMOMETER 0
#if RTE_COMPONENT_THERMOMETER
#define RTE_COMPONENT_THERMOMETER_DS18B20 0 // 1-Wire DS18B20  (exclusive with NTC)
#define RTE_COMPONENT_THERMOMETER_NTC     1 // internal ADC + NTC
#endif

#define RTE_COMPONENT_SENSOR 0 // chip sensors (4.1.0, board check not done)
#if RTE_COMPONENT_SENSOR
#define RTE_COMPONENT_SENSOR_SHT7X    0 // Sensirion SHT71 / SHT75 temperature / humidity (2-wire GPIO)
#define RTE_COMPONENT_SENSOR_MLX90614 0 // Melexis MLX90614 IR thermometer (I2C bus, SMBus)
#define RTE_COMPONENT_SENSOR_LIS3DH   0 // ST LIS3DH 3-axis accelerometer (I2C bus)
#define RTE_COMPONENT_SENSOR_OPCR1    0 // Alphasense OPC-R1 particle counter (SPI, GPIO)
#endif

#define RTE_COMPONENT_EEPROM 0 // chip EEPROM (4.1.0, board check not done)
#if RTE_COMPONENT_EEPROM
#define RTE_COMPONENT_EEPROM_24XX 0 // 24xx I2C EEPROM (24LC256 / 24LC512 ...)
#endif

#define RTE_COMPONENT_EXT_RTC 0 // external RTC chips (4.1.0, board check not done; MCU RTC : RTE_PLATFORM_TIME_RTC)
#if RTE_COMPONENT_EXT_RTC
#define RTE_COMPONENT_EXT_RTC_DS1302 0 // Maxim DS1302 (3-wire GPIO)
#endif


#define RTE_COMPONENT_FLASH_INTERNAL 1
#define RTE_COMPONENT_I_FLASH        1
#if RTE_COMPONENT_I_FLASH
#define RTE_COMPONENT_BLOCK_DEVICE_I_FLASH 1
#endif

#define RTE_COMPONENT_NVM_NOR_FLASH 0 // QSPI NOR  (exclusive with NAND)
#if RTE_COMPONENT_NVM_NOR_FLASH
#define RTE_COMPONENT_NVM_NOR_FLASH_CHIP WD_NOR_CHIP_XT25F16B // chip table in _wd_nor.h
#endif
#define RTE_COMPONENT_NVM_NAND_FLASH 0 // QSPI NAND (exclusive with NOR)
#if RTE_COMPONENT_NVM_NAND_FLASH
#define RTE_COMPONENT_BLOCK_DEVICE_NAND_FLASH_W25N04KBZEIR 1
#endif
#define RTE_NVM_DATA_FLASH 0

#define RTE_COMPONENT_SDRAM 0
#if RTE_COMPONENT_SDRAM
#define RTE_COMPONENT_SDRAM_IS42S32800G 1
#endif

#define RTE_COMPONENT_CAN 0

#define RTE_COMPONENT_NETWORK 0
#if RTE_COMPONENT_NETWORK
#define RTE_COMPONENT_INTERFACE_ETHERNET       0
#define RTE_COMPONENT_INTERFACE_ETHERNET_W6100 1
#define RTE_COMPONENT_INTERFACE_ETHERNET_DEBUG 0
#define RTE_COMPONENT_PROTOCOL_FACTORY         0 // firmware download (Z-Modem style) protocol
#endif

/***************************************************************************************************************************************************************
 **********  Services
 **************************************************************************************************************************************************************/
#define RTE_RTOS 1
#if RTE_RTOS
#define RTE_RTOS_THREAD_NUMBER_MAX    10
#define RTE_RTOS_THREAD_NUMBER        8
#define RTE_RTOS_MUTEX_TIMEOUT        10000 // 10 s
#define RTE_RTOS_MUTEX_PRINT          1
#define RTE_RTOS_MESSAGEQUEUE_TIMEOUT 1000
#define RTE_RTOS_THREAD_MINUS_NUMBER  4
#endif

#define RTE_SERVICE_NET_BLE      0
#define RTE_SERVICE_NET_CAN      0
#define RTE_SERVICE_NET_ETHERNET 0
#define RTE_SERVICE_NET_S2E      0
#define RTE_SERVICE_NET_SERIAL   0
#define RTE_SERVICE_NET_WIFI     0

#define RTE_SERVICE_NET_RX_INTER_OCTET_TIMEOUT 5
#define RTE_SERVICE_NET_RX_FRAME_TIMEOUT       250
#define RTE_SERVICE_NET_QUEUE_SIZE             16

#define RTE_SERVICE_MMU      1
#define RTE_SERVICE_FIRMWARE 0

/***************************************************************************************************************************************************************
 **********  RTOS package selection (CMSIS-RTOS2 on FreeRTOS)
 **************************************************************************************************************************************************************/
#define RTE_CMSIS_RTOS2
#define RTE_CMSIS_RTOS2_FreeRTOS
#define RTE_RTOS_FreeRTOS_CONFIG_RTOS2
#define RTE_RTOS_FreeRTOS_CORE

/***************************************************************************************************************************************************************
 **********  Watchdog / work buffer (library hooks, optional)
 **************************************************************************************************************************************************************/
/* #define WD_WDT_REFRESH()                          HAL_IWDG_Refresh(&hiwdg)   // watchdog refresh inside long library loops (default : nothing) */
/* #define WD_CONF_CORE_SCRATCH_SIZE        (32768U)                   // only when _WD_System is NOT used (core default scratch buffer) */
/* #define WD_REGISTER_USER_EVENT_NUMBER    8                          // wd_reg_system->EVT_User[] count (application events, last member : no other register moves) */
/* #define WD_REGISTER_USER_STATUS_NUMBER   4                          // wd_reg_status->Status_User[] count */
/* #define WD_CONF_FW_ACTIVATE_DELAY_MS     500U                       // Template _Thread.c : FOTA activate delay (response first, then save + reset) */

/***************************************************************************************************************************************************************
 **********  Project (application) specific configuration
 **************************************************************************************************************************************************************/
/* Add application RTE_APPLICATION_xxx options here. The WD Library never references them. */

#endif /* WD_CONFIG_WD_CONFIG_H */
