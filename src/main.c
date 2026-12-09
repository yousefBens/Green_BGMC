#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

#include <stdint.h>
#include <string.h>
#include <errno.h>

#define LED_NODE DT_NODELABEL(red_led)
static const struct gpio_dt_spec redLed = GPIO_DT_SPEC_GET(LED_NODE, gpios);

int main(void)
{
    printk("*** Program start ***\r\n");

    int ret;
    int flag = 0;

    if (!gpio_is_ready_dt(&redLed)){
        return -1;
    }

    ret = gpio_pin_configure_dt(&redLed, GPIO_OUTPUT);
    if (ret < 0){
        return ret;
    }


    while (1) {
        ret = gpio_pin_set_dt(&redLed, flag);
        if (ret < 0){
            return ret;
        }
        
        k_msleep(500);

    }

    return 0;
}