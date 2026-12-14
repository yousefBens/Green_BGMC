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

static const struct gpio_dt_spec pa1_gpio =
    GPIO_DT_SPEC_GET(POWER_NODE, pa1_gpios);

/* ============================================================
 * Private variables
 * ============================================================ */

static bool initialized = false;
static bool power_state = false;

/* ============================================================
 * Public functions
 * ============================================================ */

int power_control_init(void)
{
    int ret;

    if (initialized) {
        return 0;
    }

    if (!gpio_is_ready_dt(&pa1_gpio)) {
        LOG_ERR("PA1 GPIO not ready");
        return -ENODEV;
    }

    ret = gpio_pin_configure_dt(&pa1_gpio,
                                GPIO_OUTPUT_INACTIVE);

    if (ret < 0) {
        LOG_ERR("PA1 configuration failed: %d", ret);
        return ret;
    }

    initialized = true;
    power_state = false;

    LOG_INF("Power control initialized");

    return 0;
}

int power_control_on(void)
{
    int ret;

    if (!initialized) {
        LOG_ERR("Power control not initialized");
        return -EACCES;
    }

    ret = gpio_pin_set_dt(&pa1_gpio, 1);

    if (ret < 0) {
        LOG_ERR("Power ON failed: %d", ret);
        return ret;
    }

    power_state = true;

    LOG_INF("Power ON");

    return 0;
}

int power_control_off(void)
{
    int ret;

    if (!initialized) {
        LOG_ERR("Power control not initialized");
        return -EACCES;
    }

    ret = gpio_pin_set_dt(&pa1_gpio, 0);

    if (ret < 0) {
        LOG_ERR("Power OFF failed: %d", ret);
        return ret;
    }

    power_state = false;

    LOG_INF("Power OFF");

    return 0;
}

bool power_control_is_on(void)
{
    return power_state;
}