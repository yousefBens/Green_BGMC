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

int main(void)
{
    printk("*** Program start ***\r\n");

    int ret;

    ret = mcp4552_init();

    if (ret < 0) {
        printk("MCP4552 init failed: %d\n", ret);
        return ret;
    }

    ret = mcp4552_set_wiper(MCP4552_0, 0x80);

    if (ret < 0) {
        printk("Set failed: %d\n", ret);
        return ret;
    }
    printk("set is good\r\n");

    // printk("Is enable pin = %u\n", vgs_control_is_enabled(VGS_GROUP_A));

    return 0;
}