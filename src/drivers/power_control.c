#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

#include <errno.h>

#include "power_control.h"

/* ============================================================
 * Logging
 * ============================================================ */

LOG_MODULE_REGISTER(power_control, LOG_LEVEL_INF);

/* ============================================================
 * Macros and definitions
 * ============================================================ */

#define POWER_NODE DT_NODELABEL(power_control)

/* ============================================================
 * Hardware configuration
 * ============================================================ */

static const struct gpio_dt_spec power_gpios[POWER_COUNT] = {
    [POWER_HPA1] = GPIO_DT_SPEC_GET(POWER_NODE, hpa1_gpios),
    [POWER_HPA2] = GPIO_DT_SPEC_GET(POWER_NODE, hpa2_gpios),
    [POWER_CHA5266] = GPIO_DT_SPEC_GET(POWER_NODE, cha5266_gpios),
    [POWER_CHA7063] = GPIO_DT_SPEC_GET(POWER_NODE, cha7063_gpios)
};
    
static const char *const power_names[POWER_COUNT] = {
    [POWER_HPA1] = "POWER_HPA1",
    [POWER_HPA2] = "POWER_HPA2",
    [POWER_CHA5266] = "POWER_CHA5266",
    [POWER_CHA7063] = "POWER_CHA7063"
};
/* ============================================================
 * Private variables
 * ============================================================ */

static bool initialized = false;
static bool power_state[POWER_COUNT] = {false};

/* ============================================================
 * Private functions
 * ============================================================ */

static bool power_id_is_valid(power_id_t id)
{
    return ((unsigned int)id < POWER_COUNT);
}

/* ============================================================
 * Public functions
 * ============================================================ */

int power_control_init(void)
{
    int ret;

    if (initialized) {
        return 0;
    }

    for(int i=0; i<POWER_COUNT; i++){
        if(!gpio_is_ready_dt(&power_gpios[i])){
            LOG_ERR("%s GPIO not ready", power_names[i]);
            return -ENODEV;
        }

        ret = gpio_pin_configure_dt(&power_gpios[i], GPIO_OUTPUT_INACTIVE);
        if(ret<0){
            LOG_ERR("%s configuration failed: %d",power_names[i], ret);
            return ret;
        }

        power_state[i] = false;
        LOG_INF("%s initialized", power_names[i]);

    }

    initialized = true;

    return 0;
}

int power_control_on(power_id_t id)
{
    int ret;

    if (!power_id_is_valid(id)) {
        return -EINVAL;
    }

    if (!initialized) {
        return -EACCES;
    }

    ret = gpio_pin_set_dt(&power_gpios[id], 1);

    if (ret < 0) {
        LOG_ERR("%s ON failed: %d", power_names[id], ret);
        return ret;
    }

    power_state[id] = true;

    return 0;
}

int power_control_off(power_id_t id)
{
    int ret;

    if (!power_id_is_valid(id)) {
        return -EINVAL;
    }

    if (!initialized) {
        return -EACCES;
    }

    ret = gpio_pin_set_dt(&power_gpios[id], 0);

    if (ret < 0) {
        LOG_ERR("%s OFF failed: %d", power_names[id], ret);
        return ret;
    }

    power_state[id] = false;

    return 0;
}

bool power_control_is_on(power_id_t id)
{
    if (!initialized || !power_id_is_valid(id)) {
        return false;
    }

    return power_state[id];
}