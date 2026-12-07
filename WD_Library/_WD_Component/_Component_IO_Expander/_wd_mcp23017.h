/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_mcp23017.h
 *
 *  Created on: Jan 17, 2025
 *      Author: doubled
 */

#ifndef WD_COMPONENT_WD_MCP23017_H
#define WD_COMPONENT_WD_MCP23017_H

#include "wd_core.h"
#include "_wd_softi2c.h"

#if 1 // 토글
#if RTE_COMPONENT_IO_EXPANDER_MCP23017

/* Control(pin, value) : chip pins GPA0 ~ GPA7, GPB0 ~ GPB7 (3.0.0 : the board wiring names are in the project) */
typedef enum {
    WD_MCP23017_PIN_A0 = 0,
    WD_MCP23017_PIN_A1,
    WD_MCP23017_PIN_A2,
    WD_MCP23017_PIN_A3,
    WD_MCP23017_PIN_A4,
    WD_MCP23017_PIN_A5,
    WD_MCP23017_PIN_A6,
    WD_MCP23017_PIN_A7,
    WD_MCP23017_PIN_B0,
    WD_MCP23017_PIN_B1,
    WD_MCP23017_PIN_B2,
    WD_MCP23017_PIN_B3,
    WD_MCP23017_PIN_B4,
    WD_MCP23017_PIN_B5,
    WD_MCP23017_PIN_B6,
    WD_MCP23017_PIN_B7,
    WD_MCP23017_PIN_COUNT
} wd_mcp23017_pin_t;


typedef struct wd_io_expander_mcp23017_capabilities_s {
    uint32_t BaudRate;
} wd_mcp23017_capabilities_t;

typedef void (*wd_mcp23017_signal_event_t)(uint32_t event);

typedef struct wd_io_expander_mcp23017_status_s {
    // Fix
    uint32_t Busy : 1;
    uint32_t Error : 1;
    // Specific
    uint32_t Reserved : 30;
} wd_mcp23017_status_t;

typedef struct wd_io_expander_mcp23017_xfer_s {
    // Specific
    uint8_t *Tx_Buf;
    uint8_t *Rx_Buf;
    uint32_t Tx_Buf_Size;
    uint32_t Rx_Buf_Size;
    uint32_t Tx_Num;
    uint32_t Rx_Num;
    uint32_t Tx_Cnt;
    uint32_t Rx_Cnt;
    uint32_t Tx_Idx;
    uint32_t Rx_Idx;
} wd_mcp23017_xfer_t;

typedef struct wd_io_expander_mcp23017_info_s {
    // Fix
    void *Owner;
    uint32_t Time_Stamp;
    uint32_t Time_Wait;
    uint32_t Timeout;
    uint32_t Timer;
    wd_mcp23017_signal_event_t CB_Event;
    wd_mcp23017_status_t volatile Status;
    int32_t volatile Flags;
    uint32_t volatile Event;
    wd_mcp23017_xfer_t volatile Xfer;
    //
    uint8_t McpPortA_Cmd;
    uint8_t McpPortB_Cmd;
    //
} wd_mcp23017_info_t;

typedef struct wd_io_expander_mcp23017_io_s {
    uint32_t SCL;
    uint32_t SDA;
} wd_mcp23017_io_t;

typedef const struct wd_io_expander_mcp23017_resources_s {
    wd_mcp23017_capabilities_t Capabilities;
    wd_mcp23017_info_t *Info;
    wd_mcp23017_io_t IO;
    wd_softi2c_resources_t *Drv;
    void *Handle;
    void *Reg;
    int32_t (*Start)(void);
    int32_t (*Lock)(void);
    int32_t (*Unlock)(void);
} wd_mcp23017_resources_t;


typedef struct wd_driver_io_expander_mcp23017_s {
    int32_t (*Initialize)(wd_mcp23017_signal_event_t cb_event);
    int32_t (*Uninitialize)(void);
    int32_t (*PowerControl)(wd_power_state_t state);
    int32_t (*Control)(uint32_t control, uint32_t arg);
    wd_mcp23017_status_t (*Get_Status)(void);
    void (*Validation)(void);
} const wd_mcp23017_driver_io_expander_mcp23017_t;

extern wd_mcp23017_driver_io_expander_mcp23017_t wd_drv_io_expander_mcp23017;
extern wd_mcp23017_resources_t *const wd_mcp23017_res_io_expander_mcp23017;

#ifndef NDEBUG
typedef struct wd_debug_io_expander_mcp23017_s {
    wd_mcp23017_resources_t *Resource;
    wd_mcp23017_info_t *Info;
    wd_mcp23017_driver_io_expander_mcp23017_t *Driver;
} const wd_mcp23017_debug_io_expander_mcp23017_t;

extern wd_mcp23017_debug_io_expander_mcp23017_t wd_mcp23017_dbg_io_expander_mcp23017;
#endif

// /***************************************************************************************************************************************************************
//  **********  MCP23017 IC
//  **************************************************************************************************************************************************************/
#define MCP23017_IODIRA 0x00
#define MCP23017_IODIRB 0x01 //0x10

#define MCP23017_GPIOA 0x12
#define MCP23017_GPIOB 0x13

#define MCP23017_OLATA 0x14
#define MCP23017_OLATB 0x15
//#define MCP23017_GPIOA    0x09
//#define MCP23017_GPIOB    0x19


/* board values (wd_board.h, defaults in _wd_mcp23017.c) :
 *   RTE_COMPONENT_IO_EXPANDER_MCP23017_ADDRESS   7-bit address (A2..A0 strap), default 0x20
 *   RTE_COMPONENT_IO_EXPANDER_MCP23017_IODIRA/B  direction at power on (1 = input), default 0xFF (chip reset state)
 *   RTE_COMPONENT_IO_EXPANDER_MCP23017_GPIOA/B   output latch at power on, default 0x00 */
void wd_mcp23017_init(void);
void wd_mcp23017_write_iodir(uint8_t reg, uint8_t data);
void wd_mcp23017_write_gpio(uint8_t reg, uint8_t data);
uint8_t wd_mcp23017_read_gpio(uint8_t reg);
void wd_mcp23017_set_pin(uint8_t _reg, uint8_t s_value, uint8_t c_value);
void wd_mcp23017_write_pin(uint32_t pin, bool on);
bool wd_mcp23017_read_pin(uint32_t pin);

#endif //	#if RTE_COMPONENT_IO_EXPANDER_MCP23017
#endif //	#if 1 // 토글

#endif /* WD_COMPONENT_WD_MCP23017_H */
