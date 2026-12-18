#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

#include <errno.h>

#include "vgs_control.h"

LOG_MODULE_REGISTER(vgs_control, LOG_LEVEL_INF);


/*  Hardware configuration */

#define VGS_CONTROL_NODE DT_NODELABEL(vgs_control)

static const struct gpio_dt_spec vgs_gpios[VGS_COUNT] = {
    [VGS_GROUP_A1] = GPIO_DT_SPEC_GET(VGS_CONTROL_NODE, en_a1_gpios),
    [VGS_GROUP_A2] = GPIO_DT_SPEC_GET(VGS_CONTROL_NODE, en_a2_gpios),
    [VGS_GROUP_B1] = GPIO_DT_SPEC_GET(VGS_CONTROL_NODE, en_b1_gpios),
    [VGS_GROUP_B2] = GPIO_DT_SPEC_GET(VGS_CONTROL_NODE, en_b2_gpios)
};

static const char *vgs_names[VGS_COUNT] = {
    [VGS_GROUP_A1] = "VGS_GROUP_A1",
    [VGS_GROUP_A2] = "VGS_GROUP_A2", 
    [VGS_GROUP_B1] = "VGS_GROUP_B1",
    [VGS_GROUP_B2] = "VGS_GROUP_B2",
};

/* Private variables */

static bool initialized = false;
static bool vgs_state[VGS_COUNT] = {false};

/*  Private functions */

static bool vgs_id_is_valid(vgs_id_t id){
    return ((unsigned int)id < VGS_COUNT);
}

/*  Public functions */

int vgs_control_init(void){
    int ret;
    if(initialized){
        return 0;
    }

    for(int i=0; i<VGS_COUNT; i++){
        if(!gpio_is_ready_dt(&vgs_gpios[i])){
            LOG_ERR("%s GPIO not ready", vgs_names[i]);
            return -ENODEV;
        }

        ret = gpio_pin_configure_dt(&vgs_gpios[i], GPIO_OUTPUT_INACTIVE);

        if(ret<0){
            LOG_ERR("%s configuration failed: %d",vgs_names[i], ret);
            return ret;
        }

        vgs_state[i] = false;
        LOG_INF("%s initialized", vgs_names[i]);
    }

    initialized = true;
    
    return 0;
}

int vgs_control_enable(vgs_id_t id){
    if(!vgs_id_is_valid(id)){
        return -EINVAL;
    }

    if(!initialized){
        return -EACCES;
    }

    int ret;
    ret = gpio_pin_set_dt(&vgs_gpios[id], 1);

    if(ret<0){
        LOG_ERR("%s enable failed: %d", vgs_names[id], ret);
        return ret;
    }

    vgs_state[id] = true;

    return 0;
}

int vgs_control_disable(vgs_id_t id){
    if(!vgs_id_is_valid(id)){
        return -EINVAL;
    }

    if(!initialized){
        return -EACCES;
    }

    int ret;
    ret = gpio_pin_set_dt(&vgs_gpios[id], 0);

    if(ret<0){
        LOG_ERR("%s disable failed: %d", vgs_names[id], ret);
        return ret;
    }

    vgs_state[id] = false;
    return 0;
}

bool vgs_control_is_enabled(vgs_id_t id){
    if(!initialized || !vgs_id_is_valid(id)){
        return false;
    }

    return vgs_state[id];
}