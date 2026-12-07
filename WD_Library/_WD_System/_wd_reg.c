/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    _wd_reg.c
 * @brief   WD system register model / global shared buffers / address validation
 ******************************************************************************/
#include "wd.h"

/* ------------------------------------------------------------------------(Global variable) */
/* placement : normal RAM by default (the library uses the pointers below, no fixed address needed).
 * Fixed addresses (only if a tool reads them by address) : name the sections in wd_board.h AND place them in the
 * linker script (GCC). The section name must not match "*(.bss*)" / "*(.data*)" (e.g. not ".bss.ARM.__at_xxx", a Keil
 * convention GCC ignores) and the output section needs its own RAM range, not overlapping .data / .bss :
 *     wd_board.h : #define RTE_SYSTEM_REGISTER_REGION_SECTION ".wd_reg_region"
 *                  #define RTE_SYSTEM_REGISTER_ALIAS_SECTION  ".wd_reg_alias"
 *     .ld        : MEMORY { RAM_REG (rw) : ORIGIN = <address>, LENGTH = 8K  ... (RAM_D1 shortened by the same range) }
 *                  .wd_reg (NOLOAD) : { KEEP(*(.wd_reg_region)) . = ALIGN(4); KEEP(*(.wd_reg_alias)) } >RAM_REG
 * NOLOAD sections are not cleared by the start-up code (.bss only) : contents at power-on are undefined. */
#if defined(RTE_SYSTEM_REGISTER_REGION_SECTION)
__USED uint32_t wd_reg_region[32] __attribute__((section(RTE_SYSTEM_REGISTER_REGION_SECTION)));
#else
__USED uint32_t wd_reg_region[32];
#endif
#if defined(RTE_SYSTEM_REGISTER_ALIAS_SECTION)
uint32_t wd_reg_alias[32][32] __attribute__((section(RTE_SYSTEM_REGISTER_ALIAS_SECTION)));
#else
uint32_t wd_reg_alias[32][32];
#endif

/* register size guard : each register block must fit in one alias row (32 x uint32_t) */
_Static_assert(sizeof(wd_reg_system_t) <= sizeof(wd_reg_alias[0]),
               "WD_REGISTER_SYSTEM exceeds 128 bytes");
_Static_assert(sizeof(wd_reg_status_t) <= sizeof(wd_reg_alias[0]),
               "WD_REGISTER_STATUS exceeds 128 bytes");
_Static_assert(sizeof(wd_reg_timer_t) <= sizeof(wd_reg_alias[0]),
               "WD_REGISTER_TIMER exceeds 128 bytes");

/***************************************************************************************************************************************************************
 **********  Register
 **************************************************************************************************************************************************************/
wd_reg_system_t *const wd_reg_system = (wd_reg_system_t *)&wd_reg_alias[0];
wd_reg_status_t *const wd_reg_status = (wd_reg_status_t *)&wd_reg_alias[2];
wd_reg_timer_t *const wd_reg_timer = (wd_reg_timer_t *)&wd_reg_alias[4];
wd_reg_timer_t *const wd_reg_r_timer_thread_source = (wd_reg_timer_t *)&wd_reg_alias[5]; //  5 ~ 14
wd_reg_timer_t *const wd_reg_r_timer_thread =
    (wd_reg_timer_t *)&wd_reg_alias[5 + RTE_RTOS_THREAD_NUMBER_MAX]; // 15 ~ 24
wd_reg_debug_t *const wd_reg_debug = (wd_reg_debug_t *)&wd_reg_alias[31];

/***************************************************************************************************************************************************************
 **********  Global
 **************************************************************************************************************************************************************/
wd_reg_global_t wd_global __ALIGNED(sizeof(uint32_t));


/***************************************************************************************************************************************************************
 **********  Core hooks -> system register model (overrides the weak defaults of _wd_core.c)
 **************************************************************************************************************************************************************/
void wd_os_tick_50ms_hook(void) {
    wd_reg_timer->Tick = true;
}

void wd_time_rtc_init_hook(void) {
    wd_reg_system->EVT_RTC_Initialize = true;
}

void wd_time_rtc_second_hook(void) {
    wd_reg_timer->RTC_Tick = true;
}

void wd_core_status_hook(wd_status_source_t source, wd_status_t status) {
    switch (source) {
    case WD_STATUS_SOURCE_POWER:
        wd_reg_status->Status_Power = (uint32_t)status;
        break;
    case WD_STATUS_SOURCE_ADC:
        wd_reg_status->Status_ADC = (uint32_t)status;
        break;
    case WD_STATUS_SOURCE_SDRAM:
        wd_reg_status->Status_SDRAM = (uint32_t)status;
        break;
    case WD_STATUS_SOURCE_NVM_FLASH:
        wd_reg_status->Status_NVM_NOR_Flash = (uint32_t)status;
        break;
    case WD_STATUS_SOURCE_TEMPERATURE_SENSOR:
        wd_reg_status->Status_Temperature_Sensor = (uint32_t)status;
        break;
    default:
        break;
    }
    wd_core_status_user_hook(source, status);
}

/* shared scratch buffer = wd_global.Shared union (shared with the MMU multi read buffers) */
uint8_t *wd_core_scratch_buffer(void) {
    return wd_global.Shared.Buf;
}

uint32_t wd_core_scratch_size(void) {
    return (uint32_t)sizeof(wd_global.Shared.Buf);
}

/* the memory mapped NVM base of the NOR / NAND drivers must match the project memory map */
#if (RTE_COMPONENT_NVM_NOR_FLASH)
_Static_assert(RTE_BLOCK_DEVICE_NOR_FLASH_ADDR == (uint32_t)MEMORY_DEVICE_NVM_FLASH_BASE,
               "NOR base != MEMORY_DEVICE_NVM_FLASH_BASE");
#endif
#if (RTE_COMPONENT_NVM_NAND_FLASH)
_Static_assert(RTE_BLOCK_DEVICE_NAND_FLASH_ADDR == (uint32_t)MEMORY_DEVICE_NVM_FLASH_BASE,
               "NAND base != MEMORY_DEVICE_NVM_FLASH_BASE");
#endif
