/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*************************** (C) COPYRIGHT DoubleD *****************************
 * @file    wd_memory_map.h    (TEMPLATE - family neutral : copy into Core/_Config and fill in; every board value here is a placeholder.
 *  Complete board examples : Boards/STM32H743XI_Ref (H7), Boards/STM32L496ZG_Generic (L4))
 * @brief   Memory map of the project : internal flash objects, NVM (external flash) layout
 *
 *  Required by WD_Library (do not remove, only move/resize):
 *    - MEMORY_xxx enum values used by Firmware / MMU / Block device
 *    - MAP_ROM       : Firmware, Environment (+ crc)            [internal flash fallback]
 *    - MAP_NVM_FLASH : Firmware, Environment, Firmware_Download [external NVM]
 *  Add application objects into the "User area" sections.
 ******************************************************************************/
#ifndef WD_CONFIG_WD_MEMORY_MAP_H
#define WD_CONFIG_WD_MEMORY_MAP_H

/* internal Flash erase unit of the family (MAP_ROM sector) : page (L4 ...) or sector (H7 ...) */
#if defined(FLASH_PAGE_SIZE)
#define WD_MAP_ROM_ERASE_UNIT FLASH_PAGE_SIZE
#else
#define WD_MAP_ROM_ERASE_UNIT FLASH_SECTOR_SIZE
#endif


/***************************************************************************************************************************************************************
 **********  Memory
 **************************************************************************************************************************************************************/
#if defined(__ARMCC_VERSION) || defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpedantic"
#endif

typedef enum {
    MEMORY_ADDRESS_DEVICE_BASE = 0xC0000000, //0xC0000000
    MEMORY_ADDRESS_DEVICE_SIZE = 0x20000000,
    MEMORY_ADDRESS_DEVICE_END = MEMORY_ADDRESS_DEVICE_BASE + MEMORY_ADDRESS_DEVICE_SIZE,
    MEMORY_ADDRESS_DEVICE_MASK = 0x0FFFFFFF,

    MEMORY_ADDRESS_OPTION_MASK = 0x08000000,
    MEMORY_ADDRESS_MASK = 0x07FFFFFF,

    /*--------------- Device : sizes / addresses of the MCU (placeholders : example 1 MB Flash, RAM at 0x20000000) ---------------*/
    MEMORY_DEVICE_ROM_BASE = 0x08000000,
    MEMORY_DEVICE_NVM_FLASH_BASE = 0xC0000000, /* MMU address space of the external NVM */
    MEMORY_DEVICE_NVM_SERIAL_EEPROM_BASE = 0xE0000000,

    MEMORY_DEVICE_ROM_SIZE = (1024 * 1024),
    MEMORY_DEVICE_ROM = MEMORY_DEVICE_ROM_BASE,
    MEMORY_DEVICE_ROM_END = MEMORY_DEVICE_ROM + MEMORY_DEVICE_ROM_SIZE,

    /*--------------- MAP_ROM (NOR/NAND 둘 다 비활성화 시 대체 저장소) : 플래시 마지막 16 KB, MAP_ROM = 첫 페이지 ---------------*/
    /* 링커 스크립트의 USER_DATA 리전과 같은 값을 유지해야 함 */
    MEMORY_DEVICE_ROM_USER_DATA_SIZE = (16 * 1024),
    MEMORY_DEVICE_ROM_USER_DATA = MEMORY_DEVICE_ROM_END - MEMORY_DEVICE_ROM_USER_DATA_SIZE, // 0x080FC000
    MEMORY_DEVICE_ROM_USER_DATA_END = MEMORY_DEVICE_ROM_USER_DATA + MEMORY_DEVICE_ROM_USER_DATA_SIZE,

    /*--------------- RAM : MMU treats variables in RAM1 / RAM2 as RAM (memcpy). Keep the same address / size as the RAM
     * regions of the linker script, otherwise wd_mmu_write() on a variable placed there does nothing.
     * L4 (STM32L496) : SRAM2 is at 0x10000000 and also aliased at 0x20040000 - use the address the linker script uses ---------------*/
    MEMORY_DEVICE_RAM1_SIZE = 0x40000,
    MEMORY_DEVICE_RAM1 = 0x20000000,
    MEMORY_DEVICE_RAM1_END = MEMORY_DEVICE_RAM1 + MEMORY_DEVICE_RAM1_SIZE,

    MEMORY_DEVICE_RAM2_SIZE = 0x10000,
    MEMORY_DEVICE_RAM2 = 0x20040000,
    MEMORY_DEVICE_RAM2_END = MEMORY_DEVICE_RAM2 + MEMORY_DEVICE_RAM2_SIZE,

    MEMORY_DEVICE_NVM_SERIAL_EEPROM_SIZE = (256 * 1024),
    MEMORY_DEVICE_NVM_SERIAL_EEPROM = MEMORY_DEVICE_NVM_SERIAL_EEPROM_BASE,
    MEMORY_DEVICE_NVM_SERIAL_EEPROM_END = MEMORY_DEVICE_NVM_SERIAL_EEPROM +
        MEMORY_DEVICE_NVM_SERIAL_EEPROM_SIZE,

    MEMORY_DEVICE_NVM_FLASH_SIZE = (256 * 1024 * 1024),
    MEMORY_DEVICE_NVM_FLASH = MEMORY_DEVICE_NVM_FLASH_BASE,
    MEMORY_DEVICE_NVM_FLASH_END = MEMORY_DEVICE_NVM_FLASH + MEMORY_DEVICE_NVM_FLASH_SIZE,

    /*--------------- Object : BL 64 KB | APP 480 KB | FACTORY 464 KB | USER_DATA 16 KB (page aligned) ---------------*/
    MEMORY_OBJECT_FIRMWARE_HEADER_SIZE = 2048,

    MEMORY_OBJECT_BOOTLOADER_SIZE = (64 * 1024),
    MEMORY_OBJECT_BOOTLOADER = MEMORY_DEVICE_ROM,
    MEMORY_OBJECT_BOOTLOADER_END = MEMORY_OBJECT_BOOTLOADER + MEMORY_OBJECT_BOOTLOADER_SIZE, // 0x08010000

    MEMORY_OBJECT_ROM_LIB_SIZE = 0,
    MEMORY_OBJECT_ROM_LIB = MEMORY_OBJECT_BOOTLOADER_END,
    MEMORY_OBJECT_ROM_LIB_END = MEMORY_OBJECT_ROM_LIB + MEMORY_OBJECT_ROM_LIB_SIZE,

    MEMORY_OBJECT_ROM_DATA_SIZE = 0,
    MEMORY_OBJECT_ROM_DATA = MEMORY_OBJECT_ROM_LIB_END,
    MEMORY_OBJECT_ROM_DATA_END = MEMORY_OBJECT_ROM_DATA + MEMORY_OBJECT_ROM_DATA_SIZE,

    MEMORY_OBJECT_APPLICATION_SIZE = (480 * 1024),
    MEMORY_OBJECT_APPLICATION = MEMORY_OBJECT_ROM_DATA_END,
    MEMORY_OBJECT_APPLICATION_END = MEMORY_OBJECT_APPLICATION + MEMORY_OBJECT_APPLICATION_SIZE, // 0x08088000

    MEMORY_OBJECT_APPLICATION_FACTORY_SIZE = (464 * 1024),
    MEMORY_OBJECT_APPLICATION_FACTORY = MEMORY_DEVICE_ROM_USER_DATA - MEMORY_OBJECT_APPLICATION_FACTORY_SIZE, // 0x08088000
    MEMORY_OBJECT_APPLICATION_FACTORY_END = MEMORY_OBJECT_APPLICATION_FACTORY +
        MEMORY_OBJECT_APPLICATION_FACTORY_SIZE, // 0x080FC000 (USER_DATA 시작과 접함)

    MEMORY_OBJECT_APPLICATION_DOWN_SIZE = (512 * 1024), /* download area in the external NVM */
    MEMORY_OBJECT_APPLICATION_DOWN = MEMORY_DEVICE_NVM_FLASH_END - MEMORY_OBJECT_APPLICATION_DOWN_SIZE,
    MEMORY_OBJECT_APPLICATION_DOWN_END = MEMORY_OBJECT_APPLICATION_DOWN + MEMORY_OBJECT_APPLICATION_DOWN_SIZE,
} MEMORY_OBJECT;

#define RTE_NVM_FLASH_128_KB_ERASE_BLOCK_SIZE (128 * 1024)
#define RTE_NVM_FLASH_128_KB_ERASE_ADDR       (MEMORY_ADDRESS_OPTION_MASK + 0x00020000)
//#define RTE_NVM_FLASH_128_KB_ERASE_ADDR                                          (MEMORY_OBJECT_APPLICATION_DOWN - MEMORY_DEVICE_NVM_FLASH_BASE)

#if defined(__ARMCC_VERSION) || defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

/***************************************************************************************************************************************************************
 **********  ★ Internal Flash - ROM  (one flash page = one internal flash driver sector, used only when NOR/NAND are both disabled)
 **************************************************************************************************************************************************************/
/* __PACKED_STRUCT is required: Dummy_Sector_0 size is computed with plain sizeof() arithmetic. */
#ifndef MAP_ROM_USER_AREA_SIZE
#define MAP_ROM_USER_AREA_SIZE 0 /* bytes reserved for application objects */
#endif

typedef __PACKED_STRUCT {
    /*--------------- Page 0 of USER_DATA [Critical - one driver sector, CRC tail = last 4 bytes] ---------------*/
#if (RTE_SERVICE_FIRMWARE)
    wd_firmware_t Firmware;
    uint32_t Firmware_crc;
#endif
    wd_env_t Environment;
    uint32_t Environment_crc;
#if (MAP_ROM_USER_AREA_SIZE > 0)
    uint8_t User_Area[MAP_ROM_USER_AREA_SIZE]; /* application objects */
#endif
    uint8_t Dummy_Sector_0[WD_MAP_ROM_ERASE_UNIT
#if (RTE_SERVICE_FIRMWARE)
                           - sizeof(wd_firmware_t) - sizeof(uint32_t)
#endif
                           - sizeof(wd_env_t) - sizeof(uint32_t) - MAP_ROM_USER_AREA_SIZE];
}
MAP_ROM;

/* RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE is defined by the NOR/NAND component header.
 * Provide a default so that MAP_NVM_FLASH type is always valid even if both are disabled. */
#ifndef RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE
#define RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE 4096
#endif

/* MMU : wd_toolkit_crc16 of an NVM object is stored at <object address> + WD_CONF_MMU_NVM_CRC_OFFSET (stored data format) */
#define WD_CONF_MMU_NVM_CRC_OFFSET RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE

/***************************************************************************************************************************************************************
 **********  ★ NVM - External Flash (NOR / NAND)
 **************************************************************************************************************************************************************/
#define MAP_NVM_USER_SECTOR_FIRST     8   /* first sector of application area */
#define MAP_NVM_USER_SECTOR_LAST      452 /* last  sector of application area */
#define MAP_NVM_RESERVED_SECTOR_FIRST 453
#define MAP_NVM_RESERVED_SECTOR_LAST  65407

typedef struct {
#if (RTE_SERVICE_FIRMWARE)
    /*--------------- Sector 0 : 0x0000 ~ 0x1000 [Critical] ---------------*/
    wd_firmware_t Firmware;
    uint8_t Dummy_Sector_0[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - sizeof(wd_firmware_t)];
    /*--------------- Sector 1 : 0x1000 ~ 0x2000 [Critical crc] ---------------*/
    uint8_t crcFirmware[4];
    uint8_t Dummy_Sector_1[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - (sizeof(uint8_t) * 4)];
    /*--------------- Sector 2 : 0x2000 ~ 0x3000 [Environment] ---------------*/
    wd_env_t Environment;
    uint8_t Dummy_Sector_2[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - sizeof(wd_env_t)];
    /*--------------- Sector 3 : 0x3000 ~ 0x4000 [Environment crc] ---------------*/
    uint8_t crcEnvironment[4];
    uint8_t Dummy_Sector_3[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - (sizeof(uint8_t) * 4)];
    /*--------------- Sector 4 : 0x4000 ~ 0x5000 [Critical backup] ---------------*/
    wd_firmware_t Firmware_Backup;
    uint8_t Dummy_Sector_4[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - sizeof(wd_firmware_t)];
    /*--------------- Sector 5 : 0x5000 ~ 0x6000 [Critical backup crc] ---------------*/
    uint8_t crcFirmware_Backup[4];
    uint8_t Dummy_Sector_5[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - (sizeof(uint8_t) * 4)];
    /*--------------- Sector 6 : 0x6000 ~ 0x7000 [Environment backup] ---------------*/
    wd_env_t Environment_Backup;
    uint8_t Dummy_Sector_6[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - sizeof(wd_env_t)];
    /*--------------- Sector 7 : 0x7000 ~ 0x8000 [Environment backup crc] ---------------*/
    uint8_t crcEnvironment_Backup[4];
    uint8_t Dummy_Sector_7[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - (sizeof(uint8_t) * 4)];
#else /* no firmware service : same layout, the firmware sectors stay reserved so Environment keeps its address */
    uint8_t Dummy_Sector_0_1[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE * 2];
    wd_env_t Environment;
    uint8_t Dummy_Sector_2[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - sizeof(wd_env_t)];
    uint8_t crcEnvironment[4];
    uint8_t Dummy_Sector_3[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - (sizeof(uint8_t) * 4)];
    uint8_t Dummy_Sector_4_5[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE * 2];
    wd_env_t Environment_Backup;
    uint8_t Dummy_Sector_6[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - sizeof(wd_env_t)];
    uint8_t crcEnvironment_Backup[4];
    uint8_t Dummy_Sector_7[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE - (sizeof(uint8_t) * 4)];
#endif
    /*--------------- Sector 8 ~ 452 : 0x8000 ~ 0x1C5000 [User area - application objects] ---------------*/
    /* Replace this array by application structures (keep the total size, or adjust Reserved below). */
    uint8_t User_Area[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE *
                      (MAP_NVM_USER_SECTOR_LAST - MAP_NVM_USER_SECTOR_FIRST + 1)];
    /*--------------- Sector 453 ~ 65407 [Reserved] ---------------*/
    uint8_t
        Dummy_Sector_453_65407[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE *
                               (MAP_NVM_RESERVED_SECTOR_LAST - MAP_NVM_RESERVED_SECTOR_FIRST + 1)];
    /*--------------- Sector 65408 ~ 65533 [Firmware Download] ---------------*/
    uint8_t Firmware_Download[MEMORY_OBJECT_APPLICATION_DOWN_SIZE -
                              (RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE * 2)];
    /*--------------- Sector 65534 [Test] ---------------*/
    uint8_t Test[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE];
    /*--------------- Sector 65535 [End] ---------------*/
    uint8_t Last_Sector[RTE_NVM_NOR_FLASH_ERASE_BLOCK_SIZE];
} MAP_NVM_FLASH;

/***************************************************************************************************************************************************************
 **********  ★ Map
 **************************************************************************************************************************************************************/
typedef struct {
    MAP_ROM *const ROM;
    MAP_NVM_FLASH *const NVM;
} MEMORY_MAP;

/* Fixed MAP provider: compile-time constant, no linker/initialization dependency.
 * MAP_ROM must point to the last flash sector (MEMORY_DEVICE_ROM_USER_DATA). */
static inline const MEMORY_MAP *GET_MAP(void) {
    static const MEMORY_MAP k = {
        (MAP_ROM *)(MEMORY_DEVICE_ROM_USER_DATA),
        (MAP_NVM_FLASH *)(MEMORY_DEVICE_NVM_FLASH_BASE),
    };
    return &k;
}
#define MAP (GET_MAP())

#endif /* WD_CONFIG_WD_MEMORY_MAP_H */
