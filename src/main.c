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

    float t_pcb;
    float t_ext;

    int32_t voltage_mv;
    int32_t current_ma;

    printk("*** ADC Monitor Test ***\n");

    ret = adc_monitor_init();

    if (ret < 0) {
        printk("ADC init failed: %d\n", ret);
        return ret;
    }

    while (1) {

        ret = adc_monitor_get_PCB_temperature(&t_pcb);

        if (ret == 0) {
            printk("T_PCB = %.2f C\n", (double)t_pcb);
        } else {
            printk("T_PCB error: %d\n", ret);
        }

        ret = adc_monitor_get_EXT_temperature(&t_ext);

        if (ret == 0) {
            printk("T_EXT = %.2f C\n", (double)t_ext);
        } else {
            printk("T_EXT error: %d\n", ret);
        }

        ret = adc_monitor_get_board_voltage(&voltage_mv);

        if (ret == 0) {
            printk("V_BOARD = %d mV\n", voltage_mv);
        } else {
            printk("V_BOARD error: %d\n", ret);
        }

        ret = adc_monitor_get_board_current(&current_ma);

        if (ret == 0) {
            printk("I_BOARD = %d mA\n", current_ma);
        } else {
            printk("I_BOARD error: %d\n", ret);
        }

        printk("--------------------------------\n");

        k_sleep(K_SECONDS(1));
    }

    return 0;
}