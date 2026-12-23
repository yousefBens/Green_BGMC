#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>
#include <zephyr/drivers/i3c.h>
#include <zephyr/drivers/gpio.h>

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <math.h>

#include "bgmc1210.h"
#include "bgmc1210_regs.h"

LOG_MODULE_REGISTER(bgmc1210, LOG_LEVEL_INF);

DEVICE_DT_DEFINE(
    DT_NODELABEL(bgmc1210_u1),
    NULL,
    NULL,
    NULL,
    NULL,
    POST_KERNEL,
    CONFIG_KERNEL_INIT_PRIORITY_DEVICE,
    NULL
);

DEVICE_DT_DEFINE(
    DT_NODELABEL(bgmc1210_u2),
    NULL,
    NULL,
    NULL,
    NULL,
    POST_KERNEL,
    CONFIG_KERNEL_INIT_PRIORITY_DEVICE,
    NULL
);

/* Hardware configuration */

static const struct device *const i3c_bus = DEVICE_DT_GET(DT_NODELABEL(i3c0));

static struct i3c_device_desc *bgmc1210_devices[BGMC1210_COUNT];

static const char *devices_names[BGMC1210_COUNT] = {
    [BGMC1210_U1] = "BGMC1210_U1",
    [BGMC1210_U2] = "BGMC1210_U2"
};
static const struct i3c_device_id bgmc1210_ids[BGMC1210_COUNT] = {
    [BGMC1210_U1] = I3C_DEVICE_ID_DT(DT_NODELABEL(bgmc1210_u1)),
    [BGMC1210_U2] = I3C_DEVICE_ID_DT(DT_NODELABEL(bgmc1210_u2))
};


static const struct gpio_dt_spec reset_gpios[BGMC1210_COUNT] = {
    [BGMC1210_U1] = GPIO_DT_SPEC_GET(DT_NODELABEL(bgmc1210_u1), reset_gpios),
    [BGMC1210_U2] = GPIO_DT_SPEC_GET(DT_NODELABEL(bgmc1210_u2), reset_gpios)
};


static const uint8_t dac_registers[BGMC1210_DAC_COUNT] = {
    [BGMC1210_DAC_A0] = BGMC1210_REG_DAC_A0,
    [BGMC1210_DAC_A1] = BGMC1210_REG_DAC_A1,
    [BGMC1210_DAC_A2] = BGMC1210_REG_DAC_A2,
    [BGMC1210_DAC_A3] = BGMC1210_REG_DAC_A3,

    [BGMC1210_DAC_B0] = BGMC1210_REG_DAC_B0,
    [BGMC1210_DAC_B1] = BGMC1210_REG_DAC_B1,
    [BGMC1210_DAC_B2] = BGMC1210_REG_DAC_B2,
    [BGMC1210_DAC_B3] = BGMC1210_REG_DAC_B3
};

static const uint8_t csa_registers[BGMC1210_GROUP_COUNT] = {
    [BGMC1210_GROUP_A] = BGMC1210_REG_I_ISNS_A,
    [BGMC1210_GROUP_B] = BGMC1210_REG_I_ISNS_B
};

static const uint32_t dac_ranges_mv[BGMC1210_DAC_RANGE_COUNT] = {
    [BGMC1210_DAC_RANGE_3V5] = BGMC1210_DAC_RANGE_3V5_MV,
    [BGMC1210_DAC_RANGE_7V]  = BGMC1210_DAC_RANGE_7V_MV
};

static const uint32_t csa_ranges_uv[BGMC1210_CSA_RANGE_COUNT] = {
    [BGMC1210_CSA_RANGE_15MV]  = BGMC1210_CSA_RANGE_15MV_UV,
    [BGMC1210_CSA_RANGE_30MV]  = BGMC1210_CSA_RANGE_30MV_UV,
    [BGMC1210_CSA_RANGE_60MV]  = BGMC1210_CSA_RANGE_60MV_UV,
    [BGMC1210_CSA_RANGE_120MV] = BGMC1210_CSA_RANGE_120MV_UV,
    [BGMC1210_CSA_RANGE_240MV] = BGMC1210_CSA_RANGE_240MV_UV
};

static const int32_t vref_mv[BGMC1210_COUNT][BGMC1210_GROUP_COUNT] = {

    [BGMC1210_U1] = {
        [BGMC1210_GROUP_A] =
            (int32_t)DT_PROP(DT_NODELABEL(bgmc1210_u1),
                             vref_a_millivolts),

        [BGMC1210_GROUP_B] =
            (int32_t)DT_PROP(DT_NODELABEL(bgmc1210_u1),
                             vref_b_millivolts)
    },

    [BGMC1210_U2] = {
        [BGMC1210_GROUP_A] =
            (int32_t)DT_PROP(DT_NODELABEL(bgmc1210_u2),
                             vref_a_millivolts),

        [BGMC1210_GROUP_B] =
            (int32_t)DT_PROP(DT_NODELABEL(bgmc1210_u2),
                             vref_b_millivolts)
    }
};

static const uint16_t csa_range_masks[BGMC1210_GROUP_COUNT] = {
    [BGMC1210_GROUP_A] = BGMC1210_ISNS_A_RNG_MASK,
    [BGMC1210_GROUP_B] = BGMC1210_ISNS_B_RNG_MASK
};

static const uint8_t csa_range_shifts[BGMC1210_GROUP_COUNT] = {
    [BGMC1210_GROUP_A] = BGMC1210_ISNS_A_RNG_SHIFT,
    [BGMC1210_GROUP_B] = BGMC1210_ISNS_B_RNG_SHIFT
};

static const int32_t csa_lsb_nv[BGMC1210_CSA_RANGE_COUNT] = {

    [BGMC1210_CSA_RANGE_15MV] =
        BGMC1210_CSA_LSB_15MV_NV,

    [BGMC1210_CSA_RANGE_30MV] =
        BGMC1210_CSA_LSB_30MV_NV,

    [BGMC1210_CSA_RANGE_60MV] =
        BGMC1210_CSA_LSB_60MV_NV,

    [BGMC1210_CSA_RANGE_120MV] =
        BGMC1210_CSA_LSB_120MV_NV,

    [BGMC1210_CSA_RANGE_240MV] =
        BGMC1210_CSA_LSB_240MV_NV
};

static const uint32_t shunt_uohm[BGMC1210_COUNT][BGMC1210_GROUP_COUNT] = {

    [BGMC1210_U1] = {
        [BGMC1210_GROUP_A] =
            DT_PROP(DT_NODELABEL(bgmc1210_u1),
                    shunt_a_micro_ohms),

        [BGMC1210_GROUP_B] =
            DT_PROP(DT_NODELABEL(bgmc1210_u1),
                    shunt_b_micro_ohms)
    },

    [BGMC1210_U2] = {
        [BGMC1210_GROUP_A] =
            DT_PROP(DT_NODELABEL(bgmc1210_u2),
                    shunt_a_micro_ohms),

        [BGMC1210_GROUP_B] =
            DT_PROP(DT_NODELABEL(bgmc1210_u2),
                    shunt_b_micro_ohms)
    }
};

static const int32_t dac_offsets_mv
    [BGMC1210_DAC_RANGE_COUNT][BGMC1210_DAC_OFFS_COUNT] = {

    [BGMC1210_DAC_RANGE_3V5] = {
        BGMC1210_DAC_OFFS_0_MV,
        BGMC1210_DAC_OFFS_500_MV,
        BGMC1210_DAC_OFFS_1500_MV,
        -1
    },

    [BGMC1210_DAC_RANGE_7V] = {
        BGMC1210_DAC_OFFS_0_MV,
        BGMC1210_DAC_OFFS_1000_MV,
        BGMC1210_DAC_OFFS_1000_MV,
        BGMC1210_DAC_OFFS_1000_MV
    }
};

static const uint16_t csa_enable_masks[BGMC1210_GROUP_COUNT] = {

    [BGMC1210_GROUP_A] = BGMC1210_ISNS_A_EN_MASK,

    [BGMC1210_GROUP_B] = BGMC1210_ISNS_B_EN_MASK
};


/****** important constants *******/

#define BGMC1210_RESET_PULSE_US    10U
#define BGMC1210_STARTUP_DELAY_US  20U

static bool reset_gpios_initialized = false;

/********* Private functions *********/

static bool bgmc1210_is_valid_id(bgmc1210_id_t id){
    return (unsigned int)id < BGMC1210_COUNT;
}

static bool bgmc1210_is_valid_group(bgmc1210_group_t group){
    return (unsigned int)group < BGMC1210_GROUP_COUNT;
}

static bool bgmc1210_is_valid_dac(bgmc1210_dac_t dac){
    return (unsigned int)dac < BGMC1210_DAC_COUNT;
}

static bool bgmc1210_is_valid_dac_range(bgmc1210_dac_range_t range){
    return (unsigned int)range < BGMC1210_DAC_RANGE_COUNT;
}

static bool bgmc1210_is_valid_csa_range(bgmc1210_csa_range_t range){
    return (unsigned int)range < BGMC1210_CSA_RANGE_COUNT;
}

static int bgmc1210_reset_gpio_init(void){

    int ret;

    reset_gpios_initialized = false;

    for (int i = 0; i < BGMC1210_COUNT; i++) {

        if (!gpio_is_ready_dt(&reset_gpios[i])) {
            LOG_ERR("Reset GPIO not ready for %s", devices_names[i]);
            return -ENODEV;
        }

        ret = gpio_pin_configure_dt(&reset_gpios[i], GPIO_OUTPUT_ACTIVE);

        if (ret < 0) {
            LOG_ERR("Reset GPIO configuration failed for %s: %d",
                    devices_names[i], ret);
            return ret;
        }

        LOG_INF("Reset GPIO initialized for %s", devices_names[i]);
    }

    reset_gpios_initialized = true;

    return 0;
}

static int bgmc1210_i3c_init(void){

    int ret;

    LOG_INF("Starting I3C bus initialization");

    ret = device_init(i3c_bus);

    if (ret < 0) {
        LOG_ERR("I3C initialization failed: %d", ret);
        return ret;
    }

    if (!device_is_ready(i3c_bus)) {
        LOG_ERR("I3C bus not ready");
        return -ENODEV;
    }

    LOG_INF("I3C bus ready");

    return 0;
}

static int bgmc1210_devices_init(void){

    for (int i = 0; i < BGMC1210_COUNT; i++) {

        bgmc1210_devices[i] = i3c_device_find(i3c_bus,
                                            &bgmc1210_ids[i]);

        if (bgmc1210_devices[i] == NULL) {
            LOG_ERR("I3C descriptor not found for %s",
                    devices_names[i]);
            return -ENODEV;
        }

        if (bgmc1210_devices[i]->dynamic_addr == 0) {
            LOG_ERR("Dynamic address not assigned for %s",
                    devices_names[i]);
            return -EADDRNOTAVAIL;
        }

        LOG_INF("%s initialized: Static=0x%02X Dynamic=0x%02X",
                devices_names[i],
                bgmc1210_devices[i]->static_addr,
                bgmc1210_devices[i]->dynamic_addr);
    }

    return 0;
}


static int bgmc1210_write_reg(bgmc1210_id_t id,
                             uint8_t reg,
                             uint16_t value){

    int ret;
    uint8_t tx[BGMC1210_WRITE_FRAME_SIZE];

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (reg > BGMC1210_REG_ADDR_MAX) {
        return -EINVAL;
    }

    if (!device_is_ready(i3c_bus)) {
        return -ENODEV;
    }

    if (bgmc1210_devices[id] == NULL) {
        return -ENODEV;
    }

    if (bgmc1210_devices[id]->dynamic_addr == 0) {
        return -EADDRNOTAVAIL;
    }

    tx[0] = (uint8_t)(reg << BGMC1210_REG_ADDR_SHIFT);
    tx[1] = BGMC1210_DUMMY_BYTE;
    tx[2] = (uint8_t)(value >> 8);
    tx[3] = (uint8_t)(value & 0xFFU);

    ret = i3c_write(bgmc1210_devices[id], tx, sizeof(tx));

    if (ret < 0) {
        LOG_ERR("Write register 0x%02X failed for %s: %d",
                reg, devices_names[id], ret);
        return ret;
    }

    return 0;
}

static int bgmc1210_read_reg(bgmc1210_id_t id,
                            uint8_t reg,
                            uint16_t *value){

    int ret;
    uint8_t tx[BGMC1210_READ_ADDR_SIZE];
    uint8_t rx[BGMC1210_READ_DATA_SIZE];

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (value == NULL) {
        return -EINVAL;
    }

    if (reg > BGMC1210_REG_ADDR_MAX) {
        return -EINVAL;
    }

    if (!device_is_ready(i3c_bus)) {
        return -ENODEV;
    }

    if (bgmc1210_devices[id] == NULL) {
        return -ENODEV;
    }

    if (bgmc1210_devices[id]->dynamic_addr == 0) {
        return -EADDRNOTAVAIL;
    }

    tx[0] = (uint8_t)(reg << BGMC1210_REG_ADDR_SHIFT);
    tx[1] = BGMC1210_DUMMY_BYTE;

    ret = i3c_write_read(bgmc1210_devices[id],
                         tx, sizeof(tx),
                         rx, sizeof(rx));

    if (ret < 0) {
        LOG_ERR("Read register 0x%02X failed for %s: %d",
                reg, devices_names[id], ret);
        return ret;
    }

    *value = ((uint16_t)rx[0] << 8) | rx[1];

    return 0;
}

static int bgmc1210_update_reg(bgmc1210_id_t id,
                              uint8_t reg,
                              uint16_t mask,
                              uint16_t value){

    int ret;
    uint16_t reg_value;

    ret = bgmc1210_read_reg(id, reg, &reg_value);

    if (ret < 0) {
        return ret;
    }

    reg_value = (uint16_t)((reg_value & ~mask) |
                          (value & mask));

    ret = bgmc1210_write_reg(id, reg, reg_value);

    if (ret < 0) {
        return ret;
    }

    return 0;
}

static int bgmc1210_check_device(bgmc1210_id_t id){

    int ret;
    uint16_t value;

    ret = bgmc1210_read_reg(id,
                           BGMC1210_REG_VENDOR,
                           &value);

    if (ret < 0) {
        return ret;
    }

    if ((value & BGMC1210_VENDOR_MASK) != BGMC1210_VENDOR_ID) {
        LOG_ERR("Invalid vendor ID for %s", devices_names[id]);
        return -ENODEV;
    }

    LOG_INF("%s detected: Vendor=0x%02X Version=0x%02X",
            devices_names[id],
            value & BGMC1210_VENDOR_MASK,
            (value & BGMC1210_VERSION_MASK) >>
            BGMC1210_VERSION_SHIFT);

    return 0;
}

static bgmc1210_dac_t bgmc1210_group_first_dac(bgmc1210_group_t group){

    if (group == BGMC1210_GROUP_A) {
        return BGMC1210_DAC_A0;
    }

    return BGMC1210_DAC_B0;
}

static bgmc1210_group_t bgmc1210_dac_get_group(bgmc1210_dac_t dac){

    if (dac < BGMC1210_DAC_B0) {
        return BGMC1210_GROUP_A;
    }

    return BGMC1210_GROUP_B;
}

static int bgmc1210_dac_decode_config(uint16_t reg_value,
                                      int32_t *range_mv,
                                      int32_t *offset_mv){

    bgmc1210_dac_range_t range;
    uint8_t offset_code;

    if (range_mv == NULL || offset_mv == NULL) {
        return -EINVAL;
    }

    range = (bgmc1210_dac_range_t)
            ((reg_value & BGMC1210_DAC_RNG_MASK)
             >> BGMC1210_DAC_RNG_SHIFT);

    offset_code = (reg_value & BGMC1210_DAC_OFFS_MASK)
                  >> BGMC1210_DAC_OFFS_SHIFT;

    if (dac_offsets_mv[range][offset_code] < 0) {
        return -ENOTSUP;
    }

    *range_mv = dac_ranges_mv[range];

    *offset_mv = dac_offsets_mv[range][offset_code];

    return 0;
}
/********* Public functions *********/

int bgmc1210_init(void){
    int ret;

    ret = bgmc1210_reset_gpio_init();

    if (ret < 0) {
        return ret;
    }

    for (int i = 0; i < BGMC1210_COUNT; i++) {

        ret = bgmc1210_reset((bgmc1210_id_t)i);

        if (ret < 0) {
            return ret;
        }
    }

    ret = bgmc1210_i3c_init();

    if (ret < 0) {
        return ret;
    }

    ret = bgmc1210_devices_init();

    if (ret < 0) {
        return ret;
    }

    for (int i = 0; i < BGMC1210_COUNT; i++) {

        ret = bgmc1210_check_device((bgmc1210_id_t)i);

        if (ret < 0) {
            return ret;
        }
    }

    LOG_INF("BGMC1210 initialization successful");

    return 0;
}

int bgmc1210_reset(bgmc1210_id_t id){

    int ret;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!reset_gpios_initialized) {
        return -EACCES;
    }

    if (!gpio_is_ready_dt(&reset_gpios[id])) {
        return -ENODEV;
    }

    ret = gpio_pin_set_dt(&reset_gpios[id], 1);

    if (ret < 0) {
        LOG_ERR("Reset activation failed for %s: %d", devices_names[id], ret);
        return ret;
    }

    k_busy_wait(BGMC1210_RESET_PULSE_US);

    ret = gpio_pin_set_dt(&reset_gpios[id], 0);

    if (ret < 0) {
        LOG_ERR("Reset release failed for %s: %d", devices_names[id], ret);
        return ret;
    }

    k_busy_wait(BGMC1210_STARTUP_DELAY_US);

    LOG_INF("Reset sequence completed for %s", devices_names[id]);

    return 0;
}

int bgmc1210_set_dac_range(bgmc1210_id_t id,
                          bgmc1210_group_t group,
                          bgmc1210_dac_range_t range){

    int ret;
    uint16_t value;
    bgmc1210_dac_t first_dac;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac_range(range)) {
        return -EINVAL;
    }

    first_dac = bgmc1210_group_first_dac(group);

    value = (uint16_t)range << BGMC1210_DAC_RNG_SHIFT;

    for (int i = 0; i < BGMC1210_DAC_PER_GROUP; i++) {

        ret = bgmc1210_update_reg(id,
                                 dac_registers[first_dac + i],
                                 BGMC1210_DAC_RNG_MASK,
                                 value);

        if (ret < 0) {
            return ret;
        }
    }

    LOG_INF("DAC range configured for %s group %s: %u mV",
            devices_names[id],
            group == BGMC1210_GROUP_A ? "A" : "B",
            dac_ranges_mv[range]);

    return 0;
}

int bgmc1210_get_dac_range(bgmc1210_id_t id,
                          bgmc1210_group_t group,
                          bgmc1210_dac_range_t *range){

    int ret;
    uint16_t reg_value;

    bgmc1210_dac_t first_dac;
    bgmc1210_dac_range_t first_range;
    bgmc1210_dac_range_t current_range;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    if (range == NULL) {
        return -EINVAL;
    }

    first_dac = bgmc1210_group_first_dac(group);

    ret = bgmc1210_read_reg(id,
                           dac_registers[first_dac],
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    first_range = (bgmc1210_dac_range_t)
                  ((reg_value & BGMC1210_DAC_RNG_MASK) >>
                   BGMC1210_DAC_RNG_SHIFT);

    for (int i = 1; i < BGMC1210_DAC_PER_GROUP; i++) {

        ret = bgmc1210_read_reg(id,
                               dac_registers[first_dac + i],
                               &reg_value);

        if (ret < 0) {
            return ret;
        }

        current_range = (bgmc1210_dac_range_t)
                        ((reg_value & BGMC1210_DAC_RNG_MASK) >>
                         BGMC1210_DAC_RNG_SHIFT);

        if (current_range != first_range) {
            LOG_ERR("Inconsistent DAC range for %s group %s",
                    devices_names[id],
                    group == BGMC1210_GROUP_A ? "A" : "B");

            return -EIO;
        }
    }

    *range = first_range;

    return 0;
}

int bgmc1210_set_dac_raw(bgmc1210_id_t id,
                        bgmc1210_dac_t dac,
                        uint16_t value){

    int ret;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    if (value > BGMC1210_DAC_MAX_RAW) {
        return -ERANGE;
    }

    ret = bgmc1210_update_reg(id,
                             dac_registers[dac],
                             BGMC1210_DAC_VALUE_MASK,
                             value);

    if (ret < 0) {
        return ret;
    }

    return 0;
}

int bgmc1210_get_dac_raw(bgmc1210_id_t id,
                        bgmc1210_dac_t dac,
                        uint16_t *value){

    int ret;
    uint16_t reg_value;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    if (value == NULL) {
        return -EINVAL;
    }

    ret = bgmc1210_read_reg(id,
                           dac_registers[dac],
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    *value = reg_value & BGMC1210_DAC_VALUE_MASK;

    return 0;
}

int bgmc1210_set_dac_voltage(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t voltage_mv){

    int ret;
    uint16_t reg_value;
    int32_t range_mv;
    int32_t offset_mv;
    int32_t reference_mv;
    int64_t delta_mv;
    int64_t raw;

    bgmc1210_group_t group;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    group = bgmc1210_dac_get_group(dac);

    reference_mv = vref_mv[id][group];

    ret = bgmc1210_read_reg(id,
                           dac_registers[dac],
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    ret = bgmc1210_dac_decode_config(reg_value,
                                    &range_mv,
                                    &offset_mv);

    if (ret < 0) {
        return ret;
    }

    delta_mv = (int64_t)voltage_mv -
               reference_mv -
               offset_mv;

    if (delta_mv < 0 || delta_mv >= range_mv) {
        return -ERANGE;
    }

    raw = ((delta_mv * BGMC1210_DAC_LEVELS) +
           (range_mv / 2)) / range_mv;

    if (raw > BGMC1210_DAC_MAX_RAW) {
        return -ERANGE;
    }

    reg_value = (uint16_t)
                ((reg_value & ~BGMC1210_DAC_VALUE_MASK) |
                 ((uint16_t)raw & BGMC1210_DAC_VALUE_MASK));

    ret = bgmc1210_write_reg(id,
                            dac_registers[dac],
                            reg_value);

    if (ret < 0) {
        return ret;
    }

    return 0;
}

int bgmc1210_get_dac_voltage(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t *voltage_mv){

    int ret;
    uint16_t reg_value;
    uint16_t raw;

    int32_t range_mv;
    int32_t offset_mv;
    int32_t reference_mv;
    int32_t delta_mv;

    bgmc1210_group_t group;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    if (voltage_mv == NULL) {
        return -EINVAL;
    }

    group = bgmc1210_dac_get_group(dac);

    reference_mv = vref_mv[id][group];

    ret = bgmc1210_read_reg(id,
                           dac_registers[dac],
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    ret = bgmc1210_dac_decode_config(reg_value,
                                    &range_mv,
                                    &offset_mv);

    if (ret < 0) {
        return ret;
    }

    raw = reg_value & BGMC1210_DAC_VALUE_MASK;

    delta_mv = (int32_t)
               (((int64_t)raw * range_mv +
                 BGMC1210_DAC_LEVELS / 2) /
                 BGMC1210_DAC_LEVELS);

    *voltage_mv = reference_mv +
                  offset_mv +
                  delta_mv;

    return 0;
}

int bgmc1210_set_csa_range(bgmc1210_id_t id,
                          bgmc1210_group_t group,
                          bgmc1210_csa_range_t range){

    int ret;
    uint16_t mask;
    uint16_t value;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_csa_range(range)) {
        return -EINVAL;
    }

    mask = csa_range_masks[group];

    value = (uint16_t)range << csa_range_shifts[group];

    ret = bgmc1210_update_reg(id,
                             BGMC1210_REG_ADC_EN,
                             mask,
                             value);

    if (ret < 0) {
        return ret;
    }

    LOG_INF("CSA range configured for %s group %s: %u uV",
            devices_names[id],
            group == BGMC1210_GROUP_A ? "A" : "B",
            csa_ranges_uv[range]);

    return 0;
}

int bgmc1210_get_csa_range(bgmc1210_id_t id,
                          bgmc1210_group_t group,
                          bgmc1210_csa_range_t *range){

    int ret;
    uint16_t reg_value;
    uint16_t range_value;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    if (range == NULL) {
        return -EINVAL;
    }

    ret = bgmc1210_read_reg(id,
                           BGMC1210_REG_ADC_EN,
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    range_value = (reg_value & csa_range_masks[group])
                  >> csa_range_shifts[group];

    if (range_value >= BGMC1210_CSA_RANGE_240MV) {
        range_value = BGMC1210_CSA_RANGE_240MV;
    }

    *range = (bgmc1210_csa_range_t)range_value;

    return 0;
}

int bgmc1210_get_csa_raw(bgmc1210_id_t id,
                         bgmc1210_group_t group,
                         int16_t *value){

    int ret;
    uint16_t reg_value;
    uint16_t raw;
    bool enabled;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    if (value == NULL) {
        return -EINVAL;
    }

    ret = bgmc1210_csa_is_enabled(id,
                                 group,
                                 &enabled);

    if (ret < 0) {
        return ret;
    }

    if (!enabled) {
        return -EACCES;
    }

    ret = bgmc1210_read_reg(id,
                           csa_registers[group],
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    raw = reg_value & BGMC1210_CSA_VALUE_MASK;

    if (raw & BGMC1210_CSA_SIGN_MASK) {

        *value = (int16_t)((int32_t)raw -
                           BGMC1210_CSA_LEVELS);

    } else {

        *value = (int16_t)raw;
    }

    return 0;
}

int bgmc1210_get_csa_voltage(bgmc1210_id_t id,
                             bgmc1210_group_t group,
                             int32_t *voltage_uv){

    int ret;
    int16_t raw;
    int32_t voltage_nv;

    bgmc1210_csa_range_t range;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    if (voltage_uv == NULL) {
        return -EINVAL;
    }

    ret = bgmc1210_get_csa_range(id,
                                 group,
                                 &range);

    if (ret < 0) {
        return ret;
    }

    ret = bgmc1210_get_csa_raw(id,
                               group,
                               &raw);

    if (ret < 0) {
        return ret;
    }

    voltage_nv = (int32_t)raw * csa_lsb_nv[range];

    if (voltage_nv >= 0) {

        *voltage_uv = (voltage_nv +
                       BGMC1210_NV_PER_UV / 2) /
                       BGMC1210_NV_PER_UV;

    } else {

        *voltage_uv = (voltage_nv -
                       BGMC1210_NV_PER_UV / 2) /
                       BGMC1210_NV_PER_UV;
    }

    return 0;
}

int bgmc1210_get_current(bgmc1210_id_t id,
                         bgmc1210_group_t group,
                         int32_t *current_ma){

    int ret;
    int32_t voltage_uv;
    uint32_t resistance_uohm;
    int64_t numerator;
    int64_t current;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    if (current_ma == NULL) {
        return -EINVAL;
    }

    resistance_uohm = shunt_uohm[id][group];

    if (resistance_uohm == 0) {
        return -EINVAL;
    }

    ret = bgmc1210_get_csa_voltage(id,
                                   group,
                                   &voltage_uv);

    if (ret < 0) {
        return ret;
    }

    numerator = (int64_t)voltage_uv *
                BGMC1210_MA_PER_A;

    if (numerator >= 0) {

        current = (numerator + resistance_uohm / 2) /
                   resistance_uohm;

    } else {

        current = (numerator - resistance_uohm / 2) /
                   resistance_uohm;
    }

    if (current > INT32_MAX || current < INT32_MIN) {
        return -ERANGE;
    }

    *current_ma = (int32_t)current;

    return 0;
}

int bgmc1210_dac_enable(bgmc1210_id_t id,
                        bgmc1210_dac_t dac){

    int ret;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    ret = bgmc1210_update_reg(id,
                             dac_registers[dac],
                             BGMC1210_DAC_EN_MASK,
                             BGMC1210_DAC_EN_MASK);

    if (ret < 0) {
        return ret;
    }

    LOG_INF("DAC %d enabled for %s",
            dac, devices_names[id]);

    return 0;
}

int bgmc1210_dac_disable(bgmc1210_id_t id,
                         bgmc1210_dac_t dac){

    int ret;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    ret = bgmc1210_update_reg(id,
                             dac_registers[dac],
                             BGMC1210_DAC_EN_MASK,
                             0U);

    if (ret < 0) {
        return ret;
    }

    LOG_INF("DAC %d disabled for %s",
            dac, devices_names[id]);

    return 0;
}

int bgmc1210_dac_is_enabled(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            bool *enabled){

    int ret;
    uint16_t reg_value;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    if (enabled == NULL) {
        return -EINVAL;
    }

    ret = bgmc1210_read_reg(id,
                           dac_registers[dac],
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    *enabled = (reg_value & BGMC1210_DAC_EN_MASK) != 0U;

    return 0;
}

int bgmc1210_set_dac_offset(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t offset_mv){

    int ret;
    uint16_t reg_value;
    uint16_t value;
    uint8_t offset_code;

    bgmc1210_dac_range_t range;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    if (offset_mv < 0) {
        return -EINVAL;
    }

    ret = bgmc1210_read_reg(id,
                           dac_registers[dac],
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    if (reg_value & BGMC1210_DAC_EN_MASK) {
        return -EBUSY;
    }

    range = (bgmc1210_dac_range_t)
            ((reg_value & BGMC1210_DAC_RNG_MASK)
             >> BGMC1210_DAC_RNG_SHIFT);

    for (offset_code = 0;
         offset_code < BGMC1210_DAC_OFFS_COUNT;
         offset_code++) {

        if (dac_offsets_mv[range][offset_code] == offset_mv) {
            break;
        }
    }

    if (offset_code == BGMC1210_DAC_OFFS_COUNT) {
        return -ERANGE;
    }

    value = (uint16_t)offset_code
            << BGMC1210_DAC_OFFS_SHIFT;

    reg_value = (uint16_t)
                ((reg_value & ~BGMC1210_DAC_OFFS_MASK) |
                 (value & BGMC1210_DAC_OFFS_MASK));

    ret = bgmc1210_write_reg(id,
                            dac_registers[dac],
                            reg_value);

    if (ret < 0) {
        return ret;
    }

    LOG_INF("DAC %d offset configured for %s: %d mV",
            dac, devices_names[id], offset_mv);

    return 0;
}

int bgmc1210_get_dac_offset(bgmc1210_id_t id,
                            bgmc1210_dac_t dac,
                            int32_t *offset_mv){

    int ret;
    uint16_t reg_value;
    int32_t range_mv;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_dac(dac)) {
        return -EINVAL;
    }

    if (offset_mv == NULL) {
        return -EINVAL;
    }

    ret = bgmc1210_read_reg(id,
                           dac_registers[dac],
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    ret = bgmc1210_dac_decode_config(reg_value,
                                    &range_mv,
                                    offset_mv);

    if (ret < 0) {
        return ret;
    }

    return 0;
}

int bgmc1210_csa_enable(bgmc1210_id_t id,
                        bgmc1210_group_t group){

    int ret;
    uint16_t mask;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    mask = csa_enable_masks[group];

    ret = bgmc1210_update_reg(id,
                             BGMC1210_REG_ADC_EN,
                             mask,
                             mask);

    if (ret < 0) {
        return ret;
    }

    LOG_INF("CSA group %s enabled for %s",
            group == BGMC1210_GROUP_A ? "A" : "B",
            devices_names[id]);

    return 0;
}

int bgmc1210_csa_disable(bgmc1210_id_t id,
                         bgmc1210_group_t group){

    int ret;
    uint16_t mask;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    mask = csa_enable_masks[group];

    ret = bgmc1210_update_reg(id,
                             BGMC1210_REG_ADC_EN,
                             mask,
                             0U);

    if (ret < 0) {
        return ret;
    }

    LOG_INF("CSA group %s disabled for %s",
            group == BGMC1210_GROUP_A ? "A" : "B",
            devices_names[id]);

    return 0;
}

int bgmc1210_csa_is_enabled(bgmc1210_id_t id,
                            bgmc1210_group_t group,
                            bool *enabled){

    int ret;
    uint16_t reg_value;

    if (!bgmc1210_is_valid_id(id)) {
        return -EINVAL;
    }

    if (!bgmc1210_is_valid_group(group)) {
        return -EINVAL;
    }

    if (enabled == NULL) {
        return -EINVAL;
    }

    ret = bgmc1210_read_reg(id,
                           BGMC1210_REG_ADC_EN,
                           &reg_value);

    if (ret < 0) {
        return ret;
    }

    *enabled = (reg_value & csa_enable_masks[group]) != 0U;

    return 0;
}