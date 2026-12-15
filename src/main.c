#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

#include <stdint.h>
#include <string.h>
#include <errno.h>

#include "power_control.h"


int main(void)
{
    printk("*** Program start ***\r\n");

    int ret;

    ret = power_control_init();
    if (ret < 0){
        return ret;
    }

    while (1) {
        ret = power_control_on(POWER_HPA1);
        if (ret < 0){
            return ret;
        }

        k_msleep(500);
        ret = power_control_off(POWER_HPA1);
        if (ret < 0){
            return ret;
        }
        k_msleep(500);


    }

    return 0;
}