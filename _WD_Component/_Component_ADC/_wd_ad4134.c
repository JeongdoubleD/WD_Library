/* SPDX-License-Identifier: MIT AND BSD-3-Clause
 * Copyright (c) 2025-2026 DoubleD
 * Portions Copyright 2020(c) Analog Devices, Inc. (no-OS ad713x driver, BSD-3-Clause)
 */
/*
 * _wd_ad4134.c : AD4134 (= AD7134) ADC - chip driver (no-OS ad713x, AD7132 / AD7136 parts removed) + data capture
 *                (3.1.0, 3.0.0 : _wd_ad4134.c)
 *
 *  Created on: Jan 15, 2025
 *      Author: doubled
 */

#include "_wd_ad4134.h"

#if (RTE_COMPONENT_ADC_AD4134)

#if (RTE_DRV_VALIDATION)
#define API_VALIDATION 1
#endif


/***************************************************************************************************************************************************************
 **********  Soft SPI AD4134
 **************************************************************************************************************************************************************/
static wd_softspi_info_t Driver_SPI_Soft_AD4134_Info = {
    0,
};
static wd_softspi_resources_t Driver_SPI_Soft_AD4134_Resources = {
    .This = (void *)&Driver_SPI_Soft_AD4134_Resources,
    .Name = "AD4134",
    .Info = &Driver_SPI_Soft_AD4134_Info,
    .IO =
        {
            .CS = RTE_PORT_SW_SPI_ADC_CS,
            .CLK = RTE_PORT_SW_SPI_SCLK,
            .MOSI = RTE_PORT_SW_SPI_MOSI,
            .MISO = RTE_PORT_SW_SPI_MISO,
        },
    .Baudrate = 40000000,
    .Mode = WD_DRIVER_SPI_SOFT_MODE_0, /* register bus : SPI mode 0 (= no-OS ad713x init) */
};

typedef struct {
    volatile uint32_t Flags; /* WDIF_FLAG_INITIALIZED / _POWERED / _CONFIGURED */
    volatile uint32_t Event; /* soft SPI events */
} ad713x_reg_info_t;

static ad713x_reg_info_t s_reg_info;
static const struct {
    ad713x_reg_info_t *Info;
    wd_softspi_resources_t *Drv;
} s_local = {&s_reg_info, &Driver_SPI_Soft_AD4134_Resources};
#define LOCAL_RES (&s_local)


/***************************************************************************************************************************************************************
 **********  AD7134 (https://github.com/analogdevicesinc/no-OS/blob/master/drivers/adc/ad713x/ad713x.c)
 **************************************************************************************************************************************************************/
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wpadded"
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wgnu-statement-expression-from-macro-expansion"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wpadded"
#pragma GCC diagnostic ignored "-Wsign-compare"
#endif

#define AD7134_1_SPI_CS       0
#define NO_OS_IS_ERR_VALUE(x) ((x) < 0)
#define NO_OS_BIT(x)          (1 << (x))
#define NO_OS_BITS_PER_LONG   32
#define NO_OS_GENMASK(h, l)                           \
    ({                                                \
        uint32_t t = (uint32_t)(~0UL);                \
        t = t << (NO_OS_BITS_PER_LONG - (h - l + 1)); \
        t = t >> (NO_OS_BITS_PER_LONG - (h + 1));     \
        t;                                            \
    })

/*--------------- generic_spi.h ---------------*/
/**
 * @brief specific SPI platform ops structure
 */
//extern const struct no_os_spi_platform_ops generic_spi_ops;

/*--------------- no_os_spi.h ---------------*/
/******************************************************************************/
/********************** Macros and Constants Definitions **********************/
/******************************************************************************/

#define NO_OS_SPI_CPHA 0x01
#define NO_OS_SPI_CPOL 0x02

/******************************************************************************/
/*************************** Types Declarations *******************************/
/******************************************************************************/

/**
 * @enum no_os_spi_mode
 * @brief SPI configuration for clock phase and polarity.
 */
typedef enum no_os_spi_mode {
    /** Data on rising, shift out on falling */
    NO_OS_SPI_MODE_0 = (0 | 0),
    /** Data on falling, shift out on rising */
    NO_OS_SPI_MODE_1 = (0 | NO_OS_SPI_CPHA),
    /** Data on falling, shift out on rising */
    NO_OS_SPI_MODE_2 = (NO_OS_SPI_CPOL | 0),
    /** Data on rising, shift out on falling */
    NO_OS_SPI_MODE_3 = (NO_OS_SPI_CPOL | NO_OS_SPI_CPHA)
} no_os_spi_mode;

/**
 * @enum no_os_spi_bit_order
 * @brief SPI configuration for bit order (MSB/LSB).
 */
typedef enum no_os_spi_bit_order {
    /** Most-significant bit (MSB) first */
    NO_OS_SPI_BIT_ORDER_MSB_FIRST = 0,
    /** Least-significant bit (LSB) first */
    NO_OS_SPI_BIT_ORDER_LSB_FIRST = 1,
} no_os_spi_bit_order;

/**
 * @struct no_os_spi_msg_list
 * @brief List item describing a SPI transfer
 */
struct no_os_spi_msg {
    /** Buffer with data to send. If NULL, 0x00 will be sent */
    uint8_t *tx_buff;
    /** Buffer where to store data. If NULL, incoming data won't be saved */
    uint8_t *rx_buff;
    /** Length of buffers. Must have equal size. */
    uint32_t bytes_number;
    /** If set, CS will be deasserted after the transfer */
    uint8_t cs_change;
};

/**
 * @struct no_os_spi_platform_ops
 * @brief Structure holding SPI function pointers that point to the platform
 * specific function
 */
struct no_os_spi_platform_ops;

/**
 * @struct no_os_spi_init_param
 * @brief Structure holding the parameters for SPI initialization
 */
typedef struct no_os_spi_init_param {
    /** Device ID */
    uint32_t device_id;
    /** maximum transfer speed */
    uint32_t max_speed_hz;
    /** SPI chip select */
    uint8_t chip_select;
    /** SPI mode */
    enum no_os_spi_mode mode;
    /** SPI bit order */
    enum no_os_spi_bit_order bit_order;
    const struct no_os_spi_platform_ops *platform_ops;
    /**  SPI extra parameters (device specific) */
    void *extra;
} no_os_spi_init_param;

/**
 * @struct no_os_spi_desc
 * @brief Structure holding SPI descriptor.
 */
typedef struct no_os_spi_desc {
    /** Device ID */
    uint32_t device_id;
    /** maximum transfer speed */
    uint32_t max_speed_hz;
    /** SPI chip select */
    uint8_t chip_select;
    /** SPI mode */
    enum no_os_spi_mode mode;
    /** SPI bit order */
    enum no_os_spi_bit_order bit_order;
    const struct no_os_spi_platform_ops *platform_ops;
    /**  SPI extra parameters (device specific) */
    void *extra;
} no_os_spi_desc;

/**
 * @struct no_os_spi_platform_ops
 * @brief Structure holding SPI function pointers that point to the platformfe
 * specific function
 */
struct no_os_spi_platform_ops {
    /** SPI initialization function pointer */
    int32_t (*init)(struct no_os_spi_desc **, const struct no_os_spi_init_param *);
    /** SPI write/read function pointer */
    int32_t (*write_and_read)(struct no_os_spi_desc *, uint8_t *, uint16_t);
    /** Iterate over the spi_msg array and send all messages at once */
    int32_t (*transfer)(struct no_os_spi_desc *, struct no_os_spi_msg *, uint32_t);
    /** SPI remove function pointer */
    int32_t (*remove)(struct no_os_spi_desc *);
};


/*--------------- ad713x.h (Header file for the ad713x Driver.) ---------------*/
/******************************************************************************/
/********************** Macros and Constants Definitions **********************/
/******************************************************************************/
/*
 * AD713X registers definition
 */
#define AD713X_REG_INTERFACE_CONFIG_A       0x00
#define AD713X_REG_INTERFACE_CONFIG_B       0x01
#define AD713X_REG_DEVICE_CONFIG            0x02
#define AD713X_REG_CHIP_TYPE                0x03
#define AD713X_REG_PRODUCT_ID_LSB           0x04
#define AD713X_REG_PRODUCT_ID_MSB           0x05
#define AD713X_REG_CHIP_GRADE               0x06
#define AD713X_REG_CHIP_INDEX               0x07
#define AD713X_REG_SCTATCH_PAD              0x0A
#define AD713X_REG_SPI_REVISION             0x0B
#define AD713X_REG_VENDOR_ID_LSB            0x0C
#define AD713X_REG_VENDOR_ID_MSB            0x0D
#define AD713X_REG_STREAM_MODE              0x0E
#define AD713X_REG_TRANSFER_REGISTER        0x0F
#define AD713X_REG_DEVICE_CONFIG1           0x10
#define AD713X_REG_DATA_PACKET_CONFIG       0x11
#define AD713X_REG_DIGITAL_INTERFACE_CONFIG 0x12
#define AD713X_REG_POWER_DOWN_CONTROL       0x13
#define AD713X_REG_AIN_RANGE_SELECT         0x14
#define AD713X_REG_DEVICE_STATUS            0x15
#define AD713X_REG_ODR_VAL_INT_LSB          0x16
#define AD713X_REG_ODR_VAL_INT_MID          0x17
#define AD713X_REG_ODR_VAL_INT_MSB          0x18
#define AD713X_REG_ODR_VAL_FLT_LSB          0x19
#define AD713X_REG_ODR_VAL_FLT_MID0         0x1A
#define AD713X_REG_ODR_VAL_FLT_MID1         0x1B
#define AD713X_REG_ODR_VAL_FLT_MSB          0x1C
#define AD713X_REG_CHANNEL_ODR_SELECT       0x1D
#define AD713X_REG_CHAN_DIG_FILTER_SEL      0x1E
#define AD713X_REG_FIR_BW_SEL               0x1F
#define AD713X_REG_GPIO_DIR_CTRL            0x20
#define AD713X_REG_GPIO_DATA                0x21
#define AD713X_REG_ERROR_PIN_SRC_CONTROL    0x22
#define AD713X_REG_ERROR_PIN_CONTROL        0x23
#define AD713X_REG_VCMBUF_CTRL              0x24
#define AD713X_REG_DIAGNOSTIC_CONTROL       0x25
#define AD713X_REG_MPC_CONFIG               0x26
#define AD713X_REG_CH0_GAIN_LSB             0x27
#define AD713X_REG_CH0_GAIN_MID             0x28
#define AD713X_REG_CH0_GAIN_MSB             0x29
#define AD713X_REG_CH0_OFFSET_LSB           0x2A
#define AD713X_REG_CH0_OFFSET_MID           0x2B
#define AD713X_REG_CH0_OFFSET_MSB           0x2C
#define AD713X_REG_CH1_GAIN_LSB             0x2D
#define AD713X_REG_CH1_GAIN_MID             0x2E
#define AD713X_REG_CH1_GAIN_MSB             0x2F
#define AD713X_REG_CH1_OFFSET_LSB           0x30
#define AD713X_REG_CH1_OFFSET_MID           0x31
#define AD713X_REG_CH1_OFFSET_MSB           0x32
#define AD713X_REG_CH2_GAIN_LSB             0x33
#define AD713X_REG_CH2_GAIN_MID             0x34
#define AD713X_REG_CH2_GAIN_MSB             0x35
#define AD713X_REG_CH2_OFFSET_LSB           0x36
#define AD713X_REG_CH2_OFFSET_MID           0x37
#define AD713X_REG_CH2_OFFSET_MSB           0x38
#define AD713X_REG_CH3_GAIN_LSB             0x39
#define AD713X_REG_CH3_GAIN_MID             0x3A
#define AD713X_REG_CH3_GAIN_MSB             0x3B
#define AD713X_REG_CH3_OFFSET_LSB           0x3C
#define AD713X_REG_CH3_OFFSET_MID           0x3D
#define AD713X_REG_CH3_OFFSET_MSB           0x3E
#define AD713X_REG_MCLK_COUNTER             0x3F
#define AD713X_REG_DIG_FILTER_OFUF          0x40
#define AD713X_REG_DIG_FILTER_SETTLED       0x41
#define AD713X_REG_INTERNAL_ERROR           0x42
#define AD713X_REG_POWER_OV_ERROR_1         0x43
#define AD713X_REG_POWER_UV_ERROR_1         0x44
#define AD713X_REG_POWER_OV_ERROR_2         0x45
#define AD713X_REG_POWER_UV_ERROR_2         0x46
#define AD713X_REG_SPI_ERROR                0x47
#define AD713X_REG_AIN_OR_ERROR             0x48
#define AD713X_REG_AVDD5_VALUE              0x49
#define AD713X_REG_DVDD5_VALUE              0x4A
#define AD713X_REG_VREF_VALUE               0x4B
#define AD713X_REG_LDOIN_VALUE              0x4C
#define AD713X_REG_AVDD1V8_VALUE            0x4D
#define AD713X_REG_DVDD1V8_VALUE            0x4E
#define AD713X_REG_CLKVDD_VALUE             0x4F
#define AD713X_REG_IOVDD_VALUE              0x50
#define AD713X_REG_TEMPERATURE_DATA         0x51

/*
 * AD713X_REG_INTERFACE_CONFIG_A
 */
#define AD713X_INT_CONFIG_A_SOFT_RESET_MSK      NO_OS_BIT(7)
#define AD713X_INT_CONFIG_A_ADDR_ASC_BIT_MSK    NO_OS_BIT(5)
#define AD713X_INT_CONFIG_A_SDO_ACTIVE_BIT_MSK  NO_OS_BIT(4)
#define AD713X_INT_CONFIG_A_SOFT_RESET_MIRR_MSK NO_OS_BIT(0)
#define AD713X_INT_CONFIG_A_ADDR_ASC_MIRR_MSK   NO_OS_BIT(2)
#define AD713X_INT_CONFIG_A_SDO_ACTIVE_MIRR_MSK NO_OS_BIT(3)

/*
 * AD713X_REG_INTERFACE_CONFIG_B
 */
#define AD713X_INT_CONFIG_B_SINGLE_INSTR_MSK NO_OS_BIT(7)
#define AD713X_INT_CONFIG_B_M_S_RD_CTRL_MSK  NO_OS_BIT(5)
#define AD713X_INT_CONFIG_B_DIG_IF_RST_MSK   NO_OS_BIT(1)

/*
 * AD713X_REG_DEVICE_CONFIG
 */
#define AD713X_DEV_CONFIG_OP_IN_PROGRESS_MSK NO_OS_BIT(5)
#define AD713X_DEV_CONFIG_NO_CHIP_ERR_MSK    NO_OS_BIT(4)
#define AD713X_DEV_CONFIG_PWR_MODE_MSK       NO_OS_BIT(0)

/*
 * AD713X_REG_CHIP_TYPE
 */
#define AD713X_CHIP_TYPE_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_CHIP_TYPE_BITS_MODE(x) (((x) & 0xFF) << 0)
#define AD713X_CHIP_TYPE              0x07

/*
 * AD713X_REG_PRODUCT_ID_LSB
 */
#define AD713X_PRODUCT_ID_LSB_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_PRODUCT_ID_LSB_BITS_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_PRODUCT_ID_MSB
 */
#define AD713X_PRODUCT_ID_MSB_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_PRODUCT_ID_MSB_BITS_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHIP_GRADE
 */
#define AD713X_CHIP_GRADE_PROD_GRADE_BITS_MSK      NO_OS_GENMASK(7, 4)
#define AD713X_CHIP_GRADE_PROD_GRADE_BITS_MODE(x)  (((x) & 0x0F) << 4)
#define AD713X_CHIP_GRADE_DEV_VERSION_BITS_MSK     NO_OS_GENMASK(3, 0)
#define AD713X_CHIP_GRADE_DEV_VERSION_BITS_MODE(x) (((x) & 0x0F) << 0)

/*
 * AD713X_REG_CHIP_INDEX
 */
#define AD713X_SILICON_REV_ID_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_SILICON_REV_ID_BITS_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_SCRATCH_PAD
 */
#define AD713X_SCRATCH_PAD_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_SCRATCH_PAD_BITS_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_SPI_REVISION
 */
#define AD713X_SPI_REVISION_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_SPI_REVISION_BITS_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_VENDOR_ID_LSB
 */
#define AD713X_VENDOR_ID_LSB_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_VENDOR_ID_LSB_BITS_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_VENDOR_ID_MSB
 */
#define AD713X_VENDOR_ID_MSB_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_VENDOR_ID_MSB_BITS_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_STREAM_MODE
 */
#define AD713X_STREAM_MODE_BITS_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_STREAM_MODE_BITS_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_TRANSFER_REGISTER
 */
#define AD713X_TRANSFER_MASTER_SLAVE_TX_BIT_MSK NO_OS_BIT(0)

/*
 * AD713X_REG_DEVICE_CONFIG1
 */
#define AD713X_DEV_CONFIG1_MPC_MAGPHA_EN_MSK    NO_OS_BIT(6)
#define AD713X_DEV_CONFIG1_MPC_MAG_EN_MSK       NO_OS_BIT(5)
#define AD713X_DEV_CONFIG1_AA_MODE_MSK          NO_OS_BIT(4)
#define AD713X_DEV_CONFIG1_SDO_PIN_SRC_SEL_MSK  NO_OS_BIT(2)
#define AD713X_DEV_CONFIG1_REF_GAIN_CORR_EN_MSK NO_OS_BIT(1)
#define AD713X_DEV_CONFIG1_CLKOUT_EN_MSK        NO_OS_BIT(0)

/*
 * AD713X_REG_DATA_PACKET_CONFIG
 */
#define AD713X_DATA_PACKET_CONFIG_CRC_POLY_RST_MSK  NO_OS_BIT(7)
#define AD713X_DATA_PACKET_CONFIG_FRAME_MSK         NO_OS_GENMASK(6, 4)
#define AD713X_DATA_PACKET_CONFIG_FRAME_MODE(x)     (((x) & 0x7) << 4)
#define AD713X_DATA_PACKET_CONFIG_DCLK_FREQ_MSK     NO_OS_GENMASK(3, 0)
#define AD713X_DATA_PACKET_CONFIG_DCLK_FREQ_MODE(x) (((x) & 0xF) << 0)

/*
 * AD713X_REG_DIGITAL_INTERFACE_CONFIG
 */
#define AD713X_DIG_INT_CONFIG_DAISY_CHAIN_NUM_MSK     NO_OS_GENMASK(7, 4)
#define AD713X_DIG_INT_CONFIG_DAISY_CHAIN_NUM_MODE(x) (((x) & 0xF) << 4)
#define AD713X_DIG_INT_CONFIG_AVG_SEL_MSK             NO_OS_GENMASK(3, 2)
#define AD713X_DIG_INT_CONFIG_AVG_SEL_MODE(x)         (((x) & 0x3) << 2)
#define AD713X_DIG_INT_CONFIG_FORMAT_MSK              NO_OS_GENMASK(1, 0)
#define AD713X_DIG_INT_CONFIG_FORMAT_MODE(x)          (((x) & 0x3) << 0)

/*
 * AD713X_REG_POWER_DOWN_CONTROL
 */
#define AD713X_PWRDN_CTRL_PWRDN_CH_MSK(ch)        NO_OS_BIT(ch)
#define AD713X_PWRDN_CTRL_PWRDN_AUXADC_MSK        NO_OS_BIT(2)
#define AD713X_PWRDN_CTRL_PWRDN_LDO_MSK           NO_OS_BIT(1)
#define AD713X_PWRDN_CTRL_PWRDN_SLEEP_MODE_EN_MSK NO_OS_BIT(0)

/*
 * AD713X_REG_AIN_RANGE_SELECT
 */
#define AD713X_AIN_RANGE_SEL_CH_MSK(ch) NO_OS_BIT(ch)

/*
 * AD713X_REG_DEVICE_STATUS
 */
#define AD713X_DEV_STAT_DCLKMODE_MSK NO_OS_BIT(5)
#define AD713X_DEV_STAT_DCLKIO_MSK   NO_OS_BIT(4)
#define AD713X_DEV_STAT_MODE_MSK     NO_OS_BIT(3)
#define AD713X_DEV_STAT_CLKSEL_MSK   NO_OS_BIT(2)
#define AD713X_DEV_STAT_FUSE_ECC_MSK NO_OS_BIT(1)
#define AD713X_DEV_STAT_PLL_LOCK_MSK NO_OS_BIT(0)

/*
 * AD713X_REG_ODR_VAL_INT_LSB
 */
#define AD713X_ODR_VAL_INT_LSB_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_INT_LSB_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_INT_MID
 */
#define AD713X_ODR_VAL_INT_MID_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_INT_MID_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_INT_MSB
 */
#define AD713X_ODR_VAL_INT_MSB_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_INT_MSB_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_FLT_LSB
 */
#define AD713X_ODR_VAL_FLT_LSB_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_FLT_LSB_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_FLT_MID0
 */
#define AD713X_ODR_VAL_FLT_MID0_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_FLT_MID0_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_FLT_MID1
 */
#define AD713X_ODR_VAL_FLT_MID1_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_FLT_MID1_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_ODR_VAL_FLT_MSB
 */
#define AD713X_ODR_VAL_FLT_MSB_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_ODR_VAL_FLT_MSB_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHANNEL_ODR_SELECT
 */
#define AD713X_ODR_RATE_SEL_CH_MSK(ch)     (NO_OS_GENMASK(1, 0) << (2 * ch))
#define AD713X_ODR_RATE_SEL_CH_MODE(x, ch) (((x) & 0x3) << (2 * ch))

/*
 * AD713X_REG_CHAN_DIG_FILTER_SEL
 */
#define AD713X_DIGFILTER_SEL_CH_MSK(ch)     (NO_OS_GENMASK(1, 0) << (2 * ch))
#define AD713X_DIGFILTER_SEL_CH_MODE(x, ch) (((x) & 0x3) << (2 * ch))

/*
 * AD713X_REG_FIR_BW_SEL
 */
#define AD713X_FIR_BW_SEL_CH_MSK(ch) NO_OS_BIT(ch)

/*
 * AD713X_REG_GPIO_DIR_CTRL
 */
#define AD713X_GPIO_IO_CTRL_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_GPIO_IO_CTRL_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_GPIO_DATA
 */
#define AD713X_GPIO_DATA_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_GPIO_DATA_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_ERROR_PIN_SRC_CONTROL
 */
#define AD713X_ERR_PIN_EN_OR_AIN_MSK   NO_OS_BIT(5)
#define AD713X_ERR_PIN_EN_INTERNAL_MSK NO_OS_BIT(4)
#define AD713X_ERR_PIN_EN_SPI_MSK      NO_OS_BIT(3)
#define AD713X_ERR_PIN_EN_LDO_XOSC_MSK NO_OS_BIT(2)
#define AD713X_ERR_PIN_EN_TEMP_MSK     NO_OS_BIT(1)
#define AD713X_ERR_PIN_EN_PWR_MSK      NO_OS_BIT(0)

/*
 * AD713X_REG_ERROR_PIN_CONTROL
 */
#define AD713X_ERR_PIN_IN_STATUS_MSK NO_OS_BIT(2)
#define AD713X_ERR_PIN_IN_EN_MSK     NO_OS_BIT(1)
#define AD713X_ERR_PIN_OUT_EN_MSK    NO_OS_BIT(0)

/*
 * AD713X_REG_VCMBUF_CTRL
 */
#define AD713X_VCMBUF_CTRL_PWRDN_MSK           NO_OS_BIT(6)
#define AD713X_VCMBUF_CTRL_REF_DIV_SEL_MSK     NO_OS_GENMASK(5, 1)
#define AD713X_VCMBUF_CTRL_REF_DIV_SEL_MODE(x) (((x) & 0x1F) << 1)
#define AD713X_VCMBUF_CTRL_REF_SEL_MSK         NO_OS_BIT(0)

/*
 * AD713X_REG_DIAGNOSTIC_CONTROL
 */
#define AD713X_DIAGCTRL_ERR_OR_AIN_EN_MSK  NO_OS_BIT(5)
#define AD713X_DIAGCTRL_ERR_PWR_MON_EN_MSK NO_OS_BIT(4)
#define AD713X_DIAGCTRL_MCLK_CNT_EN_MSK    NO_OS_BIT(3)
#define AD713X_DIAGCTRL_ERR_SPI_CRC_EN_MSK NO_OS_BIT(2)
#define AD713X_DIAGCTRL_ERR_MM_CRC_EN_MSK  NO_OS_BIT(1)
#define AD713X_DIAGCTRL_FUSE_CRC_CHECK_MSK NO_OS_BIT(0)

/*
 * AD713X_REG_MPC_CONFIG
 */
#define AD713X_MPC_CLKDEL_EN_CH_MSK(ch)     (NO_OS_GENMASK(1, 0) << (2 * ch))
#define AD713X_MPC_CLKDEL_EN_CH_MODE(x, ch) (((x) & 0x3) << (2 * ch))

/*
 * AD713X_REG_CHx_GAIN_LSB
 */
#define AD713X_CH_GAIN_LSB_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_CH_GAIN_LSB_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHx_GAIN_MID
 */
#define AD713X_CH_GAIN_MID_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_CH_GAIN_MID_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHx_GAIN_MSB
 */
#define AD713X_CH_GAIN_CAL_SEL_MSK NO_OS_BIT(4)
#define AD713X_CH_GAIN_MSB_MSK     NO_OS_GENMASK(3, 0)
#define AD713X_CH_GAIN_MSB_MODE(x) (((x) & 0xF) << 0)

/*
 * AD713X_REG_CHx_OFFSET_LSB
 */
#define AD713X_CH_OFFSET_LSB_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_CH_OFFSET_LSB_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHx_OFFSET_MID
 */
#define AD713X_CH_OFFSET_MID_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_CH_OFFSET_MID_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_CHx_OFFSET_MSB
 */
#define AD713X_CH_OFFSET_CAL_EN_MSK  NO_OS_BIT(7)
#define AD713X_CH_OFFSET_MSB_MSK     NO_OS_GENMASK(6, 0)
#define AD713X_CH_OFFSET_MSB_MODE(x) (((x) & 0x7F) << 0)

/*
 * AD713X_REG_MCLK_COUNTER
 */
#define AD713X_MCLK_COUNT_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_MCLK_COUNT_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_DIG_FILTER_OFUF
 */
#define AD713X_DIGFILTER_ERR_OFUF_CH_MSK(ch) NO_OS_BIT(ch)

/*
 * AD713X_REG_DIG_FILTER_SETTLED
 */
#define AD713X_DIGFILTER_CH_SETTLED_MSK(ch) NO_OS_BIT(ch)

/*
 * AD713X_REG_INTERNAL_ERROR
 */
#define AD713X_INT_ERR_NO_CLOCK_MSK NO_OS_BIT(5)
#define AD713X_INT_ERR_TEMP_MSK     NO_OS_BIT(4)
#define AD713X_INT_ERR_DCLK_MSK     NO_OS_BIT(3)
#define AD713X_INT_ERR_FUSE_CRC_MSK NO_OS_BIT(2)
#define AD713X_INT_ERR_ASRC_MSK     NO_OS_BIT(1)
#define AD713X_INT_ERR_MM_CRC_MSK   NO_OS_BIT(0)

/*
 * AD713X_REG_POWER_OV_ERROR_1
 */
#define AD713X_POWER_ERR_OV_IOVDD_MSK   NO_OS_BIT(3)
#define AD713X_POWER_ERR_OV_CLKVDD_MSK  NO_OS_BIT(2)
#define AD713X_POWER_ERR_OV_DVDD1V8_MSK NO_OS_BIT(1)
#define AD713X_POWER_ERR_OV_AVDD1V8_MSK NO_OS_BIT(0)

/*
 * AD713X_REG_POWER_UV_ERROR_1
 */
#define AD713X_POWER_ERR_UV_IOVDD_MSK   NO_OS_BIT(3)
#define AD713X_POWER_ERR_UV_CLKVDD_MSK  NO_OS_BIT(2)
#define AD713X_POWER_ERR_UV_DVDD1V8_MSK NO_OS_BIT(1)
#define AD713X_POWER_ERR_UV_AVDD1V8_MSK NO_OS_BIT(0)

/*
 * AD713X_REG_POWER_OV_ERROR_2
 */
#define AD713X_POWER_ERR_OV_VREF_MSK  NO_OS_BIT(3)
#define AD713X_POWER_ERR_OV_LDOIN_MSK NO_OS_BIT(2)
#define AD713X_POWER_ERR_OV_DVDD5_MSK NO_OS_BIT(1)
#define AD713X_POWER_ERR_OV_AVDD5_MSK NO_OS_BIT(0)

/*
 * AD713X_REG_POWER_UV_ERROR_2
 */
#define AD713X_POWER_ERR_UV_VREF_MSK  NO_OS_BIT(3)
#define AD713X_POWER_ERR_UV_LDOIN_MSK NO_OS_BIT(2)
#define AD713X_POWER_ERR_UV_DVDD5_MSK NO_OS_BIT(1)
#define AD713X_POWER_ERR_UV_AVDD5_MSK NO_OS_BIT(0)

/*
 * AD713X_REG_SPI_ERROR
 */
#define AD713X_SPI_ERROR_CRC_MSK      NO_OS_BIT(3)
#define AD713X_SPI_ERROR_SCLK_CNT_MSK NO_OS_BIT(2)
#define AD713X_SPI_ERROR_WRITE_MSK    NO_OS_BIT(1)
#define AD713X_SPI_ERROR_READ_MSK     NO_OS_BIT(0)

/*
 * AD713X_REG_AIN_OR_ERROR
 */
#define AD713X_ERR_OR_AIN_MSK(ch) NO_OS_BIT(ch)

/*
 * AD713X_REG_AVDD5_VALUE
 */
#define AD713X_AVDD5_VALUE_PIN_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_AVDD5_VALUE_PIN_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_DVDD5_VALUE
 */
#define AD713X_DVDD5_VALUE_PIN_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_DVDD5_VALUE_PIN_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_VREF_VALUE
 */
#define AD713X_VREF_VALUE_PIN_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_VREF_VALUE_PIN_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_LDOIN_VALUE
 */
#define AD713X_LDOIN_VALUE_PIN_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_LDOIN_VALUE_PIN_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_AVDD1V8_VALUE
 */
#define AD713X_AVDD1V8_VALUE_PIN_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_AVDD1V8_VALUE_PIN_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_DVDD1V8_VALUE
 */
#define AD713X_DVDD1V8_VALUE_PIN_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_DVDD1V8_VALUE_PIN_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_CLKVDD_VALUE
 */
#define AD713X_CLKVDD_VALUE_PIN_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_CLKVDD_VALUE_PIN_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_IOVDD_VALUE
 */
#define AD713X_IOVDD_VALUE_PIN_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_IOVDD_VALUE_PIN_MODE(x) (((x) & 0xFF) << 0)

/*
 * AD713X_REG_TEMPERATURE_DATA
 */
#define AD713X_TEMP_DATA_MSK     NO_OS_GENMASK(7, 0)
#define AD713X_TEMP_DATA_MODE(x) (((x) & 0xFF) << 0)

#define AD713X_REG_READ(x) ((1 << 7) | (x & 0x7F))

/******************************************************************************/
/*************************** Types Declarations *******************************/
/******************************************************************************/

/**
 * @enum ad713x_power_mode
 * @brief AD713x power modes
 */
enum ad713x_power_mode {
    /** Low power mode option */
    LOW_POWER,
    /** Full power mode option */
    HIGH_POWER
};

/**
 * @enum ad713x_adc_data_len
 * @brief AD713x possible number of bits per data sample
 */
enum ad713x_adc_data_len {
    /** 16 bit data sample */
    ADC_16_BIT_DATA,
    /** 24 bit data sample */
    ADC_24_BIT_DATA,
    /** 32 bit data sample */
    ADC_32_BIT_DATA,
    /** To know when to stop when cycling between them */
    INVALID
};

/**
 * @enum ad713x_crc_header
 * @brief AD713x possible data CRC header choices
 */
enum ad713x_crc_header {
    /** Data sample comes with no CRC attached */
    NO_CRC,
    /** Data sample comes with 6-bit CRC attached */
    CRC_6,
    /** Data sample comes with 8-bit CRC attached */
    CRC_8
};

/**
 * @enum ad713x_doutx_format
 * @brief AD713x list for possible output modes
 */
enum ad713x_doutx_format {
    /** Single channel Daisy-chain mode */
    SINGLE_CH_DC,
    /** Dual channel Daisy-chain mode */
    DUAL_CH_DC,
    /** Quad-channel parallel output mode */
    QUAD_CH_PO,
    /** Channel average mode */
    CH_AVG_MODE
};

/**
 * @enum ad713x_dig_filter_sel
 * @brief AD713x list of input filters.
 */
enum ad713x_dig_filter_sel {
    /** Wideband filter (Finite impulse response) */
    FIR,
    /** Sinc6 filter */
    SINC6,
    /** Sinc3 filter */
    SINC3,
    /** Sinc3 filter with 50Hz and 60Hz rejection */
    SINC3_50_60_REJ
};

/**
 * @enum ad713x_channels
 * @brief AD713x list of channels
 */
enum ad713x_channels {
    /** Channel 0 */
    CH0,
    /** Channel 1 */
    CH1,
    /** Channel 2 */
    CH2,
    /** Channel 3 */
    CH3,
    /** Max number of channels */
    AD713X_CH_MAX
};

/**
 * @enum ad717x_mpc_clkdel
 * @brief AD713x list of clock delays
 */
enum ad717x_mpc_clkdel {
    /** No delay */
    DELAY_NONE,
    /** One clock cycle delay */
    DELAY_1_CLOCKS,
    /** Two clock cycles delay */
    DELAY_2_CLOCKS
};

/**
 * @struct ad713x_dev
 * @brief AD713x driver handler structure
 */
struct ad713x_dev {
    /** SPI layer handler. */
    struct no_os_spi_desc *spi_desc;
    /** MODE GPIO handler. */
    struct no_os_gpio_desc *gpio_mode;
    /** DCLKMODE GPIO handler. */
    struct no_os_gpio_desc *gpio_dclkmode;
    /** DCLKIO GPIO handler. */
    struct no_os_gpio_desc *gpio_dclkio;
    /** RESET GPIO handler. */
    struct no_os_gpio_desc *gpio_resetn;
    /** PDN GPIO handler. */
    struct no_os_gpio_desc *gpio_pnd;
    /** Length of data in bits. */
    enum ad713x_adc_data_len adc_data_len;
    /** CRC option. */
    enum ad713x_crc_header crc_header;
    /** MODE GPIO starting value */
    bool mode_master_nslave;
};

/**
 * @struct ad713x_init_param
 * @brief AD713x driver initialization structure
 */
struct ad713x_init_param {
    /** SPI layer initialization structure. */
    struct no_os_spi_init_param spi_init_prm;
    /** MODE GPIO initialization structure. */
    struct no_os_gpio_init_param *gpio_mode;
    /** DCLKMODE GPIO initialization structure. */
    struct no_os_gpio_init_param *gpio_dclkmode;
    /** DCLKIO GPIO initialization structure. */
    struct no_os_gpio_init_param *gpio_dclkio;
    /** RESET GPIO initialization structure. */
    struct no_os_gpio_init_param *gpio_resetn;
    /** PDN GPIO initialization structure. */
    struct no_os_gpio_init_param *gpio_pnd;
    /** MODE GPIO starting value */
    bool mode_master_nslave;
    /** DCLKMODE GPIO starting value */
    bool dclkmode_free_ngated;
    /** DCLKIO GPIO starting value */
    bool dclkio_out_nin;
    /** PDN GPIO starting value */
    bool pnd;
    /** Length of data in bits. */
    enum ad713x_adc_data_len adc_data_len;
    /** CRC option. */
    enum ad713x_crc_header crc_header;
    enum ad713x_doutx_format format;
    /** Clock delay state. */
    bool clk_delay_en;
    /** SPI layer handler if the SPI bus is shared with another device. In this
   *  case the SPI should not be initialized again. */
    struct no_os_spi_desc *spi_common_dev;
};

/******************************************************************************/
/************************ Functions Declarations ******************************/
/******************************************************************************/

/** Read from device. */
static int32_t ad713x_spi_reg_read(struct ad713x_dev *dev, uint8_t reg_addr, uint8_t *reg_data);

/** Write to device. */
static int32_t ad713x_spi_reg_write(struct ad713x_dev *dev, uint8_t reg_addr, uint8_t reg_data);

/** SPI write to device using a mask. */
static int32_t ad713x_spi_write_mask(struct ad713x_dev *dev, uint8_t reg_addr, uint32_t mask,
                                     uint8_t data);

/** Device power mode control. */
static int32_t ad713x_set_power_mode(struct ad713x_dev *dev, enum ad713x_power_mode mode);

/** ADC conversion data output frame control. */
static int32_t ad713x_set_out_data_frame(struct ad713x_dev *dev,
                                         enum ad713x_adc_data_len adc_data_len,
                                         enum ad713x_crc_header crc_header);

/** DOUTx output format configuration. */
static int32_t ad713x_dout_format_config(struct ad713x_dev *dev, enum ad713x_doutx_format format);

/** Magnitude and phase matching calibration clock delay enable for all channels
 *  at 2 clock delay. */
static int32_t ad713x_mag_phase_clk_delay(struct ad713x_dev *dev, bool clk_delay_en);

static int32_t ad713x_mag_phase_clk_delay_chan(struct ad713x_dev *dev, enum ad713x_channels chan,
                                               enum ad717x_mpc_clkdel mode);

/** Digital filter type selection for each channel. */
static int32_t ad713x_dig_filter_sel_ch(struct ad713x_dev *dev, enum ad713x_dig_filter_sel filter,
                                        enum ad713x_channels ch);

/** Enable/Disable CLKOUT output. */
static int32_t ad713x_clkout_output_en(struct ad713x_dev *dev, bool enable);

/** Enable/Disable reference gain correction. */
static int32_t ad713x_ref_gain_correction_en(struct ad713x_dev *dev, bool enable);

/** Select the wideband filter bandwidth for a channel. */
static int32_t ad713x_wideband_bw_sel(struct ad713x_dev *dev, enum ad713x_channels ch,
                                      uint8_t wb_opt);

/** Initialize the device. */
static int32_t ad713x_init(struct ad713x_dev **device, struct ad713x_init_param *init_param);

/** Free the resources allocated by ad713x_init(). */
static int32_t ad713x_remove(struct ad713x_dev *dev);


static int32_t ad713x_set_odr(struct ad713x_dev *dev, fpu_t sps);
static int32_t ad713x_get_odr(struct ad713x_dev *dev, fpu_t *sps);


static struct ad713x_dev ad713x_dev_instance = {
    0,
};
static struct no_os_spi_desc spi_desc_instance = {
    0,
};

/***************************************************************************************************************************************************************
 **********  AD7134 (https://github.com/analogdevicesinc/no-OS/blob/master/drivers/adc/ad713x/ad713x.c)
 **************************************************************************************************************************************************************/

/*--------------- no_os_spi.c (Implementation of the SPI Interface) ---------------*/
/******************************************************************************/
/************************ Functions Definitions *******************************/
/******************************************************************************/
/**
 * @brief Initialize the SPI communication peripheral.
 * @param desc - The SPI descriptor.
 * @param param - The structure that contains the SPI parameters.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t generic_spi_init(struct no_os_spi_desc **desc,
                                const struct no_os_spi_init_param *param) {
    no_os_spi_desc *descriptor = &spi_desc_instance;
    int32_t ret = WD_CODE_OK;

    uint32_t control = WD_SPI_SOFT_MODE_MASTER | WD_SPI_SOFT_DATA_BITS(8) | WD_SPI_SOFT_MSB_LSB |
                       WD_SPI_SOFT_SS_MASTER_HW_OUTPUT;

    if (!desc || !param->max_speed_hz) {
        return -1;
    }

    if ((LOCAL_RES->Info->Flags & WDIF_FLAG_INITIALIZED) == 0U) {
        return (WD_CODE_ERROR);
    }

    switch (param->mode) {
    case NO_OS_SPI_MODE_0:
        control |= WD_SPI_SOFT_CPOL0_CPHA0;
        break;

    case NO_OS_SPI_MODE_1:
        control |= WD_SPI_SOFT_CPOL0_CPHA1;
        break;

    case NO_OS_SPI_MODE_2:
        control |= WD_SPI_SOFT_CPOL1_CPHA0;
        break;

    case NO_OS_SPI_MODE_3:
        control |= WD_SPI_SOFT_CPOL1_CPHA1;
        break;
    default:
        break;
    }

    ret = wd_softspi_control(LOCAL_RES->Drv, control, param->max_speed_hz);
    if (ret != WD_CODE_OK) {
        return (WD_CODE_ERROR);
    }

    descriptor->device_id = param->device_id;
    descriptor->max_speed_hz = param->max_speed_hz;
    descriptor->chip_select = param->chip_select;
    descriptor->mode = param->mode;
    descriptor->bit_order = param->bit_order;

    *desc = descriptor;

    return 0;
}

/**
 * @brief Free the resources allocated by no_os_spi_init().
 * @param desc - The SPI descriptor.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t generic_spi_remove(struct no_os_spi_desc *desc) {
    UNUSED(desc);
    return 0;
}

/**
 * @brief Write and read data to/from SPI.
 * @param desc - The SPI descriptor.
 * @param data - The buffer with the transmitted/received data.
 * @param bytes_number - Number of bytes to write/read.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t generic_spi_write_and_read(struct no_os_spi_desc *desc, uint8_t *data,
                                          uint16_t bytes_number) {
    int32_t ret = WD_CODE_OK;

    static uint8_t generic_spi_write_and_read_tx_buf[16];

    if (bytes_number >= sizeof(generic_spi_write_and_read_tx_buf)) {
        bytes_number = 2;
        WD_LOG_CRITICAL();
    }

    memcpy(generic_spi_write_and_read_tx_buf, data, bytes_number);

    UNUSED(desc);

    if ((LOCAL_RES->Info->Flags & WDIF_FLAG_CONFIGURED) == 0U) {
        return (WD_CODE_OK);
    }
#if _CONF_CONSOLE_LEVEL_LOCAL_VV >= 4
    WD_PRINT_DEBUG(WD_MSG_FRAME_DUMP_LOG, "ADC Config SPI", WD_MSG_MAGIC, WD_NET_TX,
                   generic_spi_write_and_read_tx_buf, bytes_number);
    //  wd_time_wait_us(1);	// DUMP_LOG 시 깨짐 발생_이건 USB 콘솔문제인거 같음.
#endif
    LOCAL_RES->Info->Event = 0;
    if (wd_softspi_transfer(LOCAL_RES->Drv, generic_spi_write_and_read_tx_buf, data,
                            bytes_number) != WD_CODE_OK) {
        WD_LOG_ERROR();
        ret = WD_CODE_ERROR;
    }
//  WD_WAIT_WHILE((LOCAL_RES->Info->Event & WD_SPI_SOFT_EVENT_TRANSFER_COMPLETE) != WD_SPI_SOFT_EVENT_TRANSFER_COMPLETE, 100000);
#if _CONF_CONSOLE_LEVEL_LOCAL_VV >= 4
    WD_PRINT_DEBUG(WD_MSG_FRAME_DUMP_LOG, "ADC Config SPI", WD_MSG_MAGIC, WD_NET_RX, data,
                   bytes_number);
//  wd_time_wait_us(1);	// DUMP_LOG 시 깨짐 발생_이건 USB 콘솔문제인거 같음.
#endif
    return ret;
}

/**
 * @brief Generic platform SPI ops
 */
static const struct no_os_spi_platform_ops generic_spi_ops = {.init = &generic_spi_init,
                                                              .write_and_read =
                                                                  &generic_spi_write_and_read,
                                                              .remove = &generic_spi_remove};


/***************************************************************************************************************************************************************
 **********  no_os_spi.c (Implementation of the SPI Interface)
 **************************************************************************************************************************************************************/
/**
 * @brief Initialize the SPI communication peripheral.
 * @param desc - The SPI descriptor.
 * @param param - The structure that contains the SPI parameters.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t no_os_spi_init(struct no_os_spi_desc **desc,
                              const struct no_os_spi_init_param *param) {
    if (!param) {
        return -1;
    }

    if ((param->platform_ops->init(desc, param))) {
        return -1;
    }

    (*desc)->platform_ops = param->platform_ops;

    return 0;
}

/**
 * @brief Free the resources allocated by no_os_spi_init().
 * @param desc - The SPI descriptor.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t no_os_spi_remove(struct no_os_spi_desc *desc) {
    return desc->platform_ops->remove(desc);
}

/**
 * @brief Write and read data to/from SPI.
 * @param desc - The SPI descriptor.
 * @param data - The buffer with the transmitted/received data.
 * @param bytes_number - Number of bytes to write/read.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t no_os_spi_write_and_read(struct no_os_spi_desc *desc, uint8_t *data,
                                        uint16_t bytes_number) {
    return desc->platform_ops->write_and_read(desc, data, bytes_number);
}

#if 0
/**
 * @brief  Iterate over head list and send all spi messages
 * @param desc - The SPI descriptor.
 * @param msgs - Array of messages.
 * @param len - Number of messages in the array.
 * @return 0 in case of success, negativ error code otherwise.
 */
static int32_t no_os_spi_transfer(struct no_os_spi_desc *desc,
         struct no_os_spi_msg *msgs,
         uint32_t len)
{
  int32_t  ret;
  uint32_t i;

  if (!desc || !desc->platform_ops)
    return -EINVAL;

  if (desc->platform_ops->transfer)
    return desc->platform_ops->transfer(desc, msgs, len);

  for (i = 0; i < len; i++) {
    if (msgs[i].rx_buff != msgs[i].tx_buff || !msgs[i].tx_buff)
      return -EINVAL;
    ret = no_os_spi_write_and_read(desc, msgs[i].rx_buff,
                 (uint16_t)msgs[i].bytes_number);
    if (NO_OS_IS_ERR_VALUE(ret))
      return ret;
  }

  return 0;
}
#endif


/*--------------- ad713x.c (Implementation of ad713x Driver) ---------------*/
/******************************************************************************/
/***************************** Variable definition ****************************/
/******************************************************************************/

/* AD4134 (= AD7134) output data frames, index = DATA_PACKET_CONFIG FRAME mode (no-OS table, AD7134 row) */
static const int ad713x_output_data_frame[7][2] = {
    {ADC_16_BIT_DATA, NO_CRC},
    {ADC_16_BIT_DATA, CRC_6},
    {ADC_24_BIT_DATA, NO_CRC},
    {ADC_24_BIT_DATA, CRC_6},
    {ADC_16_BIT_DATA, CRC_8},
    {ADC_24_BIT_DATA, CRC_8},
    {INVALID},
};

/******************************************************************************/
/************************** Functions Implementation **************************/
/******************************************************************************/

/**
 * @brief Read from device.
 * @param dev - The device structure.
 * @param reg_addr - The register address.
 * @param reg_data - The register data.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_spi_reg_read(struct ad713x_dev *dev, uint8_t reg_addr, uint8_t *reg_data) {
    int32_t ret;
    uint8_t buf[2];

    buf[0] = AD713X_REG_READ(reg_addr);
    buf[1] = 0x00;

    ret = no_os_spi_write_and_read(dev->spi_desc, buf, 2);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        return -1;
    }
    *reg_data = buf[1];

    return 0;
}

/**
 * @brief Write to device.
 * @param dev - The device structure.
 * @param reg_addr - The register address.
 * @param reg_data - The register data.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_spi_reg_write(struct ad713x_dev *dev, uint8_t reg_addr, uint8_t reg_data) {
    uint8_t buf[2];

    buf[0] = reg_addr;
    buf[1] = reg_data;

    return no_os_spi_write_and_read(dev->spi_desc, buf, 2);
}

/**
 * @brief SPI write to device using a mask.
 * @param dev - The device structure.
 * @param reg_addr - The register address.
 * @param mask - The mask.
 * @param data - The register data.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_spi_write_mask(struct ad713x_dev *dev, uint8_t reg_addr, uint32_t mask,
                                     uint8_t data) {
    uint8_t reg_data;
    int32_t ret;

    ret = ad713x_spi_reg_read(dev, reg_addr, &reg_data);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        return -1;
    }
    reg_data = (uint8_t)(reg_data & ~mask);
    reg_data |= data;

    return ad713x_spi_reg_write(dev, reg_addr, reg_data);
}

/**
 * @brief Device power mode control.
 * @param dev - The device structure.
 * @param mode - Type of power mode
 *      Accepted values: LOW_POWER
 *           HIGH_POWER
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_set_power_mode(struct ad713x_dev *dev, enum ad713x_power_mode mode) {
    if (mode == LOW_POWER) {
        return ad713x_spi_write_mask(dev, AD713X_REG_DEVICE_CONFIG, AD713X_DEV_CONFIG_PWR_MODE_MSK,
                                     0);
    } else if (mode == HIGH_POWER) {
        return ad713x_spi_write_mask(dev, AD713X_REG_DEVICE_CONFIG, AD713X_DEV_CONFIG_PWR_MODE_MSK,
                                     1);
    }

    return -1;
}

/**
 * @brief ADC conversion data output frame control.
 * @param dev - The device structure.
 * @param adc_data_len - Data conversion length
 *        Accepted values: ADC_16_BIT_DATA
 *             ADC_24_BIT_DATA
 *             ADC_32_BIT_DATA
 * @param crc_header - CRC header
 *        Accepted values: NO_CRC
 *             CRC_6
 *             CRC_8
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_set_out_data_frame(struct ad713x_dev *dev,
                                         enum ad713x_adc_data_len adc_data_len,
                                         enum ad713x_crc_header crc_header) {
    uint8_t i = 0;

    while (ad713x_output_data_frame[i][0] != INVALID) {
        if ((adc_data_len == ad713x_output_data_frame[i][0]) &&
            (crc_header == ad713x_output_data_frame[i][1])) {
            return ad713x_spi_write_mask(dev, AD713X_REG_DATA_PACKET_CONFIG,
                                         AD713X_DATA_PACKET_CONFIG_FRAME_MSK,
                                         (uint8_t)AD713X_DATA_PACKET_CONFIG_FRAME_MODE(i));
        }
        i++;
    }

    return -1;
}

/**
 * @brief DOUTx output format configuration.
 * @param dev - The device structure.
 * @param format - Single channel daisy chain mode. Dual channel daisy chain mode.
 *       Quad channel parallel output mode. Channel data averaging mode.
 *      Accepted values: SINGLE_CH_DC
 *           DUAL_CH_DC
 *           QUAD_CH_PO
 *           CH_AVG_MODE
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_dout_format_config(struct ad713x_dev *dev, enum ad713x_doutx_format format) {
    return ad713x_spi_write_mask(dev, AD713X_REG_DIGITAL_INTERFACE_CONFIG,
                                 AD713X_DIG_INT_CONFIG_FORMAT_MSK,
                                 (uint8_t)AD713X_DIG_INT_CONFIG_FORMAT_MODE(format));
}

/**
 * @brief Magnitude and phase matching calibration clock delay enable for all
 *        channels at 2 clock delay.
 *        This function is kept for backwards compatibility with the current
 *        application source, but it is deprecated. Use
 *        ad713x_mag_phase_clk_delay_chan().
 * @param dev - The device structure.
 * @param clk_delay_en - Enable or disable Mag/Phase clock delay.
 *        Accepted values: true
 *                     false
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_mag_phase_clk_delay(struct ad713x_dev *dev, bool clk_delay_en) {
    int32_t ret;
    int8_t i;
    int8_t temp_clk_delay;

    if (clk_delay_en) {
        temp_clk_delay = DELAY_2_CLOCKS;
    } else {
        temp_clk_delay = DELAY_NONE;
    }

    for (i = CH3; i >= 0; i--) {
        ret = ad713x_spi_write_mask(dev, AD713X_REG_MPC_CONFIG, AD713X_MPC_CLKDEL_EN_CH_MSK(i),
                                    (uint8_t)AD713X_MPC_CLKDEL_EN_CH_MODE(temp_clk_delay, i));
        if (NO_OS_IS_ERR_VALUE(ret)) {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Change magnitude and phase calibration clock delay mode for a specific
 *        channel.
 * @param dev - The device structure.
 * @param chan - ID of the channel to be changed.
 *        Accepted values: CH0, CH1, CH2, CH3
 * @param mode - Delay in clock periods.
 *        Accepted values: DELAY_NONE,
 *             DELAY_1_CLOCKS,
 *             DELAY_2_CLOCKS
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_mag_phase_clk_delay_chan(struct ad713x_dev *dev, enum ad713x_channels chan,
                                               enum ad717x_mpc_clkdel mode) {
    return ad713x_spi_write_mask(dev, AD713X_REG_MPC_CONFIG, AD713X_MPC_CLKDEL_EN_CH_MSK(chan),
                                 (uint8_t)AD713X_MPC_CLKDEL_EN_CH_MODE(mode, chan));
}

/**
 * @brief Digital filter type selection for each channel
 * @param dev - The device structure.
 * @param filter - Type of filter: Wideband, Sinc6, Sinc3,
 *           Sinc3 filter with simultaneous 50Hz and 60Hz rejection.
 *            Accepted values: FIR
 *               SINC6
 *               SINC3
 *               SINC3_50_60_REJ
 * @param ch - Channel to apply the filter to
 *          Accepted values: CH0
 *               CH1
 *               CH2
 *               CH3
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_dig_filter_sel_ch(struct ad713x_dev *dev, enum ad713x_dig_filter_sel filter,
                                        enum ad713x_channels ch) {
    return ad713x_spi_write_mask(dev, AD713X_REG_CHAN_DIG_FILTER_SEL,
                                 AD713X_DIGFILTER_SEL_CH_MSK(ch),
                                 (uint8_t)AD713X_DIGFILTER_SEL_CH_MODE(filter, ch));
}

/**
 * @brief Enable/Disable CLKOUT output.
 * @param [in] dev - The device structure.
 * @param [in] enable - true to enable the clkout output;
 *                      false to disable the clkout output.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_clkout_output_en(struct ad713x_dev *dev, bool enable) {
    return ad713x_spi_write_mask(dev, AD713X_REG_DEVICE_CONFIG1, AD713X_DEV_CONFIG1_CLKOUT_EN_MSK,
                                 enable ? AD713X_DEV_CONFIG1_CLKOUT_EN_MSK : 0);
}

/**
 * @brief Enable/Disable reference gain correction.
 * @param [in] dev - The device structure.
 * @param [in] enable - true to enable the reference gain correction;
 *                      false to disable the reference gain correction.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_ref_gain_correction_en(struct ad713x_dev *dev, bool enable) {
    return ad713x_spi_write_mask(dev, AD713X_REG_DEVICE_CONFIG1,
                                 AD713X_DEV_CONFIG1_REF_GAIN_CORR_EN_MSK,
                                 enable ? AD713X_DEV_CONFIG1_REF_GAIN_CORR_EN_MSK : 0);
}

/**
 * @brief Select the wideband filter bandwidth for a channel.
 *        The option is relative to ODR, so it's a fraction of it.
 * @param [in] dev - The device structure.
 * @param [in] ch - Number of the channel to which to set the wideband filter
 *                  option.
 * @param [in] wb_opt - Option to set the wideband filter:
 *                      Values are:
 *                          0 - bandwidth of 0.443 * ODR;
 *                          1 - bandwidth of 0.10825 * ODR.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_wideband_bw_sel(struct ad713x_dev *dev, enum ad713x_channels ch,
                                      uint8_t wb_opt) {
    return ad713x_spi_write_mask(dev, AD713X_REG_FIR_BW_SEL, AD713X_FIR_BW_SEL_CH_MSK(ch),
                                 wb_opt ? (uint8_t)AD713X_FIR_BW_SEL_CH_MSK(ch) : 0);
}

/**
 * @brief Initialize GPIO driver handlers for the GPIOs in the system.
 *        ad713x_init() helper function.
 * @param [out] dev - AD713X device handler.
 * @param [in] init_param - Pointer to the initialization structure.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_init_gpio(struct ad713x_dev *dev, struct ad713x_init_param *init_param) {
    UNUSED(dev);
    UNUSED(init_param);
    return 0;
}

/**
 * @brief Free the resources allocated by ad713x_init_gpio().
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
static int32_t ad713x_remove_gpio(struct ad713x_dev *dev) {
    UNUSED(dev);
    return 0;
}

/**
 * @brief Initialize the wideband filter bandwidth for every channel.
 *        ad713x_init() helper function.
 * @param [in] dev - AD713X device handler.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_init_chan_bw(struct ad713x_dev *dev) {
    int8_t i;
    int32_t ret;

    for (i = CH3; i >= 0; i--) {
        ret = ad713x_wideband_bw_sel(dev, (enum ad713x_channels)i, 0);
        if (NO_OS_IS_ERR_VALUE(ret)) {
            return -1;
        }
    }

    return 0;
}

/**
 * @brief Initialize the device.
 * @param device - The device structure.
 * @param init_param - The structure that contains the device initial
 *                     parameters.
 * @return 0 in case of success, -1 otherwise.
 */
static int32_t ad713x_init(struct ad713x_dev **device, struct ad713x_init_param *init_param) {
    struct ad713x_dev *dev;
    int32_t ret;
    uint8_t data = 0U;

    dev = &ad713x_dev_instance;

    if (!init_param->spi_common_dev) {
        ret = no_os_spi_init(&dev->spi_desc, &init_param->spi_init_prm);
        if (NO_OS_IS_ERR_VALUE(ret)) {
            goto error_dev;
        }
    } else {
        dev->spi_desc = &spi_desc_instance;
        dev->spi_desc->chip_select = init_param->spi_init_prm.chip_select;
        dev->spi_desc->extra = init_param->spi_common_dev->extra;
        dev->spi_desc->max_speed_hz = init_param->spi_init_prm.max_speed_hz;
        dev->spi_desc->mode = init_param->spi_init_prm.mode;
        dev->spi_desc->platform_ops = init_param->spi_init_prm.platform_ops;
    }

    ret = ad713x_init_gpio(dev, init_param);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    dev->mode_master_nslave = init_param->mode_master_nslave;

    //  data = AD713X_INT_CONFIG_A_SOFT_RESET_MSK;
    //  ret = ad713x_spi_reg_write(dev, AD713X_REG_INTERFACE_CONFIG_A, data);

    ret = ad713x_spi_reg_read(dev, AD713X_REG_CHIP_TYPE, &data);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }
    if (AD713X_CHIP_TYPE_BITS_MODE(data) != AD713X_CHIP_TYPE) {
        goto error_gpio;
    }

    ret = ad713x_spi_reg_read(dev, AD713X_REG_DEVICE_CONFIG, &data);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }
    data |= AD713X_DEV_CONFIG_PWR_MODE_MSK;
    ret = ad713x_spi_reg_write(dev, AD713X_REG_DEVICE_CONFIG, data);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    ret = ad713x_set_power_mode(dev, HIGH_POWER);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    ret = ad713x_clkout_output_en(dev, true);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    ret = ad713x_ref_gain_correction_en(dev, true);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    ret = ad713x_set_out_data_frame(dev, init_param->adc_data_len, init_param->crc_header);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    ret = ad713x_dout_format_config(dev, init_param->format);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    ret = ad713x_mag_phase_clk_delay(dev, init_param->clk_delay_en);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    ret = ad713x_init_chan_bw(dev);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        goto error_gpio;
    }

    *device = dev;

    return 0;

error_gpio:
    WD_LOG_ERROR("error_gpio");
    ad713x_remove_gpio(dev);
error_dev:
    WD_LOG_ERROR("error_dev");
    ad713x_remove(dev);

    return -1;
}

/**
 * @brief Free the resources allocated by ad713x_init().
 * @param dev - The device structure.
 * @return 0 in case of success, negative error code otherwise.
 */
static int32_t ad713x_remove(struct ad713x_dev *dev) {
    int32_t ret;

    if (!dev) {
        return -1;
    }

    ret = no_os_spi_remove(dev->spi_desc);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        return -1;
    }

    ret = ad713x_remove_gpio(dev);
    if (NO_OS_IS_ERR_VALUE(ret)) {
        return -1;
    }

    return 0;
}


static int32_t ad713x_set_odr(struct ad713x_dev *dev, fpu_t sps) {
    uint32_t odr_val_int, odr_val_flt;
    fpu_t decimation_rate = (fpu_t)24000000.0 / sps;
    fpu_t integer, fraction;
    uint8_t data = 0U;

    UNUSED(dev);

    fraction = wd_modf(decimation_rate, &integer);

    odr_val_int = (uint32_t)integer;
    odr_val_flt = (uint32_t)((fpu_t)0xFFFFFFFFL * fraction);
    if (odr_val_flt == 0) {
        odr_val_flt = 1;
    }
#if _CONF_CONSOLE_LEVEL_LOCAL_VV >= 4
    WD_LOG_DEBUG("odr_val_int : %d", odr_val_int);
    WD_LOG_DEBUG("odr_val_flt : %u", odr_val_flt);
#endif
    data = odr_val_int & 0xff;
    ad713x_spi_reg_write(&ad713x_dev_instance, AD713X_REG_ODR_VAL_INT_LSB, data);
    data = (odr_val_int >> 8) & 0xff;
    ad713x_spi_reg_write(&ad713x_dev_instance, AD713X_REG_ODR_VAL_INT_MID, data);
    data = (odr_val_int >> 16) & 0xff;
    ad713x_spi_reg_write(&ad713x_dev_instance, AD713X_REG_ODR_VAL_INT_MSB, data);

    data = odr_val_flt & 0xff;
    ad713x_spi_reg_write(&ad713x_dev_instance, AD713X_REG_ODR_VAL_FLT_LSB, data);
    data = (odr_val_flt >> 8) & 0xff;
    ad713x_spi_reg_write(&ad713x_dev_instance, AD713X_REG_ODR_VAL_FLT_MID0, data);
    data = (odr_val_flt >> 16) & 0xff;
    ad713x_spi_reg_write(&ad713x_dev_instance, AD713X_REG_ODR_VAL_FLT_MID1, data);
    data = (uint8_t)((odr_val_flt >> 24) & 0xff);
    ad713x_spi_reg_write(&ad713x_dev_instance, AD713X_REG_ODR_VAL_FLT_MSB, data);

    ad713x_spi_reg_write(&ad713x_dev_instance, AD713X_REG_TRANSFER_REGISTER,
                         AD713X_TRANSFER_MASTER_SLAVE_TX_BIT_MSK);

    return 0;
}

static int32_t ad713x_get_odr(struct ad713x_dev *dev, fpu_t *sps) {
    uint32_t odr_val_int, odr_val_flt;
    fpu_t decimation_rate;
    fpu_t freq;
    uint8_t data = 0U;

    UNUSED(dev);

    ad713x_spi_reg_read(&ad713x_dev_instance, AD713X_REG_ODR_VAL_INT_LSB, &data);
    odr_val_int = data;
    ad713x_spi_reg_read(&ad713x_dev_instance, AD713X_REG_ODR_VAL_INT_MID, &data);
    odr_val_int |= (uint32_t)(data << 8);
    ad713x_spi_reg_read(&ad713x_dev_instance, AD713X_REG_ODR_VAL_INT_MSB, &data);
    odr_val_int |= (uint32_t)(data << 16);

    ad713x_spi_reg_read(&ad713x_dev_instance, AD713X_REG_ODR_VAL_FLT_LSB, &data);
    odr_val_flt = data;
    ad713x_spi_reg_read(&ad713x_dev_instance, AD713X_REG_ODR_VAL_FLT_MID0, &data);
    odr_val_flt |= (uint32_t)(data << 8);
    ad713x_spi_reg_read(&ad713x_dev_instance, AD713X_REG_ODR_VAL_FLT_MID1, &data);
    odr_val_flt |= (uint32_t)(data << 16);
    ad713x_spi_reg_read(&ad713x_dev_instance, AD713X_REG_ODR_VAL_FLT_MSB, &data);
    odr_val_flt |= (uint32_t)(data << 24);

    if (odr_val_int == 0xFFFFFF) {
        decimation_rate = 0.0;
        freq = 0.0;
    } else {
        decimation_rate = (fpu_t)((fpu_t)odr_val_int + ((fpu_t)odr_val_flt / (fpu_t)0xFFFFFFFFL));
        freq = (fpu_t)24000000.0 / decimation_rate;
    }

    //  WD_LOG_DEBUG("decimation_rate : %f        odr sps : %f", (double)decimation_rate, (double)freq);

    if (sps) {
        *sps = freq;
    }

    return 0;
}
#if defined(__ARMCC_VERSION) || defined(__GNUC__)
#pragma GCC diagnostic pop
#endif


/***************************************************************************************************************************************************************
 **********  Chip API (3.0.0)
 **************************************************************************************************************************************************************/
static void ad713x_softspi_event(uint32_t event) {
    LOCAL_RES->Info->Event |= event;
}

static int32_t ad713x_chip_init(void) {
    int32_t ret;
    struct ad713x_dev *ad713x_dev;
    struct ad713x_init_param ad713x_init_param;

    ad713x_init_param.adc_data_len = ADC_24_BIT_DATA;
    ad713x_init_param.clk_delay_en = false;
    ad713x_init_param.crc_header = NO_CRC;
    ad713x_init_param.format = QUAD_CH_PO;
    ad713x_init_param.gpio_dclkio = NULL;
    ad713x_init_param.gpio_dclkmode = NULL;
    ad713x_init_param.gpio_mode = NULL;
    ad713x_init_param.gpio_pnd = NULL;
    ad713x_init_param.gpio_resetn = NULL;
    ad713x_init_param.mode_master_nslave = false;
    ad713x_init_param.dclkmode_free_ngated = false;
    ad713x_init_param.dclkio_out_nin = false;
    ad713x_init_param.pnd = true;
    ad713x_init_param.spi_init_prm.chip_select = 0;
    ad713x_init_param.spi_init_prm.device_id = 0;
    ad713x_init_param.spi_init_prm.max_speed_hz = RTE_COMPONENT_ADC_AD4134_SPI_BAUDRATE;
    ad713x_init_param.spi_init_prm.mode = NO_OS_SPI_MODE_0;
    ad713x_init_param.spi_init_prm.bit_order = NO_OS_SPI_BIT_ORDER_MSB_FIRST;
    ad713x_init_param.spi_init_prm.platform_ops = &generic_spi_ops;
    ad713x_init_param.spi_init_prm.extra = NULL;
    ad713x_init_param.spi_common_dev = 0;

    ret = ad713x_init(&ad713x_dev, &ad713x_init_param);
    if (ret != 0) {
        WD_LOG_ERROR("AD4134 init failed");
        wd_core_status_hook(WD_STATUS_SOURCE_ADC, WD_STATUS_ERROR);
        return WD_CODE_ERROR;
    }
    wd_core_status_hook(WD_STATUS_SOURCE_ADC, WD_STATUS_OK);

    for (int32_t ch = CH0; ch <= CH3; ch++) {
        ad713x_dig_filter_sel_ch(&ad713x_dev_instance, FIR, (enum ad713x_channels)ch);
        ad713x_mag_phase_clk_delay_chan(&ad713x_dev_instance, (enum ad713x_channels)ch, DELAY_NONE);
    }
#if defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wgnu-statement-expression-from-macro-expansion"
#endif
    ad713x_spi_write_mask(&ad713x_dev_instance, AD713X_REG_DATA_PACKET_CONFIG,
                          AD713X_DATA_PACKET_CONFIG_DCLK_FREQ_MSK,
                          AD713X_DATA_PACKET_CONFIG_DCLK_FREQ_MODE(0)); /* fDCLK = 48 MHz */
#if defined(__clang__)
#pragma GCC diagnostic pop
#endif
    ad713x_set_odr(&ad713x_dev_instance, 0);
    return WD_CODE_OK;
}

static void capture_spi_slave_reinit(uint32_t ch);

int32_t wd_ad4134_initialize(void) {
    if (LOCAL_RES->Info->Flags & WDIF_FLAG_CONFIGURED) {
        return WD_CODE_OK;
    }
    LOCAL_RES->Info->Flags = WDIF_FLAG_INITIALIZED;

    (void)wd_softspi_power_control(LOCAL_RES->Drv, WD_POWER_OFF);
    if ((wd_softspi_initialize(LOCAL_RES->Drv, ad713x_softspi_event) != WD_CODE_OK) ||
        (wd_softspi_power_control(LOCAL_RES->Drv, WD_POWER_FULL) != WD_CODE_OK) ||
        (wd_softspi_control(LOCAL_RES->Drv,
                            WD_SPI_SOFT_MODE_MASTER | WD_SPI_SOFT_DATA_BITS(8) | WD_SPI_SOFT_CPOL1_CPHA0 |
                                WD_SPI_SOFT_MSB_LSB | WD_SPI_SOFT_SS_MASTER_HW_OUTPUT,
                            RTE_COMPONENT_ADC_AD4134_SPI_BAUDRATE) != WD_CODE_OK) ||
        (wd_softspi_control(LOCAL_RES->Drv, WD_SPI_SOFT_SET_DEFAULT_TX_VALUE, 0xCC) != WD_CODE_OK)) {
        WD_LOG_ERROR("AD4134 register SPI init failed");
        return WD_CODE_ERROR;
    }

    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        capture_spi_slave_reinit(ch);
    }

    LOCAL_RES->Info->Flags |= (WDIF_FLAG_POWERED | WDIF_FLAG_CONFIGURED);
    return ad713x_chip_init();
}

void wd_ad4134_capture_stop(void);

int32_t wd_ad4134_reinitialize(void) {
    if ((LOCAL_RES->Info->Flags & WDIF_FLAG_CONFIGURED) == 0U) {
        return wd_ad4134_initialize();
    }
    wd_ad4134_capture_stop();
    return ad713x_chip_init();
}

int32_t wd_ad4134_set_odr(fpu_t sps) {
    return (ad713x_set_odr(&ad713x_dev_instance, sps) == 0) ? WD_CODE_OK : WD_CODE_ERROR;
}

int32_t wd_ad4134_get_odr(fpu_t *sps) {
    return (ad713x_get_odr(&ad713x_dev_instance, sps) == 0) ? WD_CODE_OK : WD_CODE_ERROR;
}

int32_t wd_ad4134_set_filter(uint32_t ch, wd_ad4134_filter_t filter, uint32_t fir_narrow) {
    enum ad713x_dig_filter_sel mode;

    if (ch > (uint32_t)CH3) {
        return WD_CODE_ERROR;
    }
    switch (filter) {
    case WD_AD4134_FILTER_FIR:
        mode = FIR;
        break;
    case WD_AD4134_FILTER_SINC6:
        mode = SINC6;
        break;
    case WD_AD4134_FILTER_SINC3:
        mode = SINC3;
        break;
    default:
        return WD_CODE_ERROR;
    }
    ad713x_dig_filter_sel_ch(&ad713x_dev_instance, mode, (enum ad713x_channels)ch);
    ad713x_wideband_bw_sel(&ad713x_dev_instance, (enum ad713x_channels)ch,
                           (filter == WD_AD4134_FILTER_FIR) ? (uint8_t)(fir_narrow != 0U) : 0U);
    return WD_CODE_OK;
}

int32_t wd_ad4134_set_phase_delay(uint32_t ch, uint32_t clocks) {
    enum ad717x_mpc_clkdel delay;

    if (ch > (uint32_t)CH3) {
        return WD_CODE_ERROR;
    }
    delay = (clocks >= 2U) ? DELAY_2_CLOCKS : ((clocks == 1U) ? DELAY_1_CLOCKS : DELAY_NONE);
    ad713x_mag_phase_clk_delay_chan(&ad713x_dev_instance, (enum ad713x_channels)ch, delay);
    return WD_CODE_OK;
}

int32_t wd_ad4134_reg_read(uint8_t reg, uint8_t *data) {
    return (ad713x_spi_reg_read(&ad713x_dev_instance, reg, data) == 0) ? WD_CODE_OK : WD_CODE_ERROR;
}

int32_t wd_ad4134_reg_write(uint8_t reg, uint8_t data) {
    return (ad713x_spi_reg_write(&ad713x_dev_instance, reg, data) == 0) ? WD_CODE_OK : WD_CODE_ERROR;
}

void wd_ad4134_print_id(void) {
    static const struct {
        uint8_t reg;
        const char *name;
    } regs[] = {
        {AD713X_REG_DEVICE_CONFIG, "DEVICE_CONFIG "}, {AD713X_REG_CHIP_TYPE, "CHIP_TYPE     "},
        {AD713X_REG_PRODUCT_ID_LSB, "PRODUCT_ID_LSB"}, {AD713X_REG_PRODUCT_ID_MSB, "PRODUCT_ID_MSB"},
        {AD713X_REG_CHIP_GRADE, "CHIP_GRADE    "},     {AD713X_REG_CHIP_INDEX, "CHIP_INDEX    "},
        {AD713X_REG_SPI_REVISION, "SPI_REVISION  "},   {AD713X_REG_VENDOR_ID_LSB, "VENDOR_ID_LSB "},
        {AD713X_REG_VENDOR_ID_MSB, "VENDOR_ID_MSB "},  {AD713X_REG_DEVICE_STATUS, "DEVICE_STATUS "},
        {AD713X_REG_INTERNAL_ERROR, "INTERNAL_ERROR"}, {AD713X_REG_SPI_ERROR, "SPI_ERROR     "},
        {AD713X_REG_AIN_OR_ERROR, "AIN_OR_ERROR  "},
    };
    uint8_t data;

    for (uint32_t i = 0U; i < (sizeof(regs) / sizeof(regs[0])); i++) {
        data = 0U;
        (void)ad713x_spi_reg_read(&ad713x_dev_instance, regs[i].reg, &data);
        WD_PRINT_DEBUG(WD_MSG_DEBUG_LOG, "AD713X_REG_%s %02X", regs[i].name, data);
    }
}

/***************************************************************************************************************************************************************
 **********  Data capture : DOUTx -> SPI slave (DCLK = SCK, ODR = NSS) -> circular DMA (3.0.0)
 **************************************************************************************************************************************************************/
typedef struct {
    SPI_HandleTypeDef *Handle;
    GPIO_TypeDef *SCK_Port; /* NULL : no SCK gate (start is not synchronized) */
    uint32_t SCK_Pin;       /* pin number 0..15 */
} ad713x_capture_channel_t;

#define LOCAL_CH_ENTRY(n)                                                                          \
    {RTE_COMPONENT_ADC_AD4134_CH##n##_HANDLE, RTE_COMPONENT_ADC_AD4134_CH##n##_SCK_PORT,           \
     RTE_COMPONENT_ADC_AD4134_CH##n##_SCK_PIN}

static const ad713x_capture_channel_t s_capture_ch[WD_AD4134_CHANNELS] = {
    LOCAL_CH_ENTRY(0),
#if (RTE_COMPONENT_ADC_AD4134_CHANNELS > 1)
    LOCAL_CH_ENTRY(1),
#endif
#if (RTE_COMPONENT_ADC_AD4134_CHANNELS > 2)
    LOCAL_CH_ENTRY(2),
#endif
#if (RTE_COMPONENT_ADC_AD4134_CHANNELS > 3)
    LOCAL_CH_ENTRY(3),
#endif
};

static wd_ad4134_data_fn_t s_on_data;
static wd_ad4134_error_fn_t s_on_error;

/* channel of a SPI handle, WD_AD4134_CHANNELS when none */
static uint32_t capture_channel_of(const SPI_HandleTypeDef *hspi) {
    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        if (s_capture_ch[ch].Handle == hspi) {
            return ch;
        }
    }
    return WD_AD4134_CHANNELS;
}

/* every channel ends in the same state : slave, 8 bit, CPOL0 / CPHA0, MSB first, hardware NSS input */
static void capture_spi_slave_reinit(uint32_t ch) {
    SPI_HandleTypeDef *hspi = s_capture_ch[ch].Handle;

    (void)HAL_SPI_Abort(hspi);
    wd_mcu_spi_reset(hspi->Instance);
    (void)HAL_SPI_DeInit(hspi);

    hspi->Init.Mode = SPI_MODE_SLAVE;
    hspi->Init.Direction = SPI_DIRECTION_2LINES;
    hspi->Init.DataSize = SPI_DATASIZE_8BIT;
    hspi->Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi->Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi->Init.NSS = SPI_NSS_HARD_INPUT;
    hspi->Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi->Init.TIMode = SPI_TIMODE_DISABLE;
    hspi->Init.NSSPMode = SPI_NSS_PULSE_DISABLE;

    wd_mcu_spi_reset(hspi->Instance);
    (void)HAL_SPI_Init(hspi);
    (void)HAL_SPI_Abort(hspi);
}

static void capture_set_dma_circular(SPI_HandleTypeDef *hspi) {
    if ((hspi->State == HAL_SPI_STATE_BUSY_TX) || (hspi->State == HAL_SPI_STATE_BUSY_RX)) {
        (void)HAL_SPI_Abort(hspi);
    }
    if ((hspi->hdmatx != NULL) && (hspi->hdmatx->Init.Mode != DMA_CIRCULAR)) {
        (void)HAL_DMA_Abort(hspi->hdmatx);
        (void)HAL_DMA_DeInit(hspi->hdmatx);
        hspi->hdmatx->Init.Mode = DMA_CIRCULAR;
        if (HAL_DMA_Init(hspi->hdmatx) != HAL_OK) {
            WD_BOARD_ERROR_HANDLER();
        }
    }
    if ((hspi->hdmarx != NULL) && (hspi->hdmarx->Init.Mode != DMA_CIRCULAR)) {
        (void)HAL_DMA_Abort(hspi->hdmarx);
        (void)HAL_DMA_DeInit(hspi->hdmarx);
        hspi->hdmarx->Init.Mode = DMA_CIRCULAR;
        if (HAL_DMA_Init(hspi->hdmarx) != HAL_OK) {
            WD_LOG_ERROR();
        }
    }
}

int32_t wd_ad4134_capture_start(uint8_t *const buf[WD_AD4134_CHANNELS], uint32_t bytes,
                                wd_ad4134_data_fn_t on_data, wd_ad4134_error_fn_t on_error) {
    uint32_t moder_save[WD_AD4134_CHANNELS];
    fpu_t current_odr = 0.0f;
    uint32_t key;

    if ((buf == NULL) || (bytes == 0U) || (bytes > 0xFFFFU) || ((bytes & 1U) != 0U)) {
        return WD_CODE_ERROR;
    }
    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        if (buf[ch] == NULL) {
            return WD_CODE_ERROR;
        }
#if (WD_MCU_HAS_DCACHE)
        if ((((uint32_t)buf[ch] | bytes) & (WD_CONF_DMA_ALIGNMENT_SIZE - 1U)) != 0U) {
            WD_LOG_ERROR("AD4134 capture buffer %u : address / size not cache-line aligned", ch);
            return WD_CODE_ERROR;
        }
#endif
    }

    s_on_data = on_data;
    s_on_error = on_error;

    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        WD_DCACHE_CLEAN((uint32_t *)buf[ch], (int32_t)bytes);
        capture_spi_slave_reinit(ch);
        capture_set_dma_circular(s_capture_ch[ch].Handle);
    }

    /* synchronized start : DCLK is kept away from every SPI (SCK pin as input) while the DMA receives are
     * armed, the decimation counter is restarted (ODR rewrite), then all SCK pins return to AF at once */
    (void)ad713x_get_odr(&ad713x_dev_instance, &current_odr);
    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        GPIO_TypeDef *port = s_capture_ch[ch].SCK_Port;

        if (port != NULL) {
            moder_save[ch] = port->MODER;
            port->MODER &= ~(3UL << (s_capture_ch[ch].SCK_Pin * 2U));
        }
    }
    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        (void)HAL_SPI_Receive_DMA(s_capture_ch[ch].Handle, buf[ch], (uint16_t)bytes);
    }
    (void)ad713x_set_odr(&ad713x_dev_instance, current_odr);

    key = __get_PRIMASK();
    __disable_irq();
    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        GPIO_TypeDef *port = s_capture_ch[ch].SCK_Port;

        if (port != NULL) {
            port->MODER = (port->MODER & ~(3UL << (s_capture_ch[ch].SCK_Pin * 2U))) |
                          (moder_save[ch] & (3UL << (s_capture_ch[ch].SCK_Pin * 2U)));
        }
    }
    if (key == 0U) {
        __enable_irq();
    }
    return WD_CODE_OK;
}

void wd_ad4134_capture_abort(void) {
    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        (void)HAL_SPI_Abort(s_capture_ch[ch].Handle);
    }
}

void wd_ad4134_capture_stop(void) {
    wd_ad4134_capture_abort();
    for (uint32_t ch = 0U; ch < WD_AD4134_CHANNELS; ch++) {
        capture_spi_slave_reinit(ch);
    }
}

void wd_ad4134_capture_stop_channel(uint32_t ch) {
    if (ch < WD_AD4134_CHANNELS) {
        SPI_HandleTypeDef *hspi = s_capture_ch[ch].Handle;

        __HAL_DMA_DISABLE(hspi->hdmarx);
        __HAL_SPI_DISABLE(hspi);
    }
}

uint32_t wd_ad4134_capture_dma_remaining(uint32_t ch) {
    return (ch < WD_AD4134_CHANNELS) ? (uint32_t)__HAL_DMA_GET_COUNTER(s_capture_ch[ch].Handle->hdmarx)
                                     : 0U;
}

/* ----------------------------------------------------------------------------- HAL SPI callback handlers */
void wd_ad4134_spi_rx_half_handler(SPI_HandleTypeDef *hspi) {
    uint32_t ch = capture_channel_of(hspi);

    if ((ch < WD_AD4134_CHANNELS) && (s_on_data != NULL)) {
        s_on_data(ch, WD_DIR_HALF);
    }
}

void wd_ad4134_spi_rx_cplt_handler(SPI_HandleTypeDef *hspi) {
    uint32_t ch = capture_channel_of(hspi);

    if ((ch < WD_AD4134_CHANNELS) && (s_on_data != NULL)) {
        s_on_data(ch, WD_DIR_FULL);
    }
}

void wd_ad4134_spi_error_handler(SPI_HandleTypeDef *hspi) {
    uint32_t ch = capture_channel_of(hspi);
    uint32_t error;
    uint32_t event = 0U;

    if ((ch >= WD_AD4134_CHANNELS) || (s_on_error == NULL)) {
        return;
    }
    error = HAL_SPI_GetError(hspi);
    if (error & HAL_SPI_ERROR_MODF) {
        event |= WD_SPI_SOFT_EVENT_MODE_FAULT;
    }
    if (error & HAL_SPI_ERROR_OVR) {
        event |= WD_SPI_SOFT_EVENT_DATA_LOST;
    }
    if (event != 0U) {
        s_on_error(ch, event);
    }
}

#endif /* RTE_COMPONENT_ADC_AD4134 */
