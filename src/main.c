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

int main(void)
{
    printk("*** Program start ***\r\n");

    int ret;
    uint16_t value;

    ret = mcp4552_init();

    if (ret < 0) {
        printk("MCP4552 init failed: %d\n", ret);
        return ret;
    }

    ret = mcp4552_get_wiper(MCP4552_0, &value);

    if (ret < 0) {
        printk("Read failed: %d\n", ret);
        return ret;
    }

    printk("Wiper value = %u\n", (unsigned int)value);

    return 0;
}