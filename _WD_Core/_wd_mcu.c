/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_mcu.c
 * @brief   MCU family helpers : peripheral clock / reset by instance (WD Library 2.2.0)
 *          Modules use these instead of naming a bus clock or an RCC reset macro of one family,
 *          so the peripheral (instance in the HAL handle) can be chosen freely by the board.
 ******************************************************************************/
#include "wd_core.h"

uint32_t wd_mcu_spi_clock_hz(const SPI_TypeDef *spi) {
#if (WD_MCU_FAMILY_H7)
#if defined(SPI6)
    if (spi == SPI6) {
        return HAL_RCCEx_GetD3PCLK1Freq(); /* default SPI6 kernel clock : rcc_pclk4 */
    }
#endif
#if defined(SPI4) || defined(SPI5)
    if ((spi == SPI4) || (spi == SPI5)) {
        return (uint32_t)HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI45);
    }
#endif
    return (uint32_t)HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_SPI123);
#elif (WD_MCU_FAMILY_L4)
    if (spi == SPI1) {
        return HAL_RCC_GetPCLK2Freq(); /* APB2 */
    }
    return HAL_RCC_GetPCLK1Freq(); /* SPI2 / SPI3 : APB1 */
#endif
}

#if (WD_MCU_HAS_QUADSPI)
uint32_t wd_mcu_qspi_clock_hz(void) {
#if (WD_MCU_FAMILY_H7)
    /* reference board formula (unchanged from _wd_nor.c) : HCLK with the D1 domain prescaler */
    uint32_t hclk = HAL_RCC_GetHCLKFreq();
    uint32_t prescaler = (RCC->D1CFGR & RCC_D1CFGR_HPRE) >> RCC_D1CFGR_HPRE_Pos;
    return (prescaler >= 8) ? (hclk >> (prescaler - 7)) : hclk;
#else
    return HAL_RCC_GetHCLKFreq(); /* L4 : QUADSPI on AHB3 = HCLK */
#endif
}
#endif

#define LOCAL_RESET(n)                                                                             \
    do {                                                                                           \
        __HAL_RCC_SPI##n##_FORCE_RESET();                                                          \
        __NOP();                                                                                   \
        __NOP();                                                                                   \
        __NOP();                                                                                   \
        __NOP();                                                                                   \
        __HAL_RCC_SPI##n##_RELEASE_RESET();                                                        \
    } while (0)

void wd_mcu_spi_reset(const SPI_TypeDef *spi) {
#if defined(SPI1)
    if (spi == SPI1) {
        LOCAL_RESET(1);
    }
#endif
#if defined(SPI2)
    if (spi == SPI2) {
        LOCAL_RESET(2);
    }
#endif
#if defined(SPI3)
    if (spi == SPI3) {
        LOCAL_RESET(3);
    }
#endif
#if defined(SPI4)
    if (spi == SPI4) {
        LOCAL_RESET(4);
    }
#endif
#if defined(SPI5)
    if (spi == SPI5) {
        LOCAL_RESET(5);
    }
#endif
#if defined(SPI6)
    if (spi == SPI6) {
        LOCAL_RESET(6);
    }
#endif
}

#undef LOCAL_RESET
