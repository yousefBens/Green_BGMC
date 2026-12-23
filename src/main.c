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

    printk("*** BGMC1210 Test ***\r\n");

    ret = bgmc1210_init();

    if (ret < 0) {
        printk("BGMC1210 init failed: %d\r\n", ret);
        return ret;
    }

    printk("BGMC1210 init successful\r\n");

    return 0;
}