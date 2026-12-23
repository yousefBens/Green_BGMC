#ifndef BGMC1210_REGS_H
#define BGMC1210_REGS_H

/********* Register addresses *********/

#define BGMC1210_REG_VENDOR         0x00U

#define BGMC1210_REG_I_ISNS_A       0x0CU
#define BGMC1210_REG_I_ISNS_B       0x0DU

#define BGMC1210_REG_ADC_EN         0x10U

#define BGMC1210_REG_DAC_A0         0x15U
#define BGMC1210_REG_DAC_A1         0x16U
#define BGMC1210_REG_DAC_A2         0x17U
#define BGMC1210_REG_DAC_A3         0x18U

#define BGMC1210_REG_DAC_B0         0x19U
#define BGMC1210_REG_DAC_B1         0x1AU
#define BGMC1210_REG_DAC_B2         0x1BU
#define BGMC1210_REG_DAC_B3         0x1CU


/********* Vendor register *********/

#define BGMC1210_VENDOR_MASK        0x00FFU
#define BGMC1210_VERSION_MASK       0xFF00U
#define BGMC1210_VERSION_SHIFT      8U

#define BGMC1210_VENDOR_ID          0x02U


/********* DAC register fields *********/

#define BGMC1210_DAC_EN_MASK        0x8000U
#define BGMC1210_DAC_EN_SHIFT       15U

#define BGMC1210_DAC_RNG_MASK       0x4000U
#define BGMC1210_DAC_RNG_SHIFT      14U

#define BGMC1210_DAC_OFFS_MASK      0x3000U
#define BGMC1210_DAC_OFFS_SHIFT     12U

#define BGMC1210_DAC_VALUE_MASK     0x0FFFU
#define BGMC1210_DAC_VALUE_SHIFT    0U

#define BGMC1210_DAC_PER_GROUP    4U

/********* DAC constants *********/

#define BGMC1210_DAC_RESOLUTION     12U
#define BGMC1210_DAC_MAX_RAW        4095U

#define BGMC1210_DAC_RANGE_3V5_MV   3500U
#define BGMC1210_DAC_RANGE_7V_MV    7000U


/********* ADC_EN register fields *********/

#define BGMC1210_ISNS_A_EN_MASK     0x0001U
#define BGMC1210_ISNS_A_EN_SHIFT    0U

#define BGMC1210_ISNS_A_RNG_MASK    0x000EU
#define BGMC1210_ISNS_A_RNG_SHIFT   1U

#define BGMC1210_ISNS_B_EN_MASK     0x0010U
#define BGMC1210_ISNS_B_EN_SHIFT    4U

#define BGMC1210_ISNS_B_RNG_MASK    0x00E0U
#define BGMC1210_ISNS_B_RNG_SHIFT   5U

#define BGMC1210_VADC_EN_MASK       0x0100U
#define BGMC1210_VADC_EN_SHIFT      8U

#define BGMC1210_DTS_EN_MASK        0x1000U
#define BGMC1210_DTS_EN_SHIFT       12U


/********* CSA register fields *********/

#define BGMC1210_CSA_VALUE_MASK     0x0FFFU
#define BGMC1210_CSA_VALUE_SHIFT    0U

#define BGMC1210_CSA_RESOLUTION     12U


/********* CSA range constants *********/

#define BGMC1210_CSA_RANGE_15MV_UV    15000U
#define BGMC1210_CSA_RANGE_30MV_UV    30000U
#define BGMC1210_CSA_RANGE_60MV_UV    60000U
#define BGMC1210_CSA_RANGE_120MV_UV   120000U
#define BGMC1210_CSA_RANGE_240MV_UV   240000U

/********* I3C protocol constants *********/

#define BGMC1210_REG_ADDR_SHIFT     1U
#define BGMC1210_REG_ADDR_MAX       0x7FU
#define BGMC1210_DUMMY_BYTE         0x00U

#define BGMC1210_WRITE_FRAME_SIZE   4U
#define BGMC1210_READ_ADDR_SIZE     2U
#define BGMC1210_READ_DATA_SIZE     2U

#endif