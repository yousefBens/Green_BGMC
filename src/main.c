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

int main(void)
{
    int ret;
    int32_t raw;
    int32_t mv;

    printk("*** ADC Monitor Test ***\n");

    ret = adc_monitor_init();

    if (ret < 0) {
        printk("ADC init failed: %d\n", ret);
        return ret;
    }

    while (1) {

        ret = adc_monitor_read_raw(ADC_V_BOARD, &raw);

        if (ret < 0) {
            printk("ADC read error: %d\n", ret);
            k_sleep(K_SECONDS(1));
            continue;
        }

        ret = adc_monitor_raw_to_mv(
            ADC_V_BOARD,
            raw,
            &mv
        );

        if (ret < 0) {
            printk("Conversion error: %d\n", ret);
        } else {
            printk("RAW = %d | Voltage = %d mV\n",
                   raw, mv);
        }

        k_sleep(K_SECONDS(1));
    }

    return 0;
}