/* SPDX-License-Identifier: MIT
 * Copyright (c) 2025-2026 DoubleD
 */
/*
 * _wd_opcr1.h : Alphasense OPC-R1 optical particle counter (SPI) - chip driver (4.1.0)
 *
 *  SPI on four GPIO pins (CS held low across a reply, gaps between bytes : bit-banged, not _wd_softspi).
 *      WD_OPCR1_DEFINE(s_opc, RTE_PORT_OPC_CS, RTE_PORT_OPC_SCK, RTE_PORT_OPC_MOSI, RTE_PORT_OPC_MISO);
 *      wd_opcr1_initialize(&s_opc);
 *      wd_opcr1_power(&s_opc, true);            // fan + laser ; then wait for the fan (project timing)
 *      wd_opcr1_read_pm(&s_opc, pm);            // PM1, PM2.5, PM10 [ug/m3], CRC checked
 *  Sensor supply (5 V switch), warm-up time and sample filtering are project code.
 *  Board check : not done (4.1.0, rewritten from an earlier product firmware).
 */
#ifndef WD_COMPONENT_WD_OPCR1_H
#define WD_COMPONENT_WD_OPCR1_H
#if defined(__cplusplus)
extern "C" {
#endif

#include "wd_core.h"

#if (RTE_COMPONENT_SENSOR_OPCR1)

#ifndef RTE_COMPONENT_SENSOR_OPCR1_HALF_CLOCK_US
#define RTE_COMPONENT_SENSOR_OPCR1_HALF_CLOCK_US 10U /* SCK half period, also the gap between bytes */
#endif
#ifndef RTE_COMPONENT_SENSOR_OPCR1_READY_TRIES
#define RTE_COMPONENT_SENSOR_OPCR1_READY_TRIES 20U /* command retries while the sensor answers busy */
#endif

#define WD_OPCR1_CMD_POWER      0x03U /* arg 0x03 = fan + laser on, 0x00 = off */
#define WD_OPCR1_CMD_LASER_DAC  0x04U
#define WD_OPCR1_CMD_HISTOGRAM  0x30U /* 64 bytes */
#define WD_OPCR1_CMD_PM         0x32U /* 14 bytes */
#define WD_OPCR1_CMD_INFO       0x3FU /* 60 bytes, ASCII */
#define WD_OPCR1_HISTOGRAM_SIZE 64U
#define WD_OPCR1_INFO_SIZE      60U

typedef struct {
    uint32_t Cs; /* RTE_PORT_xxx */
    uint32_t Sck;
    uint32_t Mosi;
    uint32_t Miso;
} wd_opcr1_t;

/** @brief static instance : var = wd_opcr1_t, cs / sck / mosi / miso = pins */
#define WD_OPCR1_DEFINE(var, cs, sck, mosi, miso)                                                  \
    static wd_opcr1_t var = {.Cs = (cs), .Sck = (sck), .Mosi = (mosi), .Miso = (miso)}

int32_t wd_opcr1_initialize(wd_opcr1_t *dev);
int32_t wd_opcr1_power(wd_opcr1_t *dev, bool on);           /* fan + laser */
int32_t wd_opcr1_laser_dac(wd_opcr1_t *dev, uint8_t value);
int32_t wd_opcr1_read(wd_opcr1_t *dev, uint8_t cmd, uint8_t *data, uint32_t len); /* ready handshake + reply */
int32_t wd_opcr1_read_pm(wd_opcr1_t *dev, fpu_t pm[3]);     /* PM1, PM2.5, PM10 */
int32_t wd_opcr1_read_histogram(wd_opcr1_t *dev, uint8_t data[WD_OPCR1_HISTOGRAM_SIZE], fpu_t *temperature,
                                fpu_t *humidity);            /* CRC checked ; T / RH may be NULL */

#endif /* RTE_COMPONENT_SENSOR_OPCR1 */

#if defined(__cplusplus)
}
#endif
#endif /* WD_COMPONENT_WD_OPCR1_H */
