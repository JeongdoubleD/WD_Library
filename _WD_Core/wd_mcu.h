/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    wd_mcu.h
 * @brief   MCU family layer : STM32 family headers and capability flags (WD Library 2.2.0)
 *
 *  The family macro (STM32H7, STM32L4, ...) is defined by the CMSIS device header that the CubeMX
 *  main.h pulls in through wd_board.h, so the family is selected automatically.
 *
 *  Library code never includes "stm32xxxx_*.h" directly and never calls a core feature that only some
 *  families have (D-Cache ...) : it uses this header.
 *
 *  Adding a family :
 *    1. a block below (family flag + CMSIS / LL / HAL headers the library uses)
 *    2. family files for the modules whose hardware differs (internal flash, CAN ...) - see PORTING.md
 *    3. Boards/<MCU>_<board>/ (wd_config.h, wd_board.h, wd_memory_map.h)
 ******************************************************************************/
/* included by wd_core.h; included alone it pulls wd_core.h first (outside the guard, like the umbrella headers) */
#include "wd_core.h"

#ifndef WD_CORE_WD_MCU_H
#define WD_CORE_WD_MCU_H

/* ----------------------------------------------------------------------------- family */
#if defined(STM32H7)
#define WD_MCU_FAMILY_H7 1
#include "stm32h7xx.h"
#include "stm32h7xx_ll_cortex.h"
#include "stm32h7xx_ll_dma.h"
#include "stm32h7xx_ll_gpio.h"
#include "stm32h7xx_ll_bus.h"
#include "stm32h7xx_ll_lpuart.h"
#include "stm32h7xx_ll_usart.h"
#include "stm32h7xx_ll_utils.h"
#include "stm32h7xx_ll_pwr.h"
#include "stm32h7xx_ll_system.h"
#include "stm32h7xx_ll_exti.h"
#if (RTE_PLATFORM_TIME_RTC)
#include "stm32h7xx_ll_rtc.h"
#endif
#if (USE_FULL_ASSERT)
#include "stm32_assert.h"
#endif
#include "stm32h7xx_hal_uart_ex.h"
#include "stm32h7xx_hal_def.h"

#elif defined(STM32L4)
#define WD_MCU_FAMILY_L4 1
#include "stm32l4xx.h"
#include "stm32l4xx_ll_cortex.h"
#include "stm32l4xx_ll_dma.h"
#include "stm32l4xx_ll_gpio.h"
#include "stm32l4xx_ll_bus.h"
#include "stm32l4xx_ll_lpuart.h"
#include "stm32l4xx_ll_usart.h"
#include "stm32l4xx_ll_utils.h"
#include "stm32l4xx_ll_pwr.h"
#include "stm32l4xx_ll_system.h"
#include "stm32l4xx_ll_exti.h"
#if (RTE_PLATFORM_TIME_RTC)
#include "stm32l4xx_ll_rtc.h"
#endif
#if (USE_FULL_ASSERT)
#include "stm32_assert.h"
#endif
#include "stm32l4xx_hal_uart_ex.h"
#include "stm32l4xx_hal_def.h"

#else
#error "WD Library : unknown STM32 family - wd_board.h must include the CubeMX main.h (device header), or add the family to wd_mcu.h"
#endif

#ifndef WD_MCU_FAMILY_H7
#define WD_MCU_FAMILY_H7 0
#endif
#ifndef WD_MCU_FAMILY_L4
#define WD_MCU_FAMILY_L4 0
#endif

/* ----------------------------------------------------------------------------- capabilities */
/* data cache (Cortex-M7) : DMA buffers need clean / invalidate */
#if defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
#define WD_MCU_HAS_DCACHE 1
#else
#define WD_MCU_HAS_DCACHE 0
#endif
#if defined(__ICACHE_PRESENT) && (__ICACHE_PRESENT == 1U)
#define WD_MCU_HAS_ICACHE 1
#else
#define WD_MCU_HAS_ICACHE 0
#endif

/* DWT cycle counter (Cortex-M3 and above) : us time base, soft SPI / I2C timing */
#if defined(__CORTEX_M) && (__CORTEX_M >= 3U)
#define WD_MCU_HAS_DWT 1
#else
#define WD_MCU_HAS_DWT 0
#endif

/* peripherals the library has drivers for */
#if defined(FDCAN1)
#define WD_MCU_HAS_FDCAN 1
#else
#define WD_MCU_HAS_FDCAN 0
#endif
#if defined(CAN1) && !defined(FDCAN1) /* classic bxCAN (L4, F4, ...) - 2.3.0 */
#define WD_MCU_HAS_BXCAN 1
#else
#define WD_MCU_HAS_BXCAN 0
#endif
#if defined(QUADSPI)
#define WD_MCU_HAS_QUADSPI 1
#else
#define WD_MCU_HAS_QUADSPI 0
#endif

/* ----------------------------------------------------------------------------- memory placement */
/* buffers used by DMA : on H7 the DMA1/DMA2 controllers cannot reach the D1 AXI SRAM / DTCM, the
 * buffers go to the D2 SRAM (linker script section .RAM_D2). On the other families every SRAM is DMA
 * reachable : default placement. A board with another linker layout overrides it in wd_board.h. */
#ifndef WD_SECTION_DMA
#if (WD_MCU_FAMILY_H7)
#define WD_SECTION_DMA __attribute__((section(".RAM_D2")))
#else
#define WD_SECTION_DMA
#endif
#endif

/* ----------------------------------------------------------------------------- data cache maintenance */
/* addr / size passed through unchanged (same code as a direct SCB_xxx call on a cached core);
 * nothing on a core without data cache */
#if (WD_MCU_HAS_DCACHE)
#define WD_DCACHE_CLEAN(addr, size)            SCB_CleanDCache_by_Addr((addr), (size))
#define WD_DCACHE_INVALIDATE(addr, size)       SCB_InvalidateDCache_by_Addr((addr), (size))
#define WD_DCACHE_CLEAN_INVALIDATE(addr, size) SCB_CleanInvalidateDCache_by_Addr((addr), (size))
#else
#define WD_DCACHE_CLEAN(addr, size)                                                                \
    do {                                                                                           \
        (void)(addr);                                                                              \
        (void)(size);                                                                              \
    } while (0)
#define WD_DCACHE_INVALIDATE(addr, size)       WD_DCACHE_CLEAN((addr), (size))
#define WD_DCACHE_CLEAN_INVALIDATE(addr, size) WD_DCACHE_CLEAN((addr), (size))
#endif

/* ----------------------------------------------------------------------------- peripheral helpers (_wd_mcu.c) */
/* kernel / bus clock of an SPI instance (prescaler calculation) */
uint32_t wd_mcu_spi_clock_hz(const SPI_TypeDef *spi);
/* hardware reset of an SPI instance (RCC force / release) */
void wd_mcu_spi_reset(const SPI_TypeDef *spi);
#if (WD_MCU_HAS_QUADSPI)
/* QUADSPI kernel clock (prescaler calculation) */
uint32_t wd_mcu_qspi_clock_hz(void);
#endif

#endif /* WD_CORE_WD_MCU_H */
