/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    wd_config_check.h
 * @brief   Compile time check of the RTE switch combination in wd_config.h
 *
 *  Included by wd.h. A module used alone (README section 4) does not need this file.
 *  Each rule names the switches to change, so a wrong configuration stops at the first
 *  #error instead of failing later inside a module.
 *  _Tools/wd_config_matrix.sh builds the supported combinations.
 ******************************************************************************/
/* included by wd.h after wd_core.h; included alone it pulls wd_core.h first (config + MCU flags) */
#include "wd_core.h"

#ifndef WD_INCLUDE_WD_CONFIG_CHECK_H
#define WD_INCLUDE_WD_CONFIG_CHECK_H

/* ----------------------------------------------------------------------------- MCU family (wd_mcu.h, 2.2.0)
 * Modules written for one family's registers, or for a peripheral this MCU does not have.
 * Porting a module to the family removes its rule (PORTING.md "새 MCU 계열"). */
#if !(WD_MCU_HAS_DWT)
#error "WD core : the us time base (and soft SPI / I2C timing) needs the DWT cycle counter (Cortex-M3 or above)"
#endif
#if (RTE_COMPONENT_SDRAM) && !(WD_MCU_FAMILY_H7)
#error "RTE_COMPONENT_SDRAM : the IS42S32800G driver uses the STM32H7 FMC SDRAM controller and MDMA - set it to 0 on this MCU family"
#endif
#if (RTE_COMPONENT_CAN) && !((WD_MCU_HAS_FDCAN) || (WD_MCU_HAS_BXCAN))
#error "RTE_COMPONENT_CAN : the CAN component needs FDCAN or bxCAN; this MCU has neither - set RTE_COMPONENT_CAN / RTE_SERVICE_NET_CAN to 0"
#endif
#if ((RTE_COMPONENT_NVM_NOR_FLASH) || (RTE_COMPONENT_NVM_NAND_FLASH)) && !(WD_MCU_HAS_QUADSPI)
#error "RTE_COMPONENT_NVM_NOR_FLASH / NAND_FLASH : the drivers use QUADSPI (HAL_QSPI); this MCU has none (OCTOSPI families need a port)"
#endif
#if (RTE_COMPONENT_PROTOCOL_FACTORY) && !defined(USART_ICR_ORECF)
#error "RTE_COMPONENT_PROTOCOL_FACTORY : uses the USART ISR / ICR registers (STM32 USART v2 : F0/F3/F7/G/H7/L4/U5); this MCU has the older USART"
#endif

/* ----------------------------------------------------------------------------- drivers needed by components */
#if ((RTE_COMPONENT_ADC_AD4134) || (RTE_COMPONENT_ADC_ADC161S626) || (RTE_COMPONENT_DDS) || (RTE_COMPONENT_DIGIPOT)) && \
    !(RTE_DRIVERS_SPI_SOFT)
#error "RTE_COMPONENT_ADC_AD4134 / ADC161S626 / DDS / DIGIPOT need RTE_DRIVERS_SPI_SOFT = 1 (register access)"
#endif
#if (RTE_COMPONENT_IO_EXPANDER_MCP23017) && !(RTE_DRIVERS_I2C_SOFT)
#error "RTE_COMPONENT_IO_EXPANDER_MCP23017 needs RTE_DRIVERS_I2C_SOFT = 1"
#endif
#if ((RTE_COMPONENT_SENSOR_MLX90614) || (RTE_COMPONENT_SENSOR_LIS3DH) || (RTE_COMPONENT_EEPROM_24XX)) && \
    !(RTE_DRIVERS_I2C_BUS)
#error "RTE_COMPONENT_SENSOR_MLX90614 / LIS3DH, RTE_COMPONENT_EEPROM_24XX need RTE_DRIVERS_I2C_BUS = 1 (I2C chip drivers, 4.1.0)"
#endif
#if ((RTE_COMPONENT_I_FLASH) || (RTE_COMPONENT_NVM_NOR_FLASH) || \
     (RTE_COMPONENT_NVM_NAND_FLASH)) &&                          \
    !(RTE_DRIVERS_BLOCK_DEVICE)
#error "RTE_COMPONENT_I_FLASH / NVM_NOR_FLASH / NVM_NAND_FLASH need RTE_DRIVERS_BLOCK_DEVICE = 1"
#endif

/* ----------------------------------------------------------------------------- components */
#if (RTE_COMPONENT_NVM_NOR_FLASH) && (RTE_COMPONENT_NVM_NAND_FLASH)
#error \
    "RTE_COMPONENT_NVM_NOR_FLASH and RTE_COMPONENT_NVM_NAND_FLASH share the QSPI port : enable only one"
#endif
#if (RTE_COMPONENT_THERMOMETER_DS18B20) && (RTE_COMPONENT_THERMOMETER_NTC)
#error "RTE_COMPONENT_THERMOMETER_DS18B20 and RTE_COMPONENT_THERMOMETER_NTC : enable only one"
#endif

/* ----------------------------------------------------------------------------- services */
#if (RTE_SERVICE_FIRMWARE) && !((RTE_SERVICE_MMU) && (RTE_COMPONENT_I_FLASH))
#error \
    "RTE_SERVICE_FIRMWARE needs RTE_SERVICE_MMU = 1 and RTE_COMPONENT_I_FLASH = 1 (application image in internal flash)"
#endif
#if (RTE_SERVICE_NET_ETHERNET) && !(RTE_COMPONENT_INTERFACE_ETHERNET)
#error \
    "RTE_SERVICE_NET_ETHERNET needs RTE_COMPONENT_NETWORK = 1 and RTE_COMPONENT_INTERFACE_ETHERNET = 1"
#endif
#if (RTE_SERVICE_NET_CAN) && !(RTE_COMPONENT_CAN)
#error "RTE_SERVICE_NET_CAN needs RTE_COMPONENT_CAN = 1"
#endif
#if (RTE_COMPONENT_PROTOCOL_FACTORY) && !((RTE_SERVICE_NET_ETHERNET) || (RTE_SERVICE_NET_CAN) || (RTE_SERVICE_NET_SERIAL))
#error \
    "RTE_COMPONENT_PROTOCOL_FACTORY is a network protocol : it needs RTE_SERVICE_NET_ETHERNET, RTE_SERVICE_NET_CAN or RTE_SERVICE_NET_SERIAL"
#endif
#if (RTE_SERVICE_NET_SERIAL) && !(RTE_PLATFORM_UART)
#error "RTE_SERVICE_NET_SERIAL needs RTE_PLATFORM_UART = 1 (wd_uart channel)"
#endif

#endif /* WD_INCLUDE_WD_CONFIG_CHECK_H */
