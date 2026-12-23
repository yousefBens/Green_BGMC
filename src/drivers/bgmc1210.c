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