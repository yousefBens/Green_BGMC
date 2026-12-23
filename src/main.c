#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

#include <stdint.h>
#include <string.h>
#include <errno.h>

#include "power_control.h"
#include "mcp4552.h"
#include "vgs_control.h"
#include "adc_monitor.h"
#include "bgmc1210.h"

int main(void){

    int ret;
    bgmc1210_dac_range_t range;

    printk("*** BGMC1210 DAC Range Test ***\r\n");

    ret = bgmc1210_init();

    if (ret < 0) {
        printk("BGMC1210 init failed: %d\r\n", ret);
        return ret;
    }

    ret = bgmc1210_set_dac_range(BGMC1210_U1,
                                BGMC1210_GROUP_A,
                                BGMC1210_DAC_RANGE_7V);

    if (ret < 0) {
        printk("Set DAC range failed: %d\r\n", ret);
        return ret;
    }

    ret = bgmc1210_get_dac_range(BGMC1210_U1,
                                BGMC1210_GROUP_A,
                                &range);

    if (ret < 0) {
        printk("Get DAC range failed: %d\r\n", ret);
        return ret;
    }

    printk("BGMC1210 U1 Group A range: %s\r\n",
           range == BGMC1210_DAC_RANGE_7V ? "7V" : "3.5V");

    return 0;
}